# Build and verification — WEST Gaming Vertical Canvas

**Status date:** 28 November 2026  
**Target:** OBS Studio 33.0.3 · Windows x64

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

## Supported host and architecture — Windows x64 only

The operator's machine runs **64-bit Windows (x64)**. This is the only supported build, package and runtime-test target for this WEST Gaming deployment.

- Build the OBS plugins with the Windows x64 target (x64) on the Windows runner (windows-2025).
- Produce and retain only windows-x64 plugin artifacts for this deployment.
- Do **not** schedule or run Win32/x86, Windows ARM/ARM64, Linux (x86_64 or ARM), or macOS (Intel, Apple Silicon or universal) builds or runtime tests. They are outside scope and provide no value for the user's installation.
- Reusable workflows must default to Windows-only and every manual/automatic caller must set windowsOnly: true. Do not opt into the non-Windows matrix.
- A small Linux runner used only for CI orchestration/metadata is not a Linux build target; it must never compile or package a Linux plugin for this project.

Any future build/test plan, release checklist or handoff must preserve this Windows x64-only rule. Do not spend CI time or troubleshooting effort on another operating system or architecture.

## Matched source branches

- Vertical Canvas 1.6.8: [main](https://github.com/westkerberos/obs-vertical-canvas/tree/main)
- Aitum Multistream 1.0.10: [main](https://github.com/westkerberos/obs-aitum-multistream/tree/main)
- OBS DirectShow patch: [obs-33.0.3-native-mjpeg](https://github.com/westkerberos/ChatGPT/tree/obs-33.0.3-native-mjpeg)

The two Aitum components must be installed and tested as a pair. Multistream owns Twitch EBC negotiation and its Main Canvas output; Vertical Canvas owns portrait destinations, EBC portrait-video encoder reuse and TikTok runtime/Dual LIVE.

## Build configuration

The Vertical Canvas and Multistream fork buildspecs are pinned to OBS source **33.0.3** and the Windows obs-deps/Qt6 snapshots dated **2026-10-23**. Vertical Canvas declares **1.6.8** and includes the optional upstream Safe Areas preview toggle, disabled by default. Multistream declares **1.0.10** and includes the upstream Vertical destination reload after OBS finishes loading.

Do not replace either fork with the upstream Aitum binary; it would remove WEST custom code. Do not copy upstream's old OBS 31.1.0 buildspec over the OBS 33.0.3 dependency pin.

## Latest Windows x64 CI

| Component | Run | Commit | Artifact | Result |
|---|---|---|---|---|
| Vertical Canvas 1.6.8 | [#46036075188](https://github.com/westkerberos/obs-vertical-canvas/actions/runs/46036075188) | merged main `8c64a52994fd10fbc2414ea7bf98e7ee02975f42` | vertical-canvas-1.6.8-windows-x64-8c64a5299 (artifact ID `15217901109`) | **Success** |
| Multistream 1.0.10 | [#46036486335](https://github.com/westkerberos/obs-aitum-multistream/actions/runs/46036486335) | merged main `6d4c0922f60ddd0012778c69dc7584a0cef55d15` | aitum-multistream-1.0.10-windows-x64-6d4c0922f (artifact ID `15219040196`) | **Success** |
| OBS 33.0.3 win-dshow.dll patch | [#46035805651](https://github.com/westkerberos/ChatGPT/actions/runs/46035805651) | source head `80c45786d1cb4659a364b17580d937aaeaa518dc`; merged main `ae7cc2dbcf71a3f6be74579577d47fd90fa452b3` | obs-33.0.3-native-mjpeg-win-dshow (artifact ID `15215599998`) | **Success** |

The Aitum workflows are Windows-only; formatting and non-Windows jobs are skipped. The DirectShow run builds the OBS win-dshow target separately. These results establish compile/package success only, not complete runtime validation.

### Verified artifact hashes

- Vertical Canvas 1.6.8 outer Actions ZIP: `be84f005d1ad0046a24313153c36ed8428124e898d8ca7e206e63fb95600eee1`; ProgramData ZIP: `58b617539bb7c2c1dee53db2e9a719f49f8453b68fb35e7a97cb94f39effe813`; DLL: `3636abb099d425373911b507a8da344bc3169bd0e30d41827d6fbe735a8845db`.
- Multistream 1.0.10 outer Actions ZIP: `f2d08b6b0832c336e80e4e65eb5a9dfc6f7f679f4c2ae3104d1273441c440d04`; ProgramData ZIP: `5b16036008d5cb6781880c0dfd493e84a5c8c5512f2aeaec7b19b6bd6a1e69c3`; DLL: `47a39f4236282b1bfbd58d28b22dd74ed6f1072446d63baabf4d1a891ddbe0a3`.
- DirectShow win-dshow Actions ZIP: `88dff9f2b12b735370d5f7928fef91a8c476627c67a43f4b2e813b3777cd9cc6`; DLL: `ebd7b77e9da422f9a6ed72bc4661c8387e8889d1bcc1d5efd1bac2fcf1ecf9ad`.

## Runtime evidence from 27 November

The user supplied two OBS 33.0.3 logs.

**12:50 session (Multistream 1.0.9, Vertical Canvas 1.6.7):**
- A TikTok start without Main Canvas failed with the explicit message that the OBS Main Canvas streaming output was unavailable.
- A later attempt before Twitch EBC was active used the independent vertical-encoder fallback in the prior implementation. This is historical evidence, not an allowed behavior in the required target build.
- After Twitch EBC started, Vertical Canvas found/reused the 1080×1920 portrait track; TikTok Portrait and Landscape connected and stayed active until manual stop.
- Earlier Landscape attempts saw RTMP socket resets. The logs do not prove those resets were caused solely by the fallback encoder.

**13:01 session (Multistream 1.0.10, Vertical Canvas 1.6.7):**
- Twitch EBC started first and created five H.264 video tracks including 1080×1920.
- YouTube horizontal/Main Canvas started after Twitch.
- TikTok then reused the negotiated EBC portrait encoder; both TikTok feeds connected and remained active until manual stop.
- No TikTok RTMP send errors were recorded in that final session.

This is short-session runtime evidence for Multistream 1.0.10 + Vertical Canvas 1.6.7. It is **not** yet runtime evidence for the exact 1.6.8 + 1.0.10 pair, a long-duration stream or all destinations/methods.

## Required paired test plan

Use a clean OBS 33.0.3 portable profile first. Record the exact OBS build, Windows build, GPU driver, plugin commits, artifact hashes and redacted log.

1. Confirm one copy of each module loads from the OBS 33 ProgramData/portable plugin directory. No duplicate legacy copies.
2. Verify Main Canvas and Vertical Canvas scenes, switching, transforms and preview.
3. Start Twitch EBC. Confirm the Main Canvas and portrait tracks are present.
4. Start YouTube Vertical. Confirm its actual encoder object is the same negotiated 1080×1920 EBC video encoder.
5. Start YouTube Horizontal/Main Canvas.
6. Start Instagram Vertical.
7. Start TikTok Dual LIVE; confirm Portrait and Landscape, with Main Canvas already active.
8. Remove or withhold the exact 1080×1920 Twitch EBC portrait track. Confirm the EBC-selected destination refuses to start: no 360×640 substitution and no independent NVENC fallback.
9. Repeat through Start All. Confirm only the EBC-dependent destination is skipped and all unrelated enabled destinations still start. Confirm a missing YouTube/Main Canvas blocks only TikTok Dual LIVE.
10. Test the explicit manual advanced encoder/layout override separately; it remains available only when deliberately selected and is never entered automatically as a fallback.
11. Test Custom RTMP, LIVE Studio Desktop, LIVE Studio Mobile (Camera LIVE and screen-capture restriction) and Streamlabs.
12. Inject one failure/rejection at a time (TikTok Portrait, TikTok Landscape, Twitch EBC, YouTube Horizontal, Instagram). Confirm OBS remains open and every unrelated output remains active; confirm a Landscape-only failure does not force-stop Portrait.
13. Measure NVENC/3D engine use and actual encoder counts; compare with the pre-update baseline.
14. Test profile save/reload, OBS restart, profile switch and at least ten start/stop cycles; run a long soak test.
15. Test DirectShow 4K MJPEG video-only and video+audio, MOV integrity, timing, source hide/show/deactivation/reactivation and long-duration recording.
16. Close OBS with outputs active, connecting, reconnecting and externally stopped. Repeat close/reopen cycles. Verify asynchronous outputs and encoders are inactive before references are released; if shutdown cannot prove inactivity, verify references are retained until process exit.

Do not perform first-time failure injection during a critical public stream.

## Release gates

**Current additional candidate code:** strict EBC no-fallback change committed to PR #9 branch at `3dd3d9e1a56631c3563fb9eec57182aab72b00c1`. Windows x64 compile/package and runtime validation for that commit are pending; do not install it as a production DLL yet.


- [x] OBS 33.0.3 Windows x64 build/package: Vertical Canvas 1.6.8.
- [x] OBS 33.0.3 Windows x64 build/package: Multistream 1.0.10.
- [x] OBS 33.0.3 Windows x64 build/package: DirectShow win-dshow.dll patch.
- [x] Short-session runtime evidence: Twitch EBC, Main Canvas and TikTok Dual LIVE working with the previous 1.6.7 pair.
- [x] Main Canvas missing-output warning included in the earlier Vertical Canvas 1.6.8 Windows x64 build. The EBC fallback prompt in that earlier package is superseded by the strict no-fallback source change on PR #9 branch `3dd3d9e1a56631c3563fb9eec57182aab72b00c1`; that new code still needs its own Windows build and runtime test.
- [ ] Runtime check of the exact 1.6.8 Safe Areas build in OBS.
- [ ] Runtime check of YouTube Vertical and Instagram in the same EBC session.
- [ ] Full TikTok methods/Dual LIVE regression on the exact paired commits, including strict 1080×1920 Portrait/no-fallback, YouTube Main Canvas Landscape reuse, per-platform failure isolation and OBS shutdown/reopen.
- [ ] Real-camera DirectShow 4K MJPEG recording and A/V sync.
- [ ] Long-duration soak, ten-cycle restart tests and NVENC baseline comparison.
- [ ] Source-license/provenance blockers independently cleared or remediated.

No stable public WEST Gaming combined binary release is claimed while the licensing blockers remain open.
