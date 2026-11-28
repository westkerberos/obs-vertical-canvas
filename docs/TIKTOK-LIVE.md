# TikTok LIVE in WEST Gaming Vertical Canvas

This guide describes the WEST Gaming TikTok destination/runtime in Vertical Canvas. The matching WEST Gaming Aitum Multistream fork provides the configuration/list/start-stop bridge and Twitch EBC output; it does not implement a second TikTok runtime.

**Current target:** OBS 33.0.3 · Vertical Canvas 1.6.8 · Aitum Multistream 1.0.10. See [the full stack source of truth](WEST-GAMING-STREAMING-STACK.md) and [update procedure](UPDATE-PROCEDURE.md) before replacing either plugin.

## Connection methods

| Method | Credentials / endpoint | What it does |
|---|---|---|
| Custom RTMP / stream key | Server URL and stream key | Uses the normal RTMP output path; does not create a TikTok-native room through the LIVE Studio session flow |
| TikTok LIVE Studio — Desktop | RapidAPI signing key and cookie file, or QR login | Creates/resumes a TikTok LIVE session, obtains dynamic ingest details and manages session lifecycle |
| TikTok LIVE Studio — Mobile | RapidAPI key, cookie file or QR login, mobile device profile | Uses mobile request/device profile; Camera LIVE and screen capture are different modes |
| Streamlabs Desktop | Streamlabs access token | Uses Streamlabs account/category and stream flow |

The editor also supports LIVE title/topic/game selection, gifts/comments, content disclosure, mature-content settings, account refresh, quota feedback and safety/violation workflows where supported.

## Recommended destination start sequence

The current stack has two separate encoder prerequisites. Use this order:

1. Start Twitch EBC; wait until it is connected and its portrait tracks are created.
2. Start YouTube Vertical so it can reuse the 1080×1920 EBC portrait video encoder.
3. Start YouTube Horizontal (or another Main Canvas horizontal output).
4. Start Instagram Vertical if it is configured to reuse EBC.
5. Start TikTok Dual LIVE.

YouTube Vertical and Instagram only depend on Twitch EBC when their selected video encoder is set to reuse its portrait track. TikTok Dual LIVE has the additional Main Canvas dependency described below.

## Credentials and local data

- The RapidAPI key is masked in the editor. Masking is display-only, not encryption at rest.
- The OBS/plugin profile stores TikTok connection settings and the cookie-file path. Protect the profile and cookie file like credentials.
- Mobile device/install identifiers and device profiles are persisted so reconnects can reuse the local identity.
- Never publish cookie files, RapidAPI keys, Streamlabs tokens, full OBS profiles or logs containing credentials/account identifiers.
- Account refresh and eligibility checks make network requests but do not start a LIVE.

## Dual LIVE — Portrait + Landscape

Dual LIVE requires an eligible TikTok account and a supported LIVE Studio method. The documented paired-feed modes are:
- TikTok LIVE Studio Desktop.
- TikTok LIVE Studio Mobile **Camera LIVE**.

Mobile screen capture, Streamlabs and Custom RTMP do not use this paired-feed mode.

### Automatic encoder reuse

The default automatic option reuses existing OBS encoders instead of defining a second set of video/audio settings. These source assignments are fixed for the current WEST profile:

| TikTok feed | Encoder source | Required state |
|---|---|---|
| Portrait | Exact-resolution portrait video encoder negotiated by Twitch EBC and assigned to the Vertical Canvas TikTok output; current required track is **1080×1920** | Start Twitch EBC first and wait for the exact 1080×1920 track. A 360×640 track is not an acceptable substitute |
| Landscape | Video encoder and audio encoder 0 from **YouTube Horizontal / OBS Main Canvas** | Start the YouTube horizontal Main Canvas stream first. In this profile it reuses the same 2560×1440 HEVC/H.265 25 Mbps encoder; it never takes a Twitch EBC encoder |

These prerequisites are independent and belong to different output paths. **In the current WEST Gaming profile, TikTok Portrait uses the portrait encoder supplied by Twitch EBC** (when EBC reuse is selected); **TikTok Landscape reuses the active Main Canvas horizontal output, which is YouTube Horizontal in this profile**. The 2560×1440 HEVC/H.265 encoder at 25 Mbps on that Main Canvas route is YouTube's encoder, not Twitch's. Twitch EBC is a separate Multistream-managed output with its own negotiated encoder group and RTMP connection. Do not infer encoder ownership from H.264/HEVC or bitrate; verify the output and encoder identity in the log.

Twitch EBC being active does not satisfy the Main Canvas requirement. YouTube horizontal/Main Canvas being active does not create Twitch EBC's portrait track.

### Mandatory pre-flight rules

- **Twitch EBC Portrait track missing:** the TikTok Portrait output must not start. There is no resolution downgrade to 360×640 and no automatic independent NVENC fallback. The current profile requires the exact 1080×1920 portrait track. Individual start is rejected; Start All skips only that EBC-dependent destination and continues with unrelated enabled outputs.
- **YouTube Main Canvas missing:** TikTok Dual LIVE is blocked with a clear OBS-level warning. Twitch EBC is not a substitute for YouTube Horizontal.
- These rules apply whether TikTok is started individually or through Start All. An independent/manual layout is available only when the user deliberately selects the advanced manual override; it is never offered automatically to compensate for a missing EBC track.

### Advanced manual override

Turn off the automatic reuse option to configure independent portrait/landscape layouts. The manual editor supports separate scenes/canvases, width/height, video encoders, bitrate, frame-rate divisor, Fit/Crop framing, shared/independent audio and encoder properties. Use it only when you want layouts different from your existing Vertical and Main Canvas outputs.

### Failure and stop behaviour

Portrait and Landscape use separate RTMP output transports within the same TikTok LIVE session. A Landscape-only transport failure is logged and can be retried by OBS; it must not force-stop Portrait. If the primary Portrait session itself ends, cleanup may stop the paired TikTok Landscape output, but must not stop Twitch EBC, YouTube Horizontal, Instagram or any unrelated destination. A deliberate user stop of TikTok tears down only the TikTok session and its two feeds.

**Fault isolation is mandatory:** a platform policy rejection, TikTok status response, RTMP disconnect or output-stop callback must not close OBS or stop unrelated platform outputs. During OBS exit, callbacks are disconnected, asynchronous stops are awaited, and shared output/encoder/canvas references are retained if OBS has not confirmed them inactive. The goal is no WEST-plugin-induced crash on an external platform stop or on normal OBS shutdown; it is not a claim that OBS is immune to unrelated core, driver or third-party faults.

Check the OBS log for the specific RTMP send/connect error before changing codec, bitrate or ingest settings.

## What this integration does not do

- It does not replace OBS's global Main Canvas streaming service.
- It does not make Multistream a second TikTok signing/session engine.
- It does not make every TikTok account eligible for Dual LIVE or guarantee ingest availability.
- It does not create an additional third encoder set in automatic mode.
- It does not make an unsigned CI artifact a production installer.

## Verification status

The 27 November 13:01 OBS 33.0.3 log used Multistream 1.0.10 and Vertical Canvas 1.6.7. Twitch EBC started first; the 1080×1920 encoder was found/reused; YouTube horizontal/Main Canvas started; TikTok Portrait and Landscape then connected and stayed active until manual stop with no TikTok RTMP send errors in that session.

Vertical Canvas 1.6.8 and the paired Multistream 1.0.10 branch have since passed Windows x64 compile/package CI. The exact 1.6.8 pair still needs an OBS runtime regression test, including the optional Safe Areas checkbox, all connection methods, Dual LIVE failure/reconnect and a longer soak. CI success alone is not runtime proof.

## Troubleshooting checklist

When TikTok fails to start, collect:
- OBS version and Windows version.
- Multistream and Vertical Canvas versions/commit SHAs.
- Which output was active first: Twitch EBC, YouTube Vertical, Main Canvas horizontal, Instagram, TikTok.
- Whether the error was EBC-unavailable or Main-Canvas-unavailable.
- Whether the failing feed was Portrait or Landscape.
- The relevant redacted OBS log section.

Do not attach cookie files, API keys, stream keys or unredacted OBS profiles.
