# WEST Gaming Vertical Canvas for OBS Studio

A WEST Gaming-maintained fork of [Aitum Vertical Canvas](https://github.com/Aitum/obs-vertical-canvas). It is the vertical-output and TikTok runtime half of the matched WEST Gaming OBS streaming stack.

**Current merged stack — 27 November 2026:** OBS Studio 33.0.3 · Vertical Canvas 1.6.8 · Aitum Multistream 1.0.10 · Windows x64.

## Current paired testing candidate — 22 December 2026

These are **private engineering/test candidates, not merged releases**. Previous ZIPs from the earlier, now-replaced commits are obsolete and must not be installed.

| Component | Candidate scope | Branch / HEAD | Windows x64 CI | Artifact |
|---|---|---|---|---|
| WEST Vertical Canvas | Aitum 1.6.9 build target; established TikTok runtime restored from WEST main; separate Instagram EBC route | [PR #17](https://github.com/westkerberos/obs-vertical-canvas/pull/17), `integration/west-vertical-1.6.9`, `75db1216ac062425681128f3d2af01639ddd4c95` | [Run #51167072882](https://github.com/westkerberos/obs-vertical-canvas/actions/runs/51167072882) — in progress | Pending |
| WEST Aitum Multistream | Aitum 1.1.0; Instagram editor and restored native Vertical TikTok editor | [PR #7](https://github.com/westkerberos/obs-aitum-multistream/pull/7), `integration/west-multistream-1.1.0`, `5467434c19438b93385bec08805d75d7acd2214a` | [Run #51166478217](https://github.com/westkerberos/obs-aitum-multistream/actions/runs/51166478217) — passed | `aitum-multistream-1.1.0-windows-x64-b1d7ddae1` · artifact ID `17590709900` · outer ZIP SHA-256 `eea6b42f8dd3b04cb8855ce1e34e6479e0f71bcb83310b2f6f4d52770c7b734b` |

The candidate pair targets **OBS Studio 33.0.3 / Windows x64**. Do not use artifacts from earlier commits; use only artifacts generated from the heads shown above after the Vertical Windows job passes.

TikTok preservation is deliberate: `vertical-canvas.hpp`, `multi-canvas-source.c`, `src/tiktok-output-session.cpp/.h`, `src/tiktok-live-session.cpp`, `src/tiktok-native/live_client.cpp`, `src/tiktok-native/sei_metadata.cpp` and `docs/TIKTOK-LIVE.md` match WEST `main` byte-for-byte. `vertical-canvas.cpp` is based on WEST `main` with Instagram-only EBC lookup/routing and settings persistence added. No experimental TikTok reconnect guard, automatic Landscape retry, packet-signing refactor or new TikTok failure-state logic is included. In Multistream, vertical TikTok creation/editing is routed through `WizardInfoVerticalTikTok()`; the Main Canvas generic RTMP page is unchanged.

**Runtime status: not validated on the user's OBS installation.** Live Twitch/YouTube/Instagram/TikTok sessions, repeated start/stop, OBS close/reopen, and fault-isolation tests remain pending. Both PRs stay open as drafts; do not replace the working installation or call these production-ready because CI is green.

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
