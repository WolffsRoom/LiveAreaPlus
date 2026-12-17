# Recovery and system-app conflict diagnostic (local experimental branch)

## Observations on 2026-12-14
The console was running the V1 shared readiness tag. Installed FILEMGR01 resident was 329472 bytes, SHA-256 05baa49e4f38b471cbe2c5faaa50f8c771b84d7b2d2b955c6b777120586a83e6, matching V1. YouTube Full lacked the unified module and Lite was 00.70. The Store app path could not be traversed over FTP; do not infer its installed version from that failure. No new crash dump corresponding to the reported freeze was found. Existing logs confirm the notification owner hook applied. The configured main plugins include the prior audit module, Download Enabler and FM search bridge; none was modified.

Data task 0dda61d5 (RE4 pinned fixture) remained in DOWNLOAD, result 0, no pause/cancel, archive.part 1023016960 bytes / total 2511645092. After waiting the record increased to 1046282240 and then 1066860544 bytes without any queue mutation. Thus recovery resumed. The V1 code rehashes the entire partial before opening the range request and has no rehash progress. Initial status synchronization may also delay this phase. Root cause of the earlier freeze remains unproven.

FM native profile ON: Framework::Mode_Application, native resource budget and SceAppUtilMusicMount/PhotoMount at startup until exit. A prior promotion logged shell-free-main=0x45000, shell-free-phycont=0, evidence of tight budget at that particular promotion, not a measurement at freeze time. User reproduced freeze with native Content Manager and Music while download active, not when download inactive. Hypotheses: resource contention, native profile or media mount interaction, notification or other Shell hook. No plugin was automatically disabled.

## Experimental changes
- Exact separate readiness tag LiveAreaService2.1:install2,data1,media1-http2,pause,diag,r2-test. Queue ABIs unchanged; existing partial compatible.
- Compile LP_ENABLE_NATIVE_ICON_HOOK=OFF in this set. Native notices remain, custom icon attribution temporarily off.
- Log network initialization, partial rehash MiB, connect entry/exit and HTTP response. Rehash yields every MiB, reports every three seconds, retains full SHA-256 check. Active transfer status no longer forces entire-volume sync at each start/retry, durable final and pause transitions unchanged.
- Preserve partial on transient retry exhaustion with acknowledged pause where valid; reject HTTP 200 to a resumed request rather than truncating a known partial. Retain terminal-error partial for investigation; user cancellation still removes owned partial. No automatic retry of terminal errors.
- FM_DIAG_NO_MEDIA_MOUNTS=ON retains FM_NATIVE_PROFILE=ON but skips Music/Photo mounts for diagnostic purposes. Access to mounted native media may be unavailable in this variant. Standard mount flag remains OFF by default.
- Keep all previous V1/V2 artifacts, no production/main publication. User should finish current download before updating. Install matching diagnostic packages before reboot; never mix resident versions. No forced restart or edits to taiHEN.

## Test
1. Finish current download, or use the normal pause button and confirm acknowledged pause before any planned reboot.
2. Install matching diagnostic Store/FM builds; YouTube Full/Lite only if used. Reboot.
3. Store alone: test small diagnostic and resume a known partial. Record rehash progress and range response.
4. Test FM local install and media-free mode; with a separate small data job active, open Content Manager, then Music. Stop if instability returns. Avoid repeating a known hard freeze on a large or important transfer.
5. If freeze persists, compare conventional FM profile or isolate existing Shell plugins with explicit approval. Do not claim mounts or icon hook were the cause solely from this combined diagnostic build.
