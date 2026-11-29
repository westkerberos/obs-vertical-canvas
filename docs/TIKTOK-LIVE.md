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

The default option reuses existing OBS encoders instead of defining a second set of video/audio settings:

| TikTok feed | Encoder source | Required state |
|---|---|---|
| Portrait | Video/audio encoders already assigned to the Vertical Canvas TikTok output | Vertical output must have its video encoder attached. For Twitch EBC reuse, start Twitch first and wait for the 1080×1920 portrait track |
| Landscape | Video encoder and audio encoder 0 from OBS's primary Main Canvas streaming output | Start a horizontal Main Canvas stream first |

These prerequisites are independent. Twitch EBC being active does not satisfy the Main Canvas requirement. YouTube horizontal/Main Canvas being active does not create Twitch EBC's portrait track.

### Pre-flight warnings

Vertical Canvas now checks these conditions before starting:
- **Twitch EBC missing:** if a destination is configured to reuse EBC but no active portrait track is found, the dialog recommends starting Twitch first. The user can cancel or explicitly continue with an independent vertical encoder; continuing may add NVENC load.
- **Main Canvas missing:** if TikTok automatic Dual LIVE cannot obtain the horizontal Main Canvas output, OBS shows a specific warning explaining that a horizontal stream must be started first.

The EBC pre-flight also runs for Start All. The default choice is the safe/cancel path rather than silently creating an extra encoder.

### Advanced manual override

Turn off the automatic reuse option to configure independent portrait/landscape layouts. The manual editor supports separate scenes/canvases, width/height, video encoders, bitrate, frame-rate divisor, Fit/Crop framing, shared/independent audio and encoder properties. Use it only when you want layouts different from your existing Vertical and Main Canvas outputs.

### Failure, reconnect guard and manual retry

Portrait and Landscape use separate RTMP output transports. A Landscape transport failure must not end the Portrait output or the managed TikTok LIVE session.

This branch adds monitoring of the Landscape output's OBS `reconnect`, `reconnect_success` and `stop` signals. If it detects three reconnect events within one 20-second window, it marks Landscape as failed and stops only that secondary transport. A terminal Landscape stop while Portrait is still active is surfaced through the same failure state. This is intended to prevent OBS from looping indefinitely when a TCP connection is accepted and then reset immediately after media starts. It also checks the startup handoff: Landscape starts during preparation, before Portrait, so a Landscape transport that has already stopped is detected once Portrait becomes active.

When this happens:
- Portrait remains live; the dock status reports that Landscape failed.
- The stream menu exposes **Retry TikTok Landscape** once OBS has finished stopping the failed transport. If the menu was already open while it was stopping, close and reopen it.
- Manual retry reuses the exact Landscape RTMP server and key TikTok supplied for the current LIVE session. It does not switch hosts, reuse credentials from a previous session, or replace the configured Main Canvas encoder.
- An OBS retry-start result is not proof that TikTok is receiving the feed. Confirm Portrait and Landscape in TikTok.

The current integration consumes one Landscape RTMP URL from TikTok's response. It does not currently have a validated alternate Landscape host to fail over to automatically. A host switch must only use another candidate explicitly supplied and supported by TikTok for the same current-session Landscape key; a hostname seen in an older session is not a safe fallback. Startup diagnostics also enumerate RTMP URL candidate field paths and hostnames from TikTok's `stream_url` and `multi_stream_url` objects; URL paths and stream keys are intentionally omitted. This is evidence gathering only and does not activate any alternate URL.

A deliberate user stop of the TikTok destination still tears down the managed LIVE session and both feeds. Check the OBS log for the specific RTMP send/connect error before changing encoder or ingest settings. The automatic Main Canvas HEVC/H.265 encoder reuse is preserved.

## What this integration does not do

- It does not replace OBS's global Main Canvas streaming service.
- It does not make Multistream a second TikTok signing/session engine.
- It does not make every TikTok account eligible for Dual LIVE or guarantee ingest availability.
- It does not create an additional third encoder set in automatic mode.
- It does not make an unsigned CI artifact a production installer.

## Verification status

The 27 November 13:01 OBS 33.0.3 log used Multistream 1.0.10 and Vertical Canvas 1.6.7. Twitch EBC started first; the 1080×1920 encoder was found/reused; YouTube horizontal/Main Canvas started; TikTok Portrait and Landscape then connected and stayed active until manual stop with no TikTok RTMP send errors in that session.

Vertical Canvas 1.6.8 and the paired Multistream 1.0.10 branch have since passed Windows x64 compile/package CI. The reconnect-guard/manual-retry changes in this branch are still pending Windows x64 CI and OBS runtime validation; they are not present in an already-installed 1.6.8 DLL. CI success alone is not runtime proof. The built test pair still needs a runtime regression test for Dual LIVE failure/reconnect and a longer soak.

## Troubleshooting checklist

When TikTok fails to start, collect:
- OBS version and Windows version.
- Multistream and Vertical Canvas versions/commit SHAs.
- Which output was active first: Twitch EBC, YouTube Vertical, Main Canvas horizontal, Instagram, TikTok.
- Whether the error was EBC-unavailable or Main-Canvas-unavailable.
- Whether the failing feed was Portrait or Landscape.
- The relevant redacted OBS log section.

Do not attach cookie files, API keys, stream keys or unredacted OBS profiles.
