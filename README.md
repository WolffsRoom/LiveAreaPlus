<h1 align="center">LiveAreaPlus</h1>

<p align="center"><strong>A shared background installation and download service for PlayStation Vita.</strong><br>Developed by Wolff's Room</p>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-PS%20Vita-003087" alt="PS Vita">
  <img src="https://img.shields.io/badge/Status-Experimental%20source-orange" alt="Experimental">
  <img src="https://img.shields.io/badge/License-GPL--3.0-blue" alt="GPL-3.0">
</p>

## About

LiveAreaPlus consolidates the resident installer from [File Manager](https://github.com/WolffsRoom/FileManager) and the background data transport from [Wolff's Store](https://wolffsroom.store/) into a common service inside SceShell. It provides a consistent integration point for Vita homebrew without requiring one application to install another or load a second resident.

**Development status:** the shared service and client SDK compile with VitaSDK. Host-side contract tests are included. Real-console validation of the paired applications, native notifications, memory budget and recovery remains required. This is an experimental source release, not a finished replacement for Download Enabler, VitaHomebrewUpdate or the native LiveArea update button.

## Features

| Capability | Implementation |
| --- | --- |
| Shared resident | One module identity, fresh readiness handshake, capability negotiation and boot-scoped loading guard |
| Local VPK installation | Prepared metadata, source proof, CRC-checked ZIP extraction and PromoterUtil |
| Background data | HTTPS, bounded retry, Range resumption, SHA-256, CRC-checked extraction and staged publication |
| Download controls | Persistent cancel and pause requests; resume after resident acknowledgment |
| Notifications | One progress implementation, installed target icon attribution and producer fallback |
| Recovery | Durable queue state, non-replayed interrupted promotion and publication receipts |
| Optional R2 test | Explicit build flag for the pinned private fixture; no credentials embedded |

All heavy tasks run serially through the same worker. Networking is initialized on demand; local VPK installation does not require internet access. Closing a producer does not unload the resident. The service is loaded on demand, not automatically on console boot.

## Architecture

    Wolff's Store     File Manager     Other homebrew
          |                |                |
          +-------- Shared client SDK ------+
                           |
               Fresh readiness / capabilities
                           |
                    Single SceShell PRX
                           |
                  Serialized worker
                  /        |        \
            HTTPS/ZIP   Promoter   Notifications

Each client bundles **the same SHA-256 verified SUPRX** as module/livearea-service.suprx. The exported module name remains FMBackgroundInstaller9 (major version 10) to retain compatibility with the legacy duplicate-module guard. Its shared readiness protocol is independent of that name.

| Interface | Path / version |
| --- | --- |
| Shared service | ux0:data/LiveAreaPlusService/ready |
| Install queue | ux0:data/FileManager/install-queue-v8 (ABI 2, 1200 bytes) |
| Data queue | ux0:data/WolffsStoreService/queue-v1 (ABI 1, 2616 bytes) |
| Install diagnostics | ux0:data/FileManager/bginstall.log |
| Download diagnostics | ux0:data/WolffsStoreService/service.log |

See [Service protocol](docs/service-protocol.md) and [Validation](docs/validation.md).

## Integrating a homebrew application

1. Build the service once and bundle its pinned SUPRX in each client.
2. Link client/service_client.c (and the data client and queue sources if needed), or use the livearea-client static target.
3. Call lp_service_ensure() from a worker thread using the installed physical module path and required capability.
4. Submit a validated request and retain its token. Poll the durable state to determine the actual result.
5. Treat an incompatible service or restart-required result as a controlled failure. Never hot-unload or inject another copy.

Example:

    #include <liveareaplus/client.h>

    int ensure_service(void) {
        return lp_service_ensure(
            "ux0:app/" APP_TITLE_ID "/module/livearea-service.suprx",
            LP_CAP_DATA);
    }

APP_TITLE_ID is the producer's actual nine-character Title ID. For data submission, fill a zero-initialized LpDataJob with owner, slug, title, immutable HTTPS URL, explicit fresh destination root, byte size and lowercase SHA-256. Use lp_client_submit_data, lp_client_status, lp_client_pause and lp_client_cancel. The reusable helper requires a known size and hash.

Local VPK installation retains the File Manager producer contract, including prepared metadata and source proof. It is not yet a general remote-VPK install API.

### Existing client integration

tools/integrate_clients.py applies an opt-in adapter to the reviewed Store 1.3.14 and File Manager 1.06 source layouts and saves backups of modified files. Configure both builds with:

    -DLP_SERVICE_SOURCE=/path/to/LiveAreaPlus
    -DLP_SERVICE_BINARY=/path/to/livearea-service.suprx
    -DLP_SERVICE_SHA256=<exact lowercase SHA-256>

Legacy builds remain available when the service binary option is unset. Store integration is limited to its isolated beta configuration for now. File Manager must not activate its separate experimental LiveAreaPlus plugin or shared-download resident during paired tests. Review adapter changes against newer client revisions.

## Building

Requires standard hard-float VitaSDK, CMake 3.18 or newer and taiHEN stubs. No proprietary Sony SDK, firmware dump, account credential or other application checkout is required.

    cmake -S . -B build-service -DCMAKE_BUILD_TYPE=Release
    cmake --build build-service -j8

Output: build-service/livearea-service.suprx and build-service/liblivearea-client.a. Mbed TLS 3.6.8 is pinned by SHA-256. An internal compatibility build can enable -DLP_ENABLE_RE4_TEST=ON. Leave it OFF for ordinary distribution. Both paired clients must use the same capability variant and hash.

Host tests (Linux / GCC):

    sh tests/run_host_tests.sh

## Compatibility and safety

- Native installer firmware gate: retail SceShell NID 0x5549BF1F (3.65). Other firmware versions are not claimed compatible.
- Install both paired builds and reboot once to remove older residents. Either app should then load the shared service first. Incompatible revisions require a restart.
- Notification progress does not prove a native SceDownload task or successful installation. Consult persisted state.
- Only installed app icons may be attributed. No app artwork is overwritten.
- The shared build replaces File Manager's additional finalizing modal with native progress. Separate search/browser hooks are outside this service.
- Current scheduling is serial. A task waiting for its producer to close or a network retry can delay other queued tasks. Fairness and hardware validation remain pending.
- Owner IDs are routing labels, not a security boundary against arbitrary privileged homebrew. No administrative credentials belong in queue records or logs. The optional R2 fixture is not a general authorization system.
- Preserve existing queues and backups. Never blindly replay interrupted promotion or force a firmware change to install this service.

## Source layout

    client/                 Shared application-side loader and data helpers
    include/liveareaplus/   Protocol, capabilities and SDK headers
    src/install/            Local VPK worker and native notifications
    src/download/           HTTPS, persistent data jobs and TLS bridge
    src/core/               ZIP, local installation, source proof and queues
    tls/                    TLS configuration and trust bundle
    third_party/            Pinned dependencies and licenses
    tests/                  Portable contract tests
    tools/                  Opt-in integration adapter
    docs/                   Protocol, validation and migration

## Credits and licensing

- Wolff's Room: shared service, Vita integration and client SDK.
- [File Manager](https://github.com/WolffsRoom/FileManager), [VitaShell](https://github.com/TheOfficialFloW/VitaShell) and [Better Homebrew Browser](https://github.com/Ibrahim778/BetterHomebrewBrowser): installation and promotion references.
- [GrapheneCt / ScePaf-RE](https://github.com/GrapheneCt/ScePaf-RE): ScePaf research. This build uses minimal import identifiers and does not redistribute the header tree.
- Breezyslasher / playstation-shell-companion: notification ABI research.
- Mbed TLS, miniz and Mozilla CA contributors.

Project code is GPL-3.0-or-later; original notices are retained. Third-party code and data remain under their original terms. See [LICENSE](LICENSE) and [THIRD_PARTY.md](THIRD_PARTY.md).

---

<p align="center"><strong>by Wolff's Room</strong></p>
