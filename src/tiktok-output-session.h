#pragma once

#include "tiktok-live-session.h"
#include <QString>
#include <atomic>
#include <functional>
#include <memory>
#include <string>

class TikTokOutputSession {
public:
    TikTokOutputSession();
    ~TikTokOutputSession();
    bool Start(const TikTokOutputConfig &config, obs_output *output,
        std::function<void(const QJsonObject &)> saveDevices,
        std::function<void(const QString &)> landscapeFailure = {});
    bool LandscapeFailed() const;
    bool LandscapeActive() const;
    bool LandscapeRetryAvailable() const;
    bool RetryLandscape(QString *error = nullptr);
    bool PortraitRetryAvailable() const;
    bool RetryPortrait(QString *error = nullptr);
    void ConfirmStarted();
    void CancelPreparation();
    void Stop();
    QString Error() const;
    std::string Server() const;
    std::string Key() const;

private:
    struct DualFeedState;
    std::unique_ptr<DualFeedState> dual_;
    std::unique_ptr<TikTokLiveSession> liveStudio_;
    obs_output *primaryOutput_ = nullptr;
    std::string streamlabsAccessToken_;
    std::string streamlabsId_;
    std::string server_;
    std::string key_;
    QString error_;
    std::atomic_bool stopping_{false};
    bool streamlabsStarted_ = false;
};
