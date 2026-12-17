# Media integration — YouTube on Vita

## Scope

The v0.72 independent HTTP2 media worker has been incorporated into LiveAreaPlus service protocol V2. HTTP2 is the historical hotfix label, not the HTTP/2 wire protocol. The existing resolver and source authorization contract are unchanged. Server refusal (401/403) remains terminal; no authorization bypass or signed-URL rewriting is introduced. Only authorized media should be processed.

The worker uses the common network initialization pool, Mbed TLS, native notification broker and serialized resident task loop. It has its own transfer context and never sends a media record to the ZIP extraction path.

| Interface | Contract |
|---|---|
| Shared capability | LP_CAP_MEDIA (0x08) |
| Supported producers | YTVCB0001 (Full), YTVCB0002 (Lite) |
| Wire record | LpMediaJob, magic 0x314d504c, ABI 1, 4448 bytes |
| Queue | ux0:data/LiveAreaPlus/media-queue-v1 |
| Legacy media marker | media-service.ready = LPMediaService1-HTTP2 |
| Shared tag | LiveAreaService2.2:install2,data1,media1-http2,pause,standalone |
| Media limit | 512 MiB per track |
| Transfer | 256 KiB bounded ranges, 64 KiB working buffer |
| Outputs | track1.ready, track2.ready where required |
| Diagnostics | ux0:data/LiveAreaPlus/media-network.log, rotated at approximately 256 KiB |

The source app supplies the resolved URLs and mode. Mode 1 transfers one track for MP3; mode 2 transfers two tracks for 360p, 480p or 720p MP4. The resident computes SHA-256 as it receives bytes. The historical fields sha1/sha2 contain 64-character SHA-256 digests, not SHA-1. The producer rechecks each size and digest before converting or muxing. These are local integrity checks, not independently published content hashes.

## State and ownership

| Value | State | Meaning |
|---:|---|---|
| 0 | QUEUED | Submitted request |
| 1 | TRANSFER | Resident is transferring a track |
| 2 | READY_TO_FINISH | Tracks verified by resident; reopen corresponding YouTube variant |
| 3 | ERROR | Terminal transfer failure |
| 4 | CANCELLED | Terminal cancellation |
| 5 | FINISHED | Application completed finalization |

The old queue layout is retained, including terminal history. An interrupted TRANSFER restarts the track rather than resuming it. ERROR jobs are not automatically retried. The persistent cancel marker and native callback request cancellation. Media pause/resume is not implemented; the separate data protocol's pause handshake is unchanged.

Network logs record response codes, track, ranges, lengths and error stage, without source URLs. Queue records retain resolved URLs; do not publish those records unredacted.

## Producer integration

Bundle the identical verified V2 SUPRX at module/livearea-service.suprx. Compile the shared service_client.c, media_job.c and media_queue_io.c using the producer's toolchain. Call lp_service_ensure with LP_CAP_MEDIA and the installed physical module path. The current media API is limited to the two YouTube Title IDs. The resolver, queue screen, verification, conversion and mux remain application responsibilities.

The opt-in YouTube build flags are:

    YTV_V072_LIVEAREA_MEDIA=ON
    YTV_UNIFIED_SOURCE=<LiveAreaPlus source>
    YTV_MEDIA_HELPER=<V2 binary>
    YTV_UNIFIED_SHA256=<exact lowercase binary digest>

The previous independent helper path remains available when YTV_UNIFIED_SOURCE is unset. The unified build script retains the v0.72 HTTP2 Cobalt and graphics settings and verifies both Full and Lite VPKs.

## Migration and validation

All participating clients must embed the same exact standalone V2.2 module for this diagnostic build. Install the matching V2 packages and reboot once to retire a V1 or independent media resident. A V1 client cannot negotiate the V2 tag. Old media-only readiness is also recognized as a conflict, not permission to load another resident.

The host contract suite checks the media ABI, allowed owners, modes, state validation and synthetic HTTP range responses, including terminal 403, invalid length and oversized responses. The mocked loader tests all six startup orders of Store, File Manager and YouTube, stale/legacy/media-only/future tags and failed-load claims. These are not live CDN or firmware tests.

On hardware, check the correct installed VPK, run an offline File Manager installation and Store diagnostic, test an authorized audio/video transfer, cancel, reopen YouTube to finalize, and repeat with each application first. The previous HTTP 403 remains unresolved until the correct build is tested. Do not infer successful network operation from compilation or the presence of a notification.
