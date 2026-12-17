# Standalone V2.2 — isolation and recovery

## Required components

The service is bundled in the producer VPK and loaded into SceShell through taiHEN on demand. It uses the native Vita AppMgr, I/O, SceNet, notification and PromoterUtil interfaces and its own Mbed TLS and ZIP processing. No additional boot plugin is a prerequisite. The initial validation is limited to the existing supported retail SceShell NID (3.65).

| Existing optional plugin | Required by standalone service |
| --- | --- |
| Download Enabler | No |
| fm-livearea search bridge | No |
| LiveAreaPlus audit | No |

Those plugins may have unrelated functionality. Installing the new VPK does not disable their existing configuration. Do not delete their files, disable HENkaku/taiHEN, storage drivers, or unrelated plugins. A legacy *resident* that owns the same queue is still an incompatible service; the startup guard remains in place.

## Implementation

- Only native_queue_standalone.cpp is compiled for local promotion. Native BGDL export/type/toast interception, loopback server, and code injection are excluded from the build.
- No taiHookFunction or taiInject symbols in the standalone resident ELF. The optional icon attribution hook cannot be enabled under the standalone protocol.
- Native progress notifications use the normal firmware APIs, with native icon attribution rather than a custom lookup.
- Readiness: LiveAreaService2.2:install2,data1,media1-http2,pause,standalone (and ,r2-test for the internal paired fixture). V1/V2/V2.1 clients are incompatible.
- ABI 1 data and media queues and ABI 2 local queue remain intact. V2.1 resume diagnostics, rehash progress and partial-file retention remain active. No queue migration or credentials change.
- File Manager's standalone diagnostic profile excludes the packaged search bridge and optional search/update manifests and uses psmobile LiveArea styling instead of content_manager. It retains the native application profile and temporarily skips Music/Photo AppUtil mounts, so native media locations and the external search/update integration may be unavailable in this test build. This is not a replacement for those plugins' independent features.
- The standard public build disables the internal private R2 fixture. Internal Store testing uses matching R2-enabled VPKs.

## Device acceptance

1. Finish the current transfer, or use normal pause and confirm its persisted acknowledgment. Do not erase the partial archive.
2. Install the matching standalone V2.2 builds for all participating applications; reboot once.
3. For a clean isolation test, explicitly back up the active taiHEN configuration and temporarily disable only the three identified optional plugin entries; do not remove plugin files. Confirm the active configuration and preserve storage/boot plugins. This is a proposed separate device step, not an operation performed automatically by the service.
4. Test the Store diagnostic and an authorized media transfer, then an offline local VPK installation. Verify identical resident identity and the standalone-local-no-hooks trace.
5. With a small disposable download active, check whether File Manager, Content Manager and Music can be used sequentially. Stop on renewed instability. Do not use a large important transfer for a freeze test.
6. If the problem persists, isolate the FM native application profile in a subsequent separate test rather than assume the optional plugins caused it. Compare previously observed memory pressure, native UI and mount transitions.
7. Rollback by restoring matching previous client packages and restarting. Restore configuration from the backup if the optional entries were disabled.

## Validation evidence

The standalone resident and host contract suite passed. Compiled symbols contain no native hook/injection or legacy queue-init entry points. Physical behavior without the optional plugins is pending; the earlier freeze is not conclusively explained.

The current RE4 partial was previously confirmed to resume without modifications to the queue. At the start of this revision the FTP connection was refused, so no console configuration or files were changed.

Both public (R2 OFF) and internal R2-enabled resident builds passed compiled symbol checks. Four VPKs passed ZIP, Title ID and identical SUPRX verification. Internal resident: 331878 bytes; SHA-256 08ed1077e02cb336ed418eae4d114a5154e5851f8764740dce058b372ca28ddb. The File Manager package excludes fm-livearea.suprx and both external manifests. YouTube Cobalt and Store external updater remain unchanged.
