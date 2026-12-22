# WEST Gaming Vertical Canvas for OBS Studio

A WEST Gaming-maintained fork of [Aitum Vertical Canvas](https://github.com/Aitum/obs-vertical-canvas). It is the vertical-output and TikTok runtime half of the matched WEST Gaming OBS streaming stack.

**Current merged stack — 27 November 2026:** OBS Studio 33.0.3 · Vertical Canvas 1.6.8 · Aitum Multistream 1.0.10 · Windows x64.

## Current paired testing candidate — 22 December 2026

The latest official Aitum releases are now integrated in the WEST testing branches. These are **private engineering/test candidates, not merged releases**:

| Component | Candidate | Branch / HEAD | Windows x64 CI artifact | Artifact SHA-256 |
|---|---|---|---|---|
| WEST Vertical Canvas | Aitum 1.6.9 + WEST TikTok/EBC work | [PR #17](https://github.com/westkerberos/obs-vertical-canvas/pull/17), `integration/west-vertical-1.6.9`, `4f6365fe3c427745105759cf854baaa669b4f6f3` | [CI #50359037209](https://github.com/westkerberos/obs-vertical-canvas/actions/runs/50359037209), `vertical-canvas-1.6.9-windows-x64-ef42bd8c3` (artifact ID `17255775146`) | `332e2605b5368a0b8bcf7047ce081701b4c96486ed385b6de813db96d60b4bd` |
| WEST Aitum Multistream | Aitum 1.1.0 + WEST EBC/Instagram work | [PR #7](https://github.com/westkerberos/obs-aitum-multistream/pull/7), `integration/west-multistream-1.1.0`, `8570146aa5e69242c64aa18169fcfe9ba9d6586d` | [CI #51123003931](https://github.com/westkerberos/obs-aitum-multistream/actions/runs/51123003931), `aitum-multistream-1.1.0-windows-x64-25c0f1ba0` (artifact ID `17574338869`) | `1799525fa48706da44b9aad0406557c9fad40126c610f1cf97b5038e542b634e` |

Both builds target **OBS Studio 33.0.3 / Windows x64** and passed Windows build, package and artifact upload. Vertical also passed its TikTok Relay Control Protocol test. Formatting jobs were skipped by the workflow configuration; Linux/macOS jobs are intentionally out of scope.

The pair retains the official 1.6.9 encoder-reuse shutdown fix and Multistream 1.1.0 profile rename/duplicate, X URL, Vimeo and keyless WHIP/SRT/RIST changes, alongside WEST's EBC lifecycle/lease handling, global NVENC preset selector, exact-resolution EBC portrait selection, TikTok reconnect isolation/manual Landscape retry, Instagram encoder-mode switch, and the existing Main Canvas encoder reuse path.

**Runtime status: not validated on the user's OBS installation yet.** No live Twitch/YouTube/Instagram/TikTok tests, repeated start/stop cycles, OBS close/reopen tests, or full paired regression have been completed for this pair. Keep both PRs open as drafts; do not replace the current working installation or call these production-ready solely because CI is green.

OBS 33.0.3 remains the latest stable host. DroidCam OBS 2.5.1 remains the latest official version checked; its OBS 33 installer exists, but no update is needed unless the installed module is older. The custom DirectShow MJPEG patch is already based on OBS 33.0.3 and does not need rebasing while that remains the current OBS release.

## What this fork owns

- Vertical canvas, scenes, source layout and preview.
- Vertical output creation and encoder assignment.
- Twitch Enhanced Broadcasting portrait-video encoder lookup/reuse, including an independent fallback when explicitly selected.
- Native TikTok destination/runtime: Custom RTMP, LIVE Studio Desktop/Mobile, Streamlabs, account/session handling, signing, safety options and Dual LIVE.
- Pre-flight checks for missing Twitch EBC portrait track and missing Main Canvas output in TikTok Dual LIVE.
- Recording/replay/virtual-camera paths kept separate from stream-only encoder reuse.

The matching [WEST Aitum Multistream fork](https://github.com/westkerberos/obs-aitum-multistream) owns Twitch EBC negotiation/output and the Multistream vertical-destination bridge. Do not replace either WEST fork with its official upstream binary; that would remove custom integrations.

## Current merged integration

- Vertical Canvas: [1.6.8 main branch](https://github.com/westkerberos/obs-vertical-canvas/tree/main) — Merged to main as commit `8c64a52994fd10fbc2414ea7bf98e7ee02975f42`; the post-merge Windows x64 build passed in [CI #46036075188](https://github.com/westkerberos/obs-vertical-canvas/actions/runs/46036075188), artifact `vertical-canvas-1.6.8-windows-x64-8c64a5299`.
- Multistream: **1.0.10**, merged to main as commit `6d4c0922f60ddd0012778c69dc7584a0cef55d15` ([PR #2](https://github.com/westkerberos/obs-aitum-multistream/pull/2)); post-merge Windows x64 build passed on Multistream main in [CI #46036486335](https://github.com/westkerberos/obs-aitum-multistream/actions/runs/46036486335), artifact `aitum-multistream-1.0.10-windows-x64-6d4c0922f`.
- OBS DirectShow native MJPEG patch: merged into [maintenance repo main](https://github.com/westkerberos/ChatGPT/commit/ae7cc2dbcf71a3f6be74579577d47fd90fa452b3); the OBS 33.0.3 Windows x64 build passed in [CI #46035805651](https://github.com/westkerberos/ChatGPT/actions/runs/46035805651).
- DroidCam OBS: official 2.5.1 is current; the startup log reports release 251. Use the [OBS 33-specific 2.5.1 installer](https://github.com/dev47apps/droidcam-obs-plugin/releases/download/2.5.1/DroidCamOBS.Setup.2.5.1.obs33_1.exe) if reinstalling.

The exact commit/version matrix, encoder routing, component ownership, start order, runtime evidence and pending tests live in the [WEST Gaming Streaming Stack source of truth](docs/WEST-GAMING-STREAMING-STACK.md).

## Operator start order

1. Start Twitch EBC and wait for connection/track creation.
2. Start YouTube Vertical.
3. Start YouTube Horizontal/Main Canvas.
4. Start Instagram Vertical.
5. Start TikTok Dual LIVE.

TikTok Portrait can reuse the Twitch EBC 1080×1920 track. TikTok Landscape reuses the active OBS Main Canvas video/audio encoders. These are separate prerequisites; Twitch alone does not satisfy the Main Canvas requirement. The plugin now displays specific prompts instead of silently falling back when those dependencies are missing.

## Documentation

- [WEST Gaming streaming stack — source of truth](docs/WEST-GAMING-STREAMING-STACK.md)
- [Repeatable OBS/plugin update procedure](docs/UPDATE-PROCEDURE.md)
- [Next-chat handoff and exact current stack manifest](docs/NEW-CHAT-START-HERE.md)
- [Build and runtime verification](docs/BUILD-AND-TESTING.md)
- [TikTok LIVE setup and Dual LIVE](docs/TIKTOK-LIVE.md)
- [Upstream differences](docs/UPSTREAM-DIFFERENCES.md)
- [Source and licensing review](docs/LICENSING-NOTES.md) · [File-level inventory](docs/LICENSING-INVENTORY.md)

## Distribution status

The source branches and Windows CI artifacts are engineering/test builds, not a stable public WEST Gaming release. The TikTok-native source still has unresolved licensing/provenance questions described in the licensing documents. Do not publish or redistribute a combined binary or claim license clearance until those issues are remediated or independently cleared. This is not legal advice.

## Upstream

- [Aitum Vertical Canvas](https://github.com/Aitum/obs-vertical-canvas)
- [Aitum Multistream](https://github.com/Aitum/obs-aitum-multistream)
- [OBS Studio](https://github.com/obsproject/obs-studio)
