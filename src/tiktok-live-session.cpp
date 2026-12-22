// Native OBS packet integration adapted from TikTok Live OBS (GPL-3.0-only).
// See data/licenses/tiktok-live-obs.txt for attribution and source revision.
#include "tiktok-live-session.h"
#include "tiktok-safety.h"
#include "tiktok-native/live_client.hpp"
#include "tiktok-native/sei_metadata.hpp"
#include "tiktok-native/mobile_profile.hpp"
#include "tiktok-native/request_cancellation.hpp"
#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QDateTime>
#include <QJsonDocument>
#include <QCryptographicHash>
#include <QSet>
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QTimer>
#include <atomic>
#include <cstdint>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <cstring>
#include <future>
#include <thread>
#include <utility>
#include <vector>
#include <mutex>
#include <util/bmem.h>

namespace {
std::mutex leasesMutex;
QSet<QByteArray> leases;

// Cookie files can be copied/renamed. Reserve the account identifier (or its
// authenticated session when uid_tt is absent), never the file path.
QByteArray AccountKey(const QByteArray& cookies)
{
    for (const auto &name : {QByteArray("uid_tt"), QByteArray("sessionid"), QByteArray("sessionid_ss")})
        for (const auto& line : cookies.split('\n')) {
            const auto fields = line.split('\t');
            if (fields.size() >= 7 && fields[5] == name && !fields[6].trimmed().isEmpty())
                return QCryptographicHash::hash(name + ':' + fields[6].trimmed(), QCryptographicHash::Sha256);
        }
    return QCryptographicHash::hash(cookies, QCryptographicHash::Sha256);
}

class NetworkDialog : public QDialog {
    std::atomic_bool* cancelled_;
    QLabel* label_;
    QPushButton* cancel_ = nullptr;
public:
    NetworkDialog(const QString& label, std::atomic_bool* cancelled) :
        QDialog(static_cast<QWidget*>(obs_frontend_get_main_window())), cancelled_(cancelled) {
        setWindowTitle("TikTok"); setWindowModality(Qt::ApplicationModal);
        auto layout = new QVBoxLayout(this);
        label_ = new QLabel(label, this); layout->addWidget(label_);
        if (cancelled_) {
            cancel_ = new QPushButton("Cancel", this);
            cancel_->setObjectName("cancelTikTokPreparation"); layout->addWidget(cancel_);
            QObject::connect(cancel_, &QPushButton::clicked, this, [this] { reject(); });
        }
    }
    void reject() override {
        if (cancelled_) { *cancelled_ = true; cancel_->setEnabled(false); label_->setText("Cancelling TikTok connection…"); }
    }
};
// Keep OBS repainting during HTTP requests. The modal dialog prevents editing
// or deleting the target while Start/Stop holds its configuration.
void WaitForNetwork(const QString &label, const std::function<void()> &work, std::atomic_bool* cancelled = nullptr)
{
    auto result = std::async(std::launch::async, work);
    NetworkDialog progress(label, cancelled);
    QTimer poll;
    QObject::connect(&poll, &QTimer::timeout, &progress, [&] {
        if (result.wait_for(std::chrono::seconds(0)) == std::future_status::ready) progress.accept();
    });
    poll.start(50);
    progress.exec();
    result.get();
}
}

struct TikTokLiveSession::State {
    TikTokStudioLive live;
    HostedSigningServiceConfig signer;
    FrameSignInput frameInput;
    struct Feed {
        State* owner;
        std::unique_ptr<SignedSeiSession> metadata;
        obs_output_t* output;
        std::atomic_bool firstPacketLogged{false};
        std::atomic<std::uint64_t> videoPackets{0}, videoBytes{0}, audioPackets{0}, audioBytes{0};
        std::atomic<std::uint64_t> signedPackets{0}, noSeiPackets{0}, signingErrors{0};
        std::atomic<qint64> firstPacketAtMs{0}, lastPacketAtMs{0}, lastDtsUsec{0};
        std::atomic<qint64> nextProgressLogMs{0};
        std::atomic_bool failed{false};
        std::atomic_bool stopRequested{false};
        bool stopSignalConnected = false;
        mutable std::mutex failureMutex;
        QString failure;

        void Fail(const QString &message)
        {
            {
                std::lock_guard lock(failureMutex);
                if (failure.isEmpty())
                    failure = message;
            }
            failed.store(true, std::memory_order_release);
        }

        QString Error() const
        {
            std::lock_guard lock(failureMutex);
            return failure;
        }
    };
    std::vector<std::unique_ptr<Feed>> feeds;
    QTimer monitor;
    std::atomic_bool cancelled{false}, failed{false}, sending{false};
    std::mutex errorMutex, wakeMutex;
    QString error;
    std::condition_variable wake;
    std::thread heartbeat, signatures;
    std::atomic_bool stopping{false};
    bool adopted = false;
    std::optional<TikTokSafetyContext> safetyContext;
    std::unique_ptr<TikTokSafetyMonitor> safety;
    QByteArray accountLease, roomLease;

    bool Reserve(const QByteArray& key, QByteArray& slot) {
        std::lock_guard lock(leasesMutex);
        if (leases.contains(key)) return false;
        leases.insert(key); slot = key; return true;
    }
    void ReleaseLeases() {
        std::lock_guard lock(leasesMutex);
        if (!accountLease.isEmpty()) leases.remove(accountLease);
        if (!roomLease.isEmpty()) leases.remove(roomLease);
        accountLease.clear(); roomLease.clear();
    }

    void Fail(QString message)
    {
        if (message.isEmpty() || cancelled) return;
        std::lock_guard lock(errorMutex);
        if (error.isEmpty()) error = std::move(message);
        failed = true;
    }
    bool Wait(int seconds)
    {
        std::unique_lock lock(wakeMutex);
        return wake.wait_for(lock, std::chrono::seconds(seconds), [this] { return cancelled.load(); });
    }
    static void Report(const Feed &feed, const char *event, int stopCode = -1, const char *detail = nullptr)
    {
        const qint64 first = feed.firstPacketAtMs.load(std::memory_order_relaxed);
        const qint64 last = feed.lastPacketAtMs.load(std::memory_order_relaxed);
        const char *name = feed.output && obs_output_get_name(feed.output)
            ? obs_output_get_name(feed.output) : "(unknown)";
        blog(LOG_INFO,
            "[Vertical Canvas] TikTok feed stats: event=%s output='%s' stop_code=%d video_packets=%llu video_bytes=%llu audio_packets=%llu audio_bytes=%llu signed_packets=%llu no_sei_packets=%llu signing_errors=%llu first_packet_ms=%lld last_packet_ms=%lld packet_span_ms=%lld last_dts_usec=%lld last_error='%s'",
            event ? event : "(unknown)", name, stopCode,
            static_cast<unsigned long long>(feed.videoPackets.load(std::memory_order_relaxed)),
            static_cast<unsigned long long>(feed.videoBytes.load(std::memory_order_relaxed)),
            static_cast<unsigned long long>(feed.audioPackets.load(std::memory_order_relaxed)),
            static_cast<unsigned long long>(feed.audioBytes.load(std::memory_order_relaxed)),
            static_cast<unsigned long long>(feed.signedPackets.load(std::memory_order_relaxed)),
            static_cast<unsigned long long>(feed.noSeiPackets.load(std::memory_order_relaxed)),
            static_cast<unsigned long long>(feed.signingErrors.load(std::memory_order_relaxed)),
            static_cast<long long>(first), static_cast<long long>(last),
            static_cast<long long>(first > 0 && last >= first ? last - first : 0),
            static_cast<long long>(feed.lastDtsUsec.load(std::memory_order_relaxed)),
            detail && *detail ? detail : "(empty)");
    }

    static void OutputStopped(void *opaque, calldata_t *data)
    {
        auto *feed = static_cast<Feed *>(opaque);
        if (!feed)
            return;
        const int code = static_cast<int>(calldata_int(data, "code"));
        const char *detail = feed->output ? obs_output_get_last_error(feed->output) : nullptr;
        Report(*feed, "output_stop", code, detail);
    }

    static void Packet(obs_output_t *, encoder_packet *packet, encoder_packet_time *, void *opaque)
    {
        auto &feed = *static_cast<Feed *>(opaque);
        auto &state = *feed.owner;
        if (!packet || !packet->data || state.failed || feed.failed.load(std::memory_order_acquire))
            return;

        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        qint64 expectedFirst = 0;
        feed.firstPacketAtMs.compare_exchange_strong(expectedFirst, now, std::memory_order_relaxed);
        feed.lastPacketAtMs.store(now, std::memory_order_relaxed);
        feed.lastDtsUsec.store(packet->dts_usec, std::memory_order_relaxed);

        if (packet->type == OBS_ENCODER_AUDIO) {
            const std::uint64_t count = feed.audioPackets.fetch_add(1, std::memory_order_relaxed) + 1;
            feed.audioBytes.fetch_add(static_cast<std::uint64_t>(packet->size), std::memory_order_relaxed);
            if (count == 1) {
                blog(LOG_INFO,
                    "[Vertical Canvas] TikTok first audio packet: output='%s' track=%d bytes=%zu dts_usec=%lld",
                    obs_output_get_name(feed.output) ? obs_output_get_name(feed.output) : "(unknown)",
                    static_cast<int>(packet->track_idx), static_cast<size_t>(packet->size), static_cast<long long>(packet->dts_usec));
            }
        } else if (packet->type == OBS_ENCODER_VIDEO && packet->track_idx == 0) {
            state.sending = true;
            const std::uint64_t count = feed.videoPackets.fetch_add(1, std::memory_order_relaxed) + 1;
            feed.videoBytes.fetch_add(static_cast<std::uint64_t>(packet->size), std::memory_order_relaxed);
            if (count == 1) {
                blog(LOG_INFO,
                    "[Vertical Canvas] TikTok first video packet: output='%s' codec='%s' size=%ux%u bytes=%zu keyframe=%s dts_usec=%lld encoder=%p",
                    obs_output_get_name(feed.output) ? obs_output_get_name(feed.output) : "(unknown)",
                    packet->encoder && obs_encoder_get_codec(packet->encoder) ? obs_encoder_get_codec(packet->encoder) : "(unknown)",
                    packet->encoder ? obs_encoder_get_width(packet->encoder) : 0,
                    packet->encoder ? obs_encoder_get_height(packet->encoder) : 0,
                    static_cast<size_t>(packet->size), packet->keyframe ? "true" : "false",
                    static_cast<long long>(packet->dts_usec), static_cast<void *>(packet->encoder));
            }

            const char *codec = packet->encoder ? obs_encoder_get_codec(packet->encoder) : nullptr;
            if (!codec || (strcmp(codec, "h264") != 0 && strcmp(codec, "hevc") != 0)) {
                feed.signingErrors.fetch_add(1, std::memory_order_relaxed);
                Report(feed, "unsupported_video_codec");
                feed.Fail(QStringLiteral("TikTok signing requires an H.264 or HEVC video encoder."));
                return;
            }

            QByteArray replacement;
            QString error;
            const auto original = QByteArray::fromRawData(reinterpret_cast<const char *>(packet->data),
                static_cast<qsizetype>(packet->size));
            const bool signedPacket = feed.metadata->transform_packet(
                strcmp(codec, "hevc") == 0 ? SignedVideoCodec::Hevc : SignedVideoCodec::H264,
                original, packet->dts_usec / 1000, static_cast<int>(obs_encoder_get_width(packet->encoder)),
                static_cast<int>(obs_encoder_get_height(packet->encoder)), now, &replacement, &error);
            if (signedPacket) {
                // An empty replacement is a normal frame with no scheduled SEI payload.
                if (!replacement.isEmpty()) {
                    const auto size = static_cast<size_t>(replacement.size());
                    // OBS stores a long reference count immediately before packet data.
                    // A new buffer isolates outputs that share the same encoder.
                    auto *references = static_cast<long *>(bmalloc(sizeof(long) + size));
                    *references = 1;
                    std::memcpy(references + 1, replacement.constData(), size);
                    encoder_packet changed = *packet;
                    changed.data = reinterpret_cast<uint8_t *>(references + 1);
                    changed.size = size;
                    obs_encoder_packet_release(packet);
                    *packet = changed;
                    feed.signedPackets.fetch_add(1, std::memory_order_relaxed);

                    if (!feed.firstPacketLogged.exchange(true, std::memory_order_acq_rel)) {
                        blog(LOG_INFO,
                            "[Vertical Canvas] TikTok first signed packet: output='%s' codec='%s' source_bytes=%zu signed_bytes=%zu size=%ux%u keyframe=%s dts_usec=%lld",
                            obs_output_get_name(feed.output) ? obs_output_get_name(feed.output) : "(unknown)",
                            codec, static_cast<size_t>(original.size()), size,
                            obs_encoder_get_width(packet->encoder), obs_encoder_get_height(packet->encoder),
                            packet->keyframe ? "true" : "false", static_cast<long long>(packet->dts_usec));
                    }
                } else {
                    feed.noSeiPackets.fetch_add(1, std::memory_order_relaxed);
                }
            } else if (!error.isEmpty()) {
                feed.signingErrors.fetch_add(1, std::memory_order_relaxed);
                const QByteArray detail = error.toUtf8();
                blog(LOG_ERROR,
                    "[Vertical Canvas] TikTok packet signing failed: output='%s' codec='%s' packet_bytes=%zu dts_usec=%lld keyframe=%s error='%s'",
                    obs_output_get_name(feed.output) ? obs_output_get_name(feed.output) : "(unknown)",
                    codec, static_cast<size_t>(packet->size), static_cast<long long>(packet->dts_usec),
                    packet->keyframe ? "true" : "false", detail.constData());
                Report(feed, "packet_signing_error");
                feed.Fail(error);
                return;
            }
        } else {
            return;
        }

        qint64 next = feed.nextProgressLogMs.load(std::memory_order_relaxed);
        if (next == 0) {
            feed.nextProgressLogMs.compare_exchange_strong(next, now + 5000, std::memory_order_relaxed);
        } else if (now >= next && feed.nextProgressLogMs.compare_exchange_strong(next, now + 5000, std::memory_order_relaxed)) {
            Report(feed, "packet_progress");
        }
    }
};

TikTokLiveSession::TikTokLiveSession() : state_(std::make_unique<State>())
{
    QObject::connect(&state_->monitor, &QTimer::timeout, this, [this] {
        // OBS holds a mutex during packet callbacks. Stop only from the UI.
        if (state_->failed)
            state_->monitor.stop();

        for (const auto &feed : state_->feeds) {
            if (!feed->output)
                continue;

            const bool sessionFailed = state_->failed.load(std::memory_order_acquire);
            const bool feedFailed = feed->failed.load(std::memory_order_acquire);
            if (!sessionFailed && !feedFailed)
                continue;
            if (feed->stopRequested.exchange(true, std::memory_order_acq_rel))
                continue;

            const QString message = sessionFailed
                ? Error()
                : feed->Error();
            const QString safeMessage = message.isEmpty()
                ? QStringLiteral("TikTok feed failed.")
                : message;
            obs_output_set_last_error(feed->output, safeMessage.toUtf8().constData());
            // A feed-local packet/signing error must stop only that feed. A
            // shared LIVE-session failure may stop both TikTok feeds, but it
            // must never reach another OBS destination.
            if (obs_output_active(feed->output))
                obs_output_force_stop(feed->output);
        }
    });
}

TikTokLiveSession::~TikTokLiveSession() { Stop(); }

bool TikTokLiveSession::Start(const TikTokOutputConfig &config, obs_output_t *output,
    std::function<void(const QJsonObject &)> saveDevices)
{
    return Start(config, std::vector<obs_output_t *>{output}, std::move(saveDevices));
}

bool TikTokLiveSession::Start(const TikTokOutputConfig &config, const std::vector<obs_output_t *> &outputs,
    std::function<void(const QJsonObject &)> saveDevices)
{
    auto &s = *state_;
    if (outputs.size() != (config.UsesDualLayout() ? 2u : 1u) || !s.feeds.empty() || s.stopping.load(std::memory_order_acquire)) {
        s.Fail("Invalid TikTok output session."); return false;
    }
    if (outputs.size() == 2 && outputs[0] == outputs[1]) {
        s.Fail("Dual Layout requires two different output feeds.");
        return false;
    }
    for (auto output : outputs) {
        auto encoder = output ? obs_output_get_video_encoder(output) : nullptr;
        const char *codec = encoder ? obs_encoder_get_codec(encoder) : nullptr;
        const bool supported = codec && (strcmp(codec, "h264") == 0 || strcmp(codec, "hevc") == 0);
        // obs_output_get_video_encoder() returns a borrowed pointer. The
        // output owns the reference; releasing it here corrupts encoder lifetime.
        if (!supported) {
            s.Fail("Choose an H.264 or HEVC encoder for the TikTok vertical output.");
            return false;
        }
    }
    auto &account = s.live.account;
    account.rapidapi_key = QString::fromStdString(config.rapidApiKey);
    account.mobile = config.client == "mobile";
    const QJsonObject devices = config.deviceProfiles;
    account.device_profile = devices.value(QString::fromStdString(config.client)).toObject();
    account.device_id = account.device_profile.value("device_id").toString();
    account.install_id = account.device_profile.value("install_id").toString();
    account.live_studio_version = account.device_profile.value("live_studio_version").toString("1.27.0");
    QString cookieError;
    account.cookie_jar = read_tiktok_cookie_file(QString::fromStdString(config.cookieFilePath), &cookieError);
    if (!cookieError.isEmpty()) { s.Fail(cookieError); return false; }
    s.signer.api_key = account.rapidapi_key;
    if (!s.signer.valid()) { s.Fail("Enter a valid RapidAPI key."); return false; }
    if (!s.Reserve(AccountKey(account.cookie_jar), s.accountLease)) {
        s.Fail("This TikTok account already has a starting or running target."); return false;
    }
    try {
        WaitForNetwork("Preparing TikTok LIVE…", [&] {
            TikTokRequestCancellation cancellation(&s.cancelled);
            const auto error = initialize_tiktok_account(account);
            if (!error.isEmpty()) { s.Fail(error); return; }
            QString startError;
            s.live = create_tiktok_live(account, QString::fromStdString(config.title),
                QString::fromStdString(config.topicId), QString::fromStdString(config.gameId), config.matureContent,
                &startError, config.UsesDualLayout(), config.liveSettings);
            if (!startError.isEmpty()) { s.Fail(startError); return; }
            if (!s.Reserve("room:" + s.live.room_id.toUtf8(), s.roomLease)) {
                s.live.created_by_us = false;
                s.Fail("This TikTok room is already used by another target."); return;
            }
            s.frameInput.aid = account.mobile ? "1233" : "8311";
            s.frameInput.mobile = account.mobile;
            s.frameInput.sdk_context = mobile_frame_context(account.device_profile);
            s.frameInput.device_id = account.device_id;
            s.frameInput.uid = s.live.owner_user_id;
            s.frameInput.room_id = s.live.room_id;
            SignedSeiConfig sei{s.frameInput.aid, s.frameInput.uid, s.frameInput.device_id, s.frameInput.room_id, account.mobile};
            auto batch = FrameSignClient::fetch_batch(s.signer, s.frameInput, QDateTime::currentSecsSinceEpoch(), 300, 1, &s.cancelled);
            if (!batch.valid()) { s.Fail(batch.error); return; }
            for (auto output : outputs) {
                auto feed = std::make_unique<State::Feed>();
                feed->owner = &s;
                feed->output = output;
                feed->metadata = std::make_unique<SignedSeiSession>(sei);
                feed->metadata->merge_signatures(batch.signatures);
                s.feeds.push_back(std::move(feed));
            }
        }, &s.cancelled);
    } catch (const std::exception &error) { s.Fail("TikTok session preparation failed: " + QString::fromUtf8(error.what())); }
    QJsonObject resolvedDevices = devices;
    if (account.has_device() || (account.mobile && !account.device_profile.isEmpty())) {
        QJsonObject updated = account.device_profile;
        updated.insert("device_id", account.device_id);
        updated.insert("install_id", account.install_id);
        if (!account.mobile) updated.insert("live_studio_version", account.live_studio_version);
        resolvedDevices.insert(QString::fromStdString(config.client), updated);
        if (saveDevices) saveDevices(resolvedDevices);
    }
    if (s.cancelled) {
        std::lock_guard lock(s.errorMutex);
        s.error = "TikTok connection cancelled."; s.failed = true;
    }
    if (s.failed) { Stop(); return false; }
    if (config.monitorViolations) {
        auto safetyConfig = config;
        safetyConfig.deviceProfiles = resolvedDevices;
        s.safetyContext = MakeTikTokSafetyContext(safetyConfig);
    }
    for (const auto& feed : s.feeds) {
        obs_output_add_packet_callback(feed->output, State::Packet, feed.get());
        signal_handler_connect(obs_output_get_signal_handler(feed->output), "stop", State::OutputStopped, feed.get());
        feed->stopSignalConnected = true;
    }
    s.monitor.start(250);
    s.heartbeat = std::thread([&s] {
        TikTokRequestCancellation cancel(&s.cancelled);
        int failures = 0;
        while (!s.Wait(10)) {
            try {
                auto error = ping_tiktok_live(s.live, s.sending ? 2 : 1);
                if (error.isEmpty()) failures = 0;
                else if (++failures >= 3) { s.Fail("TikTok heartbeat failed: " + error); return; }
            } catch (...) { s.Fail("TikTok heartbeat failed."); return; }
        }
    });
    s.signatures = std::thread([&s] {
        qint64 nextMobile = QDateTime::currentSecsSinceEpoch() + 15;
        while (!s.Wait(1)) {
            const auto now = QDateTime::currentSecsSinceEpoch();
            if (s.frameInput.mobile ? now < nextMobile : s.feeds.front()->metadata->cache_last_timestamp() > now + 60) continue;
            try {
                const auto batch = FrameSignClient::fetch_batch(s.signer, s.frameInput, now, 300, 1, &s.cancelled);
                if (batch.valid()) {
                    for (const auto& feed : s.feeds) feed->metadata->merge_signatures(batch.signatures);
                    nextMobile = QDateTime::currentSecsSinceEpoch() + 15;
                } else {
                    if (s.feeds.front()->metadata->cache_last_timestamp() < now - (s.frameInput.mobile ? 25 : 0)) {
                        s.Fail(batch.error); return;
                    }
                    if (s.Wait(5)) return;
                }
            } catch (...) { s.Fail("TikTok frame signing failed."); return; }
        }
    });
    return true;
}

void TikTokLiveSession::Stop()
{
    auto &s = *state_;
    // Stop can be reached from output callbacks and teardown paths. Only one
    // caller may remove packet callbacks, join workers, and end the LIVE.
    if (s.stopping.exchange(true, std::memory_order_acq_rel)) return;
    s.monitor.stop();
    for (const auto& feed : s.feeds) if (feed->output) {
        State::Report(*feed, "session_stop");
        if (feed->stopSignalConnected) {
            signal_handler_disconnect(obs_output_get_signal_handler(feed->output), "stop", State::OutputStopped, feed.get());
            feed->stopSignalConnected = false;
        }
        obs_output_remove_packet_callback(feed->output, State::Packet, feed.get());
        feed->output = nullptr;
    }
    s.cancelled = true;
    s.wake.notify_all();
    if (!s.heartbeat.joinable() && !s.signatures.joinable() && s.live.room_id.isEmpty()) { s.ReleaseLeases(); return; }
    try {
        WaitForNetwork("Ending TikTok LIVE…", [&] {
            if (s.heartbeat.joinable()) s.heartbeat.join();
            if (s.signatures.joinable()) s.signatures.join();
            auto error = (s.live.created_by_us || s.adopted) ? end_tiktok_live(s.live) : QString();
            if (!error.isEmpty()) {
                std::lock_guard lock(s.errorMutex);
                s.error += (s.error.isEmpty() ? QString() : "\n") +
                    QStringLiteral("Could not confirm that TikTok ended the LIVE. Check TikTok. ") + error;
            }
        });
    } catch (...) {
        if (s.heartbeat.joinable()) s.heartbeat.join();
        if (s.signatures.joinable()) s.signatures.join();
    }
    if (s.safety) {
        FinishTikTokSafety(std::move(s.safety));
    }
    s.safetyContext.reset();
    s.ReleaseLeases();
}

QString TikTokLiveSession::Error() const
{
    std::lock_guard lock(state_->errorMutex);
    auto error = state_->error;
    if (!state_->signer.api_key.isEmpty()) error.replace(state_->signer.api_key, "<redacted>");
    return error;
}
void TikTokLiveSession::ConfirmStarted()
{
    auto& s = *state_;
    s.adopted = true;
    if (s.safetyContext && !s.safety) {
        s.safety = std::make_unique<TikTokSafetyMonitor>(std::move(*s.safetyContext));
        s.safetyContext.reset();
        s.safety->Start();
    }
}
void TikTokLiveSession::CancelPreparation() { state_->cancelled = true; state_->wake.notify_all(); }
std::string TikTokLiveSession::Server(bool landscape) const
{
    return (landscape ? state_->live.dual_server : state_->live.server).toStdString();
}
std::string TikTokLiveSession::Key(bool landscape) const
{
    return (landscape ? state_->live.dual_key : state_->live.key).toStdString();
}
