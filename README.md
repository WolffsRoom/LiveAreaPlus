<h1 align="center">LiveAreaPlus</h1>

<p align="center">
  <strong>Shared Background Installation, Data Downloads and Native LiveArea Notifications</strong><br>
  Designed exclusively for PlayStation Vita.
</p>

<div align="center">
  <img src="https://img.shields.io/badge/STATUS-EXPERIMENTAL-4c9aff?style=for-the-badge" alt="Experimental development">
  <img src="https://img.shields.io/badge/PROTOCOL-v2.2-8a63d2?style=for-the-badge" alt="Protocol version 2.2">
  <img src="https://img.shields.io/badge/PLATFORM-PS%20VITA-6f42c1?style=for-the-badge" alt="PlayStation Vita">
  <img src="https://img.shields.io/badge/RUNTIME-SceShell-555555?style=for-the-badge" alt="SceShell resident">
  <a href="LICENSE"><img src="https://img.shields.io/badge/LICENSE-GPL--3.0-2ea44f?style=for-the-badge" alt="GPL-3.0 license"></a>
</div>

---

<details open>
<summary><b>Overview</b></summary>

- [What This Project Is](#what-this-project-is)
- [Current Source Update](#current-source-update)
- [Supported Operations](#supported-operations)
- [Native LiveArea Integration](#native-livearea-integration)
- [Background Downloads](#background-downloads)
- [Background Media Transfers](#background-media-transfers)
- [Local VPK Installation](#local-vpk-installation)
- [Using LiveAreaPlus](#using-liveareaplus)

</details>

<details open>
<summary><b>Development</b></summary>

- [Architecture](#architecture)
- [Service Lifecycle and Compatibility](#service-lifecycle-and-compatibility)
- [Developer SDK](#developer-sdk)
- [Building](#building)
- [Integrating Existing Applications](#integrating-existing-applications)
- [Data and Persistence](#data-and-persistence)
- [Validation and Troubleshooting](#validation-and-troubleshooting)
- [Current Status and Limitations](#current-status-and-limitations)
- [Credits](#credits)

</details>

---

## What This Project Is

**LiveAreaPlus** is an open-source background processing service for PlayStation Vita, developed by [Wolff's Room](https://github.com/WolffsRoom).

It combines the local VPK installation infrastructure developed for [File Manager](https://github.com/WolffsRoom/FileManager) with the background HTTPS download and data extraction infrastructure developed for [Wolff's Store](https://wolffsroom.store/).

The objective is to establish a reusable implementation of system-level installation and download workflows for homebrew developers. Instead of each application loading its own resident module into SceShell and competing for native notifications, applications can communicate with the same boot-scoped service.

A producer submits a task and can then leave the foreground. The resident owns the subsequent operation, while the application retains a token to retrieve progress and results. The two existing queue formats are preserved so their respective clients do not have to discard their established task history.

LiveAreaPlus is **a service and a developer SDK, not a separate graphical application**. It is bundled by compatible homebrew and started on demand. Neither File Manager nor Wolff's Store needs to be installed as a dependency of the other.

> [!IMPORTANT]
> The current source is an experimental unified development baseline. Native compilation, package verification and host-side tests have passed. Retail validation of the combined resident remains pending. This is not a public stable binary release or a replacement for every native LiveArea operation.

## Current Source Update

[Publication scope and validation](docs/source-sync-20261231.md)

This snapshot synchronizes the repository with the local File Manager and Wolff’s Store integration work:

- **Power lifecycle:** background work continues with the screen locked; actual suspension gates service work, followed by a resume settling interval. Native finish retries are bounded.
- **Native notifications:** updates retain the correlated progress row, target icon and launch ID, without creating a second completion notice. Transient popups can still show a generic icon.
- **Downloads:** GitHub redirects, direct HTTPS/R2 and public Google Drive confirmation flows, streamed response framing and recoverable ZIP publication. Existing authentication rules are preserved.
- **Optional background VPK delivery:** downloads the package to Downloads, then uses the Store’s existing installer on return. Download completion is separate from installation completion.
- **Native integration:** finalization busy dialog, opt-in File Manager activity cards, local ZIP extraction and client-side `vdb_daemon` compatibility checks.

The base protocol remains **2.2**. New task types also require their fresh capability markers. Bundle the same resident in participating apps and restart once when replacing an already loaded module. Updating source does not replace the module currently running on a Vita.

Implementation notes: [data transfers](docs/data-transfers-20261219.md), [VPK delivery](docs/background-vpk-downloads.md), [beta transfers](docs/beta-vpk-downloads.md), [notifications](docs/native-notifications-v4.md), [finalization dialog](docs/native-busy-dialog.md), [sleep/resume](docs/sleep-resume-guard.md), [File Manager cards](docs/filemanager-dashboard-v3.md), [ZIP extraction](docs/local-zip-extraction.md) and [plugin compatibility](docs/vdb-compatibility.md).

## Supported Operations

| Feature | Current implementation |
|---|---|
| Background processing | One resident inside SceShell, independent of the submitting application's lifetime |
| Local VPK installation | Prepared package metadata, source verification, ZIP extraction and PromoterUtil handoff |
| Data downloads | HTTPS ZIP transfers with validated response lengths and integrity checks |
| Media transfer | Separate media ABI 1, HTTP2 transport and staged tracks for client-side finalization |
| Resume | HTTP Range requests, with previously downloaded bytes rehashed before continuing |
| Pause and cancellation | Persistent request markers, acknowledged pause state and terminal cancellation result |
| Extraction | Streaming miniz extraction, CRC verification and destination path validation |
| Native notifications | Shared SceNotificationUtil progress channel, title, processing status and standard native notification attribution |
| Data integrity | SHA-256 for network archives, SHA-1 source proof for the local installer and ZIP CRC checks |
| Persistence | Versioned on-disk queues, recoverable status writes and staged data publication |
| Developer SDK | C-compatible service discovery, data submission, status, pause and cancel functions |
| Private download research | Optional, narrowly scoped R2 test fixture, disabled by default |

### Application Integration

| Application | Development build | Use of LiveAreaPlus |
|---|---|---|
| Wolff's Store | Main and isolated development clients | Optional background ZIP/VPK downloads, extraction, diagnostics and download controls |
| File Manager | v1.06 Standalone, **FILEMGR01** | Offline local VPK installation and native installation progress |
| YouTube on Vita | v0.72 Standalone Full / Lite, **YTVCB0001 / YTVCB0002** | Background track transfers and application-side finalization |
| Other homebrew | SDK integration | Verified HTTPS ZIP data delivery using the public data API |

The paired development VPKs were compiled with exactly the same SUPRX. Their integration is currently experimental. The standard public source also compiles without the optional private R2 fixture.

## Native LiveArea Integration

LiveAreaPlus uses the system's **SceNotificationUtil** interface rather than rendering a custom notification overlay inside a game. The installer, data worker and media worker use the same native progress implementation.

| Notification component | Purpose |
|---|---|
| Title | Application, game or asset name supplied by the producer |
| Subtitle | Current processing phase, byte progress or a terminal message |
| Progress indicator | Overall completion of the active operation |
| Icon | Installed target application's icon, if attribution succeeds, otherwise the producer's installed icon |
| Cancellation | Native cancellation callback, supplemented by persisted client requests |
| Completion | Native finish call after the operation reaches a result |

### Progress Reporting

For a standard ZIP data task, the progress bar represents the entire pipeline, not only the network transfer.

| Phase | Approximate overall progress |
|---|---:|
| Download | 0–80% |
| Verification | 81% |
| Extraction | 82–98% |
| Waiting for the producer to close | 98% |
| Publication complete | 100% |

During transfer, the worker calculates the actual byte percentage separately and attempts to display transferred and total MB, smoothed transfer speed and estimated remaining time. Speed is derived from successive byte counts and monotonic timestamps. The ETA is calculated from the remaining bytes and the smoothed rate. These values are estimates and may be unavailable during initial sampling, a stall or a pause. Native notification text has limited capacity, so some information may be truncated.

Client applications can also read the persistent byte counters to render their own download screens. The persistent status, rather than the notification, is the source of truth for task completion.

### Notification Icon Attribution

The notification metadata extension updates the **same native progress row** with the target application's icon and launch Title ID. It does not insert an additional completion notice, intercept system owner lookups, or write SQL to AppDB.

The adapter matches the Shell progress channel, exact native title/message and row creation evidence, then keeps the returned row ID. If another task replaces that row, metadata updates stop. Icons are validated and cached independently of the temporary package so cleanup does not remove the notification's image. The cache is bounded; an installed application's own icon path is a fallback.

The base producer protocol remains **2.2**, so existing clients keep their disk contracts. A separate `notification.ready` marker (`LiveAreaNotice1`) identifies a resident containing this extension. Install the paired package and reboot once to replace an older boot-scoped module. Old notifications are not retroactively repaired; test with a newly queued installation.

Host tests cover the real adapter with mocked native APIs, including completion-row replacement, wrong owners, unrelated events, missing APIs, icon CRC and allocation cleanup. **Firmware 3.65 hardware acceptance remains pending for this revision.** See [Native notification metadata](docs/native-notifications.md).

<details>
<summary><b>Native implementation details</b></summary>

- SceNotificationUtilProgressBegin, ProgressUpdate and ProgressFinish provide the progress lifecycle.
- The resident defines a 0x570-byte begin packet with compile-time checks for the callback offset (0x4E8) and UTF-16 text layout.
- Bounded UTF-8 to UTF-16 conversion avoids linking a second PAF C++ runtime into Shell.
- Standalone V2.2 rejects builds with the experimental icon hook enabled.
- A failed begin call does not necessarily mean an operation failed. The download worker can proceed without a native notification when the channel is idle.
- A finishing notification may be retried before another operation begins. The module is not hot-unloaded while callbacks may remain referenced by Shell.

See [native_progress.cpp](src/install/native_progress.cpp), [native_notification.cpp](src/install/native_notification.cpp) and [native_ui.cpp](src/install/native_ui.cpp).

</details>

## Background Downloads

The data worker supports ZIP packages intended for a new directory under **ux0:data/**. The producer supplies the download URL, expected byte size, SHA-256 and destination root.

```mermaid
flowchart TD
    A[Submit data job] --> B[Validate request and destination]
    B --> C[HTTPS transfer to archive.part]
    C --> D{Pause requested?}
    D -- Yes --> E[Persist paused state and keep partial archive]
    E --> F[Resume after acknowledgment]
    F --> C
    D -- No --> G[Check size and SHA-256]
    G --> H[Validate and extract ZIP into private stage]
    H --> I[Wait for producer to exit]
    I --> J[Write installation receipt and commit]
    J --> K[Persist terminal result]
```

### HTTPS Transport

| Component | Implementation |
|---|---|
| TLS | Mbed TLS 3.6.8, pinned source archive and embedded Mozilla CA bundle |
| HTTP | Bounded response headers, HTTPS redirects and Content-Length validation |
| Transfer | 64 KiB working buffer and incremental SHA-256 |
| Range handling | Validate response start, end, total size and remaining length |
| Retry | Up to 12 transfer attempts for retryable transport failures and selected HTTP errors |
| Redirect limit | Up to eight HTTPS redirect hops for ordinary data jobs |
| Archive bounds | 16 GiB maximum compressed and expanded data declared by the queue contract |

The current transport requires HTTPS on port 443. The response-body reader supports validated Content-Length, chunked framing and bounded EOF delivery; individual job types still impose size and integrity requirements. A resumed request expects HTTP 206 with a matching Content-Range. If a server returns a full HTTP 200 response instead, the partial transfer is restarted from zero. A resumed file is hashed again from its beginning before new data is appended.

Retryable network failures use a bounded backoff. Certificate verification and the expected SHA-256 are separate integrity checks. A server returning a successful HTTP response is not sufficient evidence that the requested data is correct.

Use an immutable, directly downloadable ZIP URL with a trustworthy expected hash. Generic public jobs do not accept an arbitrary Authorization header. Expiring URLs may become invalid during a long transfer or resumption.

### Pause and Resume

A task can be paused only while it is queued or downloading and has both a known total size and an expected SHA-256.

| Action | Resident behavior |
|---|---|
| Request pause | Client writes a pause marker for its task |
| Acknowledge | Resident stops the transfer, closes resources and persists the paused state |
| Resume | Client removes the marker after the paused state is confirmed |
| Continue | Resident checks the partial file, rehashes it and attempts a Range transfer |
| Cancel | Client writes a cancellation marker, requesting a terminal cancellation rather than a resumable pause |

A successful pause request means the marker was accepted, not that the resident has already stopped. The interface should show a pending state until LP_DATA_PAUSED is observed in the persisted record. Resume is rejected before acknowledgment. Pause is unavailable during verification, extraction, waiting or publication.

This is a client SDK feature, not a claim that the Vita's native notification has a dedicated pause button. Cancellation is cooperative and cannot guarantee interruption during every blocking system operation.

### ZIP Extraction and Publication

The ZIP should contain files within one declared data root. For example:

```text
ExampleGame/
    data.bin
    textures/
        texture01.bin
```

The same root may be wrapped in data/ or ux0/data/. The extracted result is published as ux0:data/ExampleGame/.

Archive entries are checked for unsafe path components, traversal, inconsistent roots and invalid destination names. Extraction uses an owned staging directory, checks CRCs and accounts for extracted bytes. The current data pipeline supports staged merges into the declared game root: payload files replace matching files, while existing files absent from the archive are preserved. File/directory conflicts stop publication.

The worker waits until the producer is no longer present before publishing extracted data. It writes a matching .liveareaplus-install receipt into the stage, synchronizes storage and persists COMMIT before the final rename. A matching receipt helps identify an already completed publication after interruption. This is a recovery mechanism, not a guarantee against all storage failures.

Publication records support recovery of interrupted swaps. Staging and preserving existing files require additional free space. See [data transfer and merge rules](docs/data-transfers-20261219.md).

### Optional R2 Test

LP_ENABLE_RE4_TEST enables the internal Resident Evil 4 file-only test used during development of Wolff's Store. It is restricted to a pinned URL, byte size, hash and test owner. It verifies the TLS connection before sending the separately provisioned local test authorization, rejects redirects and saves the verified archive in Downloads instead of extracting it.

This option is **OFF** in ordinary builds. It is not a generic private-bucket SDK, a beta authorization system or a mechanism for distributing shared access credentials.

## Background Media Transfers

YouTube on Vita Full and Lite use the same shared resident as the Store and File Manager. The existing HTTP2 hotfix (HTTP/1.1 over verified TLS, not HTTP/2 protocol support) is retained.

| Mode | Resident responsibility | YouTube responsibility |
|---|---|---|
| MP3 | Transfer audio track to track1.ready | Verify and convert audio |
| MP4 (360p / 480p / 720p) | Transfer two tracks to track1.ready and track2.ready | Verify and mux to MP4 |

Media requests use their own ABI 1 record (4448 bytes), queue and status, while sharing networking, scheduling and notifications with the other workers. The source application provides authorized URLs. The service validates ranges and lengths, computes local SHA-256 digests, caps each track at 512 MiB and stops on HTTP 401/403. No new resolver or authorization mechanism is added.

Interrupted media transfers restart a track; terminal errors are not retried automatically. Media pause/resume is not implemented. Close and reopen the corresponding YouTube variant after READY_TO_FINISH to complete the application-side work.

The media-network.log records numerical response details without printing source URLs. Queue records contain URLs and must be redacted before sharing.

[Media integration and testing](docs/media-integration.md)

## Local VPK Installation

The local installer preserves the File Manager producer contract. The producer prepares and validates package metadata, captures source proof and publishes a local installation job. The resident carries out the subsequent work through the same serialized worker used by the data service.

```mermaid
flowchart TD
    A[File Manager prepares local VPK] --> B[Validate package metadata and source proof]
    B --> C[Publish QUEUED]
    C --> D[Capture source and extract payload]
    D --> E[READY]
    E --> F{Updating File Manager itself?}
    F -- Yes --> G[Wait for File Manager to exit]
    G --> H[PromoterUtil handoff]
    F -- No --> H
    H --> I[Persist DONE or ERROR]
    I --> J[Clean up owned staging files]
```

### Installation Pipeline

| Step | Implementation |
|---|---|
| Preparation | Client validates metadata and prepares the installation job |
| Source proof | Size and SHA-1 verification of the local source before processing |
| Payload extraction | CRC-checked ZIP streaming with protected prepared metadata |
| Ready state | Persist a recoverable prepared package before promotion |
| Self-update | Wait for FILEMGR01 to exit when replacing the File Manager executable |
| Promotion | Hand off a prepared package at the canonical ux0:data/pkg path through PromoterUtil |
| Completion | Persist result and clean up only the owned installation stage |

The existing promoter workflow checks the canonical staging path before taking ownership. It does not remove a pre-existing package owned by another installer. Once promotion starts, the resident polls PromoterUtil for the final result instead of assuming that the start call completed installation.

Local VPK installation does not require an internet connection. The legacy native BGDL export interception and loopback server source is excluded from the standalone implementation. There is no dependency on Download Enabler, FMLiveArea, a LiveAreaPlus audit plugin, or native browser/download interception. The resident performs its own HTTPS transfer and local promotion.

An interrupted INSTALLING or PROMOTING record without completion evidence is marked as an error rather than blindly replaying promotion. Local installation uses its own versioned record and prepared source contract. Store VPK download jobs use a separate file-delivery contract and do not automatically invoke promotion. Installation remains an explicit action through the existing app installer; see [VPK delivery](docs/background-vpk-downloads.md).

## Using LiveAreaPlus

### For Users

LiveAreaPlus does not have a standalone bubble. It is distributed inside a compatible producer VPK.

For the paired development builds:

1. Obtain the compatible VPKs from the developer. The current repository publishes source, not a stable end-user VPK.
2. Install matching Store, File Manager and YouTube builds as applicable. Preserve existing saves and application data.
3. Restart the Vita once to retire any independent resident still loaded from an earlier build.
4. In File Manager, submit a supported local VPK through its background installation workflow.
5. In Wolff's Store, submit a compatible data download or the diagnostic ZIP. Close the Store when the task indicates that publication is waiting for it.
6. In YouTube on Vita, submit a supported media task and reopen YouTube once the tracks are ready.
7. Open another compatible application without restarting. It should reuse the shared resident.

Reversing the order should work in the same way. Do not mix legacy independent helpers with the paired experimental builds.

If a client reports that another or incompatible LiveArea service is active, close active work, ensure the compatible packages are installed and restart. Do not repeatedly inject modules or manually unload a resident from SceShell.

[Physical testing guide](docs/validation.md) | [Service protocol](docs/service-protocol.md) | [Report a bug](https://github.com/WolffsRoom/LiveAreaPlus/issues)

---

## Architecture

```mermaid
flowchart TD
    A[Wolff's Store] --> C[Client SDK]
    B[File Manager] --> C
    Y[YouTube on Vita] --> C
    X[Other homebrew] --> C
    C --> R[Readiness and capability negotiation]
    C --> Q1[Data queue ABI 1]
    B --> Q2[Local install queue ABI 2]
    Y --> Q3[Media queue ABI 1]
    R --> S[One boot-scoped SceShell resident]
    S --> HB[Heartbeat thread]
    S --> W[Serialized task worker]
    Q1 --> W
    Q2 --> W
    Q3 --> W
    W --> M[Media transfer]
    W --> H[HTTPS and archive verification]
    W --> P[Local extraction and promotion]
    W --> N[Native notification broker]
    H --> F[Persistent task status]
    P --> F
    F --> C
```

| Component | Responsibility | Source |
|---|---|---|
| Client loader | Validate installed module path, negotiate capabilities and claim a load | [service_client.c](client/service_client.c) |
| Data SDK | Submit and inspect data tasks, pause, resume and cancel | [data_client.c](client/data_client.c) |
| Resident entry point | Start the local runtime, heartbeat and worker | [main.c](src/install/main.c) |
| Serial worker | Process local commands, VPK jobs and data jobs | [local_queue.cpp](src/install/local_queue.cpp) |
| Data worker | Transfer, verify, extract and publish data | [data_worker.cpp](src/download/data_worker.cpp) |
| Media worker | Transfer tracks for application-side finalization | [media_worker.cpp](src/download/media_worker.cpp) |
| Local install policy | Durable installation state transitions | [local_install.c](src/core/local_install.c) |
| Native notifications | Shared progress, callback and icon attribution | [native_progress.cpp](src/install/native_progress.cpp) |
| Queue I/O | Persistent records and task tokens | [data_queue_io.c](src/download/data_queue_io.c), [install_queue.c](src/core/install_queue.c) |

The service uses SceShell's existing runtime and PAF allocation bridge rather than importing an application's heap into Shell. It is built as a freestanding user-mode SUPRX with minimal ScePaf import definitions. The network pool is initialized on demand if required.

The heartbeat has an 8 KiB thread stack and normally checks readiness every 100 ms. The local worker uses a 128 KiB stack and polls the command, local install queue, data queue and media queue in sequence. These values describe allocated thread stacks, not total resident memory or measured free-memory overhead. The network path may allocate a 512 KiB initialization pool, TLS contexts and transfer buffers.

Heavy work is serialized to avoid two extraction or promotion workers competing for Shell memory and notifications. This also means a long transfer, retry or task waiting for the producer to exit can delay another queued operation. Fair scheduling is not yet implemented.

## Service Lifecycle and Compatibility

### Standalone operation

The service requires taiHEN to load its packaged SUPRX in the existing SceShell process, and native Vita firmware services. No taiHEN boot configuration entry or additional homebrew plugin is required by the service. A legacy resident must not be loaded in parallel. This has been verified by source review and compiled symbol inspection, but a clean physical-console test without the three existing optional plugins remains pending.

### Single Resident Loading

The bundled filename is module/livearea-service.suprx. The internal exported name is FMBackgroundInstaller9, major version 11, retained for compatibility with the legacy duplicate-module guard. The shared protocol has its own explicit readiness tag.

The client loader performs the following sequence:

1. Validate a physical ux0:app/<TITLE_ID>/module/livearea-service.suprx path.
2. Clear known readiness markers and wait up to about two seconds for a fresh response.
3. Reuse an existing responder only when its exact protocol tag advertises the required capabilities.
4. Reject a detected legacy or unknown live responder rather than replacing it.
5. If no responder is detected, identify SceShell, create an exclusive boot-scoped load claim and synchronize storage.
6. Request loading through taiHEN and wait up to about five seconds for readiness.

The claim combines the Shell process ID and an estimate of boot time derived from RTC and system uptime. Neighboring seconds are checked to reduce timing-boundary conflicts. A resident-side module check provides an additional guard against incompatible or duplicate helpers.

Claims are intentionally retained for the boot after a failed load. This is intended to prevent repeated injection attempts. RTC changes, simultaneous client startup and other real-kernel races still need physical validation.

### Capability Negotiation

| Capability | Mask | Purpose |
|---|---:|---|
| LP_CAP_INSTALL | 0x01 | Local VPK installation contract |
| LP_CAP_DATA | 0x02 | Background ZIP data contract |
| LP_CAP_R2_TEST | 0x04 | Optional internal private fixture |
| LP_CAP_MEDIA | 0x08 | Media ABI 1 / HTTP2 transfer contract |

The normal responder is LiveAreaService2.2:install2,data1,media1-http2,pause,standalone. An R2-enabled variant appends ,r2-test. The loader checks exact tags and the requested bitmask. Capability negotiation is not a runtime measurement of binary integrity. The developer must still package identical verified SUPRX bytes in all participating clients.

The standard build cannot satisfy a request that requires the R2 test capability. V1, V2, V2.1 and the old independent media-only resident are incompatible live responders. Upgrade all participating clients and restart. Future incompatible protocol revisions must be handled explicitly, not silently accepted.

A resident stays loaded until the console restarts. Module stop rejects hot-unloading because callbacks and Shell-owned networking resources may remain active.

### Screen lock and system sleep

Jobs continue while the display is off or locked and when the producer leaves the foreground. Active work requests only the auto-suspend keep-awake tick, allowing screen-off. During actual system suspension, the resident gates file/notification work and waits two seconds after resume before proceeding. Updating an already resident service still requires a reboot.

The first console regression test after installation and unlock was successful. Broader testing remains ongoing. Native notification finish failures are retried only three times with backoff, then the notification channel is disabled for that boot so a cancelled job cannot leave an endless retry loop or wake request. See [sleep/resume behavior, evidence and limitations](docs/sleep-resume-guard.md).


## Developer SDK

### Public Interface

Include [liveareaplus/client.h](include/liveareaplus/client.h) and link the client library or the corresponding client sources.

| Function | Contract |
|---|---|
| lp_service_ensure(path, capabilities) | Discover or start a compatible resident. Returns 0 on successful readiness |
| lp_client_submit_data(job, icon_titleid) | Validate and persist a data request, assigning a token to the record |
| lp_client_status(owner, token, job) | Read the current validated status, falling back to the request if needed |
| lp_client_pause(owner, token, pause) | Request a pause with 1 or resume after acknowledgment with 0 |
| lp_client_cancel(owner, token) | Request cancellation of a nonterminal task |
| lp_data_can_pause(job) | Check whether the data task phase and metadata permit a pause |
| lp_media_submit(job) | Publish a validated YouTube media request |
| lp_media_read(token, leaf, job) | Read a validated media record |
| lp_media_cancel(token) | Request media cancellation |

All submission and polling calls should be made from an appropriate application worker, not a rendering callback. Keep the task token after submission and revalidate the owner when querying it.

### Example: Submitting a Data Package

This example uses the application's actual Title ID, a new destination root and trusted immutable metadata supplied by its own catalog. The caller must pass a nonzero expected size and a real lowercase SHA-256, not a placeholder digest.

```c
#include <liveareaplus/client.h>
#include <stdio.h>
#include <string.h>

#define APP_TITLE_ID "EXAMP0001"

static int copy_field(char *dst, size_t cap, const char *src)
{
    if (!src || strlen(src) >= cap)
        return -1;
    memcpy(dst, src, strlen(src) + 1);
    return 0;
}

int submit_example_data(const char *url, uint64_t size,
                        const char *sha256, uint32_t *token)
{
    if (!token || !size)
        return -1;

    LpDataJob job = {0};
    if (copy_field(job.url, sizeof(job.url), url) < 0 ||
        copy_field(job.sha256, sizeof(job.sha256), sha256) < 0)
        return -1;

    strcpy(job.owner, APP_TITLE_ID);
    strcpy(job.slug, "example-data");
    strcpy(job.release, "1.0");
    strcpy(job.title, "Example Game Data");
    strcpy(job.root, "ExampleGame");
    strcpy(job.filename, "example-data.zip");
    job.total = size;
    job.download_index = 0;

    int r = lp_service_ensure(
        "ux0:app/" APP_TITLE_ID "/module/livearea-service.suprx",
        LP_CAP_DATA);
    if (r < 0)
        return r;

    /* NULL requests producer-icon fallback. */
    r = lp_client_submit_data(&job, NULL);
    if (r == 0)
        *token = job.token;
    return r;
}
```

Replace EXAMP0001 with the Title ID of the installed producer. The ZIP must contain the matching ExampleGame root, and that destination must not already exist.

### Example: Reading Progress and Requesting Pause

```c
LpDataJob status = {0};
int r = lp_client_status(APP_TITLE_ID, token, &status);

if (r == 0 && status.state < LP_DATA_DONE) {
    double percent = status.total
        ? 100.0 * (double)status.downloaded / status.total
        : 0.0;

    /* Update the application's progress display using percent. */

    /* When the user explicitly requests pause: */
    if (lp_data_can_pause(&status) &&
        status.reserved2 != LP_DATA_PAUSED)
        r = lp_client_pause(APP_TITLE_ID, token, 1);
}

/* On a later poll, resume only after pause acknowledgment
   and an explicit user resume action. */
if (lp_client_status(APP_TITLE_ID, token, &status) == 0 &&
    status.reserved2 == LP_DATA_PAUSED) {
    /* On Resume: lp_client_pause(APP_TITLE_ID, token, 0); */
}
```

The downloaded/total ratio describes network transfer progress, not full installation progress. Always check the terminal state and result before declaring success. The SDK does not expose a universal callback dispatcher or an authenticated IPC service.

<details>
<summary><b>Data record fields and state machine</b></summary>

| Field | Contract |
|---|---|
| owner | Nine-character producer Title ID, excluding NPXS system IDs |
| slug | Nonempty job identifier, up to 47 characters |
| release | Optional release label, up to 23 characters |
| title | Nonempty display name, up to 127 bytes |
| url | HTTPS URL, up to 2047 bytes |
| root | Explicit safe destination directory name, up to 95 bytes |
| sha256 | Expected 64-character lowercase hexadecimal digest |
| filename | Archive label, up to 127 bytes |
| total | Expected compressed byte size |
| download_index | Producer asset index, 0–7 |
| token | Assigned by submission |
| reserved / reserved2 | Mode and acknowledged pause state. Initialize to zero |
| downloaded / unpacked / written | Worker-owned progress counters |

Fixed-size text fields must be NUL-terminated. The SDK initializes the magic, ABI version and initial task state. It validates the complete record before publication.

| State | Value | Meaning |
|---|---:|---|
| LP_DATA_QUEUED | 0 | Published request awaiting processing |
| LP_DATA_DOWNLOAD | 1 | Download or acknowledged pause |
| LP_DATA_VERIFY | 2 | Archive verification phase |
| LP_DATA_EXTRACT | 3 | Extraction into the owned stage |
| LP_DATA_WAIT | 4 | Waiting for producer exit |
| LP_DATA_COMMIT | 5 | Publication or recovery |
| LP_DATA_DONE | 6 | Successful completion |
| LP_DATA_ERROR | 7 | Failed operation |
| LP_DATA_CANCELLED | 8 | Terminal cancellation |

Pause is represented by reserved2 = LP_DATA_PAUSED (1), not an additional terminal state. LP_DATA_PAUSE_PENDING (2) is a client presentation convention and is not a valid persisted pause value.

</details>

<details>
<summary><b>Result codes and client behavior</b></summary>

| Code | Meaning |
|---|---|
| 0 | Requested API operation succeeded |
| LP_SERVICE_RESTART (-10002) | Restart required or incompatible/unconfirmed resident |
| LP_SERVICE_BUSY (-10003) | Client loader busy or readiness not confirmed |
| LP_DATA_PAUSE_STAGE (-10005) | Pause unavailable in the current state |
| LP_DATA_PAUSE_PENDING_ERROR (-10006) | Resume requested before acknowledged pause |
| 0x80010016 | Invalid argument or job contract |
| 0x80010011 | Destination already exists or conflicting owned path |
| 0x8001001C | Insufficient storage |
| 0x8001004A | SHA-256 mismatch |

Native Vita error codes and transport failures can also propagate. LP_DATA_PAUSE_RESULT (-10001) is an internal notification-finish result for pause, not an installation success code.

A zero return from a submission or control call confirms that action, not completion of the entire task. Do not map every negative result to a generic network error.

</details>

## Building

### Requirements

| Component | Requirement |
|---|---|
| Toolchain | Standard hard-float VitaSDK and taiHEN stubs |
| Build system | CMake 3.18 or newer |
| Language | C and C++11 |
| TLS | Vendored Mbed TLS 3.6.8, archive digest checked at configure time |
| ZIP | Vendored miniz |
| Host tests | Linux environment with GCC |

No proprietary Sony SDK, firmware dump, account credentials or separate File Manager checkout is needed to build the resident.

```sh
git clone https://github.com/WolffsRoom/LiveAreaPlus.git
cd LiveAreaPlus
cmake -S . -B build-service -DCMAKE_BUILD_TYPE=Release -DLP_ENABLE_RE4_TEST=OFF
cmake --build build-service -j8
```

Alternatively, from a shell with Docker and the standard VitaSDK image:

```sh
docker run --rm -v "$PWD:/project" -w /project \
  vitasdk/vitasdk:latest sh -c \
  'cmake -S . -B build-service -DCMAKE_BUILD_TYPE=Release -DLP_ENABLE_RE4_TEST=OFF && cmake --build build-service -j8'
```

| Output | Purpose |
|---|---|
| build-service/livearea-service.suprx | Resident bundled in participating applications |
| build-service/liblivearea-client.a | Static application-side client library |
| include/liveareaplus/ | Public SDK headers and queue contracts |

The service is built using the standard hard-float toolchain. The Store application can retain its own compatible application toolchain and compile the client sources separately, as demonstrated by the paired development build. Do not assume an arbitrary precompiled static library matches the consumer's ABI.

### CMake Integration

A project can compile the four client sources directly. The following fragment assumes the standalone service has already been built and its exact binary digest checked.

```cmake
set(LP_SOURCE "/path/to/LiveAreaPlus")
target_sources(MyApp PRIVATE
    "${LP_SOURCE}/client/service_client.c"
    "${LP_SOURCE}/client/data_client.c"
    "${LP_SOURCE}/src/download/data_job.c"
    "${LP_SOURCE}/src/download/data_queue_io.c")
target_include_directories(MyApp PRIVATE "${LP_SOURCE}/include")
target_link_libraries(MyApp
    SceLibKernel_stub SceKernelThreadMgr_stub
    SceIofilemgr_stub SceAppMgr_stub
    SceRtc_stub SceProcessmgr_stub taihen_stub)
```

In the application's existing vita_create_vpk FILE list, map the verified service binary to module/livearea-service.suprx. Preserve all other application files and dependencies. Compile the service once for the entire group of compatible clients rather than maintaining separate resident builds.

### Host Tests

```sh
sh tests/run_host_tests.sh
```

The test runner covers validated data owners and roots, pinned fixtures, pause eligibility, record layouts, protocol capabilities, local installation transitions and the actual loader using mocked Vita I/O. It does not emulate firmware or prove real-console stability.

## Integrating Existing Applications

The [integration adapter](tools/integrate_clients.py) provides an opt-in migration for the reviewed Wolff's Store 1.3.14 and File Manager 1.06 source layouts.

```sh
python tools/integrate_clients.py \
  --store /path/to/store-main \
  --file-manager /path/to/FileManager
```

It modifies the respective CMake files and service loader entry points, keeping backups of the modified files. Review the patch before applying it to a newer source layout. It is not an arbitrary-project installer.

Configure each client build with the same three values:

```sh
-DLP_SERVICE_SOURCE=/path/to/LiveAreaPlus
-DLP_SERVICE_BINARY=/path/to/livearea-service.suprx
-DLP_SERVICE_SHA256=<actual-lowercase-sha256>
```

The adapter checks the SUPRX hash at CMake configure time. It packages the common module at the shared path and switches the client to the common loader.

| Client-specific configuration | Required for the paired test |
|---|---|
| Store | WS_BACKGROUND_DATA=ON, WS_BACKGROUND_TEST=ON, WS_R2_TEST=ON and WS_BETA_TEST=ON |
| File Manager | FM_SHARED_DATA_SERVICE=OFF, FM_LIVEAREAPLUS_BINARY and FM_LIVEAREAPLUS_PROBE_BINARY unset; FM_STANDALONE_LIVEAREA=ON and FM_DIAG_NO_MEDIA_MOUNTS=ON for the diagnostic File Manager |
| Shared module | LP_ENABLE_RE4_TEST=ON for the paired internal Store beta, with separately provisioned test authorization for its private fixture |

The last configuration is specific to the reviewed isolated beta. New ordinary data clients should use the default public service with LP_ENABLE_RE4_TEST=OFF. Unsetting LP_SERVICE_BINARY retains the legacy build path in the adapter. YouTube uses YTV_UNIFIED_SOURCE, YTV_MEDIA_HELPER and YTV_UNIFIED_SHA256 instead. See [Media integration](docs/media-integration.md).

## Data and Persistence

Existing queue directories remain in place to preserve their separate ABIs and compatibility. A token is scoped to its own queue format.

| Path | Purpose |
|---|---|
| ux0:data/LiveAreaPlusService/ready | Shared protocol and capability marker |
| ux0:data/LiveAreaPlusService/claim-* | Boot-scoped loader claim |
| ux0:data/WolffsStoreService/queue-v1/ | Data jobs, ABI 1 (2616-byte record) |
| ux0:data/WolffsStoreService/service.ready | Legacy Store compatibility heartbeat |
| ux0:data/WolffsStoreService/service.log | Download worker diagnostics |
| ux0:data/FileManager/install-queue-v8/ | Local VPK jobs, ABI 2 (1200-byte record) |
| ux0:data/FileManager/bginstall-v9.ready | Legacy File Manager compatibility heartbeat |
| ux0:data/FileManager/bginstall.log | Installer and promotion diagnostics |
| ux0:data/LiveAreaPlus/media-queue-v1/ | Media jobs, ABI 1 (4448 bytes) |
| ux0:data/LiveAreaPlus/media-service.ready | Media HTTP2 compatibility heartbeat |
| ux0:data/LiveAreaPlus/media-network.log | Sanitized response diagnostics |

<details>
<summary><b>Data task directory</b></summary>

```text
ux0:data/WolffsStoreService/queue-v1/<8-digit hex token>/
    request                 Immutable submitted record
    status                  Latest persisted worker state
    archive.part            In-progress compressed payload
    stage/                  Owned extraction directory
    notification.titleid    Optional nine-byte target identifier
    pause                   Pause request, when present
    cancel                  Cancellation request, when present
```

Request and status writes use temporary files, backup and rename. Readers validate record size, magic, version, token and fields. Important transitions synchronize storage. Terminal records are kept for inspection, while the worker removes owned temporary download and extraction files after persisting the result.

A power loss can interrupt any filesystem operation. A valid commit receipt assists recovery of a published data directory. Local installation deliberately does not blindly replay a persisted promotion.

</details>

<details>
<summary><b>Source tree</b></summary>

```text
client/                 Application-side loader and SDK
include/liveareaplus/   Public headers and versioned protocols
src/install/            Resident entry, local queue and notifications
src/download/           HTTPS transport and data worker
src/core/               ZIP extraction, source proof and install policy
legacy/                 Inherited local source-proof SHA-1
tls/                    TLS bridge configuration and embedded trust data
third_party/            Vendored dependencies and licenses
tests/                  Portable contracts and mocked loader tests
tools/                  Opt-in client integration adapter
docs/                   Protocol, migration and validation
```

[Protocol reference](docs/service-protocol.md) | [Third-party provenance](THIRD_PARTY.md)

</details>

## Validation and Troubleshooting

### Development Validation

| Check | Result |
|---|---|
| Standard VitaSDK resident and client library | Passed |
| Default build without private R2 mode | Passed |
| Internal R2-enabled paired module | Compiled |
| Data and local installation record contracts | Passed host tests |
| All six startup orders of Store, File Manager and YouTube | Passed mocked loader tests |
| Media ABI and HTTP response validation | Passed host tests |
| Stale, unknown and legacy readiness responders | Passed mocked loader tests |
| Failed-load claim and subsequent boot | Passed mocked loader tests |
| Paired application compilation and VPK integrity | Passed |
| Same resident bytes in both development VPKs | Verified |
| Retail notifications, pause/resume, promotion and coexistence | Pending physical validation |

The previous V1 paired module was 329,472 bytes, with SHA-256:

```text
05baa49e4f38b471cbe2c5faaa50f8c771b84d7b2d2b955c6b777120586a83e6
```

These are historical artifact measurements, not the digest or memory footprint of this source snapshot. Record the digest of the exact SUPRX bundled in each client. Host tests and a clean native build validate contracts and compilation; console acceptance is recorded separately in the feature documents.

### Common Problems

| Symptom | What to check |
|---|---|
| Another service is active | Install matching clients, let active work finish and restart once |
| LiveArea unavailable / 0x80024302 | Inspect startup logs, firmware compatibility and actual resident load result. Do not force a second load |
| Pause unavailable | Confirm known size and SHA-256, and that the state is QUEUED or DOWNLOAD |
| Ready, but processing has not completed | Close the producer if the data job is waiting for publication |
| Unexpected download restart | Check Range support, content length and whether the URL expired |
| Data publication fails | Check declared root, file/directory conflicts and free space for staging plus preserved files |
| Wrong or missing notification icon | Verify the target Title ID and its installed icon. Native attribution is best effort |
| System software error / C1-3490-6 | Stop testing the affected build, preserve logs and crash dumps, and revert the paired packages if necessary |

These are diagnostic starting points, not confirmed causes for every firmware error. To report a problem, include firmware version, producer version, the order in which clients were opened, task state, result code, steps to reproduce and relevant logs. Remove credentials and private URLs before attaching logs.

See the complete [physical acceptance matrix](docs/validation.md).

## Standalone V2.2 validation

The previous V1 and V2 build evidence is historical. The standalone diagnostic set contains a common V2.2 resident without compiled taiHookFunction/taiInject symbols. It retains direct TLS, ZIP extraction, promotion and native notification APIs, plus V2.1 rehash diagnostics and partial-file retention. File Manager's diagnostic package excludes the search bridge and external update/search configuration, uses a conventional psmobile LiveArea template, and temporarily skips native media mounts while preserving the native application profile.

See [Standalone migration and tests](docs/standalone-v2.2.md). This revision is not a claim that the freeze is fixed or that physical testing without the optional plugins has already passed.

## Current Status and Limitations

- **main** contains the unified experimental service and client source. No stable binary release is claimed.
- The native installer retains a retail SceShell module NID gate of 0x5549BF1F, inherited from the 3.65 development baseline. Other firmware revisions and emulator support are not established.
- Physical stability, real concurrent startup, icon attribution, recovery under storage interruption and memory pressure remain to be validated.
- Progress uses one native channel. A native busy dialog is shown during finalization when Shell UI is available, with a non-blocking fallback. Some inherited text remains Portuguese.
- Media finalization still runs in YouTube. No media pause support or successful live CDN transfer is claimed; the previous 403 remains unresolved until physical testing.
- Data delivery is scoped to the declared game root and staged merge rules, not arbitrary filesystem updates or authenticated endpoints. VPK delivery preserves the existing installer and authentication.
- Local and data jobs execute serially. No guaranteed FIFO order, preemptive scheduling or simultaneous downloads is claimed.
- Owner identifiers route tasks but do not isolate trusted homebrew from arbitrary privileged code on a modified console.
- The optional private R2 test is an internal fixture, not a reusable beta authorization protocol.
- LiveArea search/browser hooks, native update-button interception and unrelated experimental plugins are outside this standalone service.
- Never add a second boot plugin or force a firmware change to make the service load. Rollback requires restoring compatible previous client packages and restarting.

### Development Roadmap

- Complete retail testing in both client startup orders and with offline installation.
- Validate native notification lifecycle, cancellation, icon fallback and Shell memory budget.
- Improve scheduling when a data task is waiting for its producer to exit.
- Extend reusable installation and authenticated download APIs after their contracts are validated.
- Complete localization and publish a versioned SDK and compatible binary once the baseline is stable.

---

## Credits

### Foundations and System Research

- **[TheOfficialFloW](https://github.com/TheOfficialFloW)**: [VitaShell](https://github.com/TheOfficialFloW/VitaShell), file management and package installation foundations.
- **[GrapheneCt](https://github.com/GrapheneCt)**: [ScePaf-RE](https://github.com/GrapheneCt/ScePaf-RE) and native interface research. The finalization dialog uses a small vendored subset of PAF dependency headers and native import declarations; see [provenance](third_party/paf/PROVENANCE.md).
- **[Muhammad Ibrahim / Ibrahim778](https://github.com/Ibrahim778)**: [Better Homebrew Browser](https://github.com/Ibrahim778/BetterHomebrewBrowser) and native installation integration references.
- **[Breezyslasher](https://github.com/Breezyslasher)**: playstation-shell-companion notification ABI research.
- **VitaSDK and taiHEN contributors**: toolchain, documentation and the PS Vita homebrew ecosystem.

### LiveAreaPlus Development

- **[WolffsRoom](https://github.com/WolffsRoom)**: File Manager and Wolff's Store integration, shared service lifecycle, local installation workflow, HTTPS data transport, notification broker, queue contracts and client SDK.

### Third-party Components

Mbed TLS, miniz and Mozilla CA data retain their respective licensing terms. Project code is distributed under GPL-3.0-or-later, with inherited notices preserved. See [LICENSE](LICENSE) and [THIRD_PARTY.md](THIRD_PARTY.md).

---

<p align="center">
  <strong>by <a href="https://github.com/WolffsRoom">Wolff's Room</a></strong><br>
  <a href="https://wolffsroom.store/">wolffsroom.store</a>
</p>
