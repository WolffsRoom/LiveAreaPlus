# Service protocol 2

The current shared revision uses LiveAreaService2:install2,data1,media1-http2,pause,icon, or the same tag with ,r2-test when internal test mode is compiled. The client accepts an exact known tag and required capability mask. It clears readiness markers and waits for a fresh reply before requesting one load. Atomic boot-scoped claim directories use Shell PID and approximate RTC-minus-uptime boot time with neighboring-second checks. The module manager guard is the final duplicate/legacy protection. RTC adjustments, cross-process races and kernel loader failures still require console testing. A failed or incompatible attempt is not retried by hot-loading a second resident.

The firmware gate is retained from FM 1.06. The service does not unload notification callbacks. Both clients must use the same pinned bytes. Do not mix with a legacy loaded resident or separately activate the experimental LiveAreaPlus search/update/browser plugin.

## Data queue ABI 1

Header: include/liveareaplus/data_job.h. Magic 0x3144504c; 2616-byte record. Token is unique in the data queue. Request/status use temporary file, backup and rename. Durable changes synchronize storage. States: QUEUED, DOWNLOAD, VERIFY, EXTRACT, WAIT, COMMIT, DONE, ERROR, CANCELLED. reserved2=1 is confirmed pause, valid during download with known total and SHA. Sidecar pause requests pause; delete it after acknowledgment to resume. cancel requests cancellation. Optional notification.titleid contains exactly nine uppercase letters/digits and is not a system Title ID. It does not alter the owner.

The generic SDK restricts new requests to verified HTTPS ZIP data, explicit fresh root, total and SHA-256. It cannot replace existing data directories. Legacy Store data requests retain their prior contract. The synthetic diagnostic is the only pinned replacement exception. Private RE4 test is disabled in ordinary builds. Its local credential mechanism is test-only.

## Local install ABI 2

Header: src/core/install_queue.h. Magic 0x34494d46, 1200-byte record. File Manager prepares metadata and source proof, writes PREPARING, then publishes QUEUED. Task IDs -2 and -3 identify private source or source capture. Resident captures and CRC-extracts payload, publishes READY, waits for FILEMGR01 exit for self-update and promotes. Never replay PROMOTING blindly after interruption. Persist terminal result before cleanup. Other producers must implement the same preparation policy; a generic local install submission API is not claimed.

## Media queue ABI 1

See [Media integration](media-integration.md). The ABI is unchanged from the independent HTTP2 hotfix. MEDIA capability 0x08 is required. Legacy media-only and V1 readiness tags are incompatible with the V2 shared loader.

## Scheduling and notifications

One worker processes command, local queue, data queue and media queue serially. No second TLS/extraction worker or independent notification callback owner is launched. The data worker may continue without a native notice when the channel is idle. A task awaiting application exit can delay subsequent tasks. The notification hook is restricted to the service's synchronous notification lookup and actual Shell process with installed target icon and producer fallback. No app assets or taiHEN configuration are modified.

## Migration

Install all matching V2 packages, reboot once, use either client first, verify reuse. Legacy directories remain intact. Do not erase queues or reinterpret records. For rollback restore both previous VPKs and restart. Preserve user saves and data.
