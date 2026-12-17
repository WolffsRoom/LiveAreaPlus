# Native notification metadata

The installer already completed promotion successfully on the inspected Vita. Its notification was instead stored as the generic Shell utility (`NPXS19999`, native `g00` channel), with no `icon_path` and `exec_title_id=NPXS19999`. This explains the generic icon and the failed launch when pressing the completed item.

## Implementation

`SceNotificationUtilProgressBegin`, `ProgressUpdate` and `ProgressFinish` continue to own the progress bar, cancellation and terminal notification. `src/install/native_notification.cpp` adds only a masked `sceLsdbUpdateNewEvents` call for icon and execution metadata on that same row.

Before a native operation, the adapter records the current channel's row/hash. Afterwards it requires a changed row/hash and exact title/subtitle matching the UTF-16 strings actually sent to NotificationUtil. The initial installation subtitle includes the target Title ID. After the first update, the adapter retains the returned row ID; if the row or expected content changes outside the broker, attribution stops.

It updates the icon path/BLOB selection and launch Title ID/mode. It preserves the native message, action type, popup flags and title/item keys. It does not insert or delete notifications, open/close Shell's shared AppDB, execute SQL, hook system functions, or change another app's identity. A temporary NewEvent wrapper is closed after each operation. Nonempty standalone output strings are freed through the PAF allocator, matching the documented ABI.

Icons are read from the validated prepared package before promotion, or from the installed application's `sce_sys/icon0.png`. The adapter checks PNG signature, 128×128 dimensions, supported 8-bit color layout and chunk CRCs. The per-title cache is limited to 64 images of at most 512 KiB each. When full, it uses the prepared source while it exists, then the installed icon path after promotion. A failure to associate an icon does not cancel installation.

## Compatibility and deployment

- Producer ABI and `LiveAreaService2.2` readiness tag remain unchanged.
- `ux0:data/LiveAreaPlusService/notification.ready` contains `LiveAreaNotice1` when the new resident is running. To distinguish a stale marker, remove only this marker and wait for the heartbeat to recreate it.
- Module imports are the four documented FW3.60/3.65 SceLsdb NIDs in `SceLsdbNotification.yml`. A minimal weak stub is generated for SDK versions that lack their current names.
- The old experimental owner-lookup hook is removed from the notification implementation. Enabling its deprecated CMake flag remains an error.
- The service is boot-scoped. Updating a file on disk does not replace already loaded code. Restart once after installing the paired VPK; do not force hot unload.
- Existing malformed notifications are not migrated. Queue a new installation after restart.
- No new tai configuration entry or third-party plugin is required for this metadata extension.

## Validation

`tests/run_host_tests.sh` includes a correlation policy test and the actual metadata adapter under isolated native API/filesystem mocks. Tests cover first installation, progress update, completion creating a replacement row, icon retention, launch Title ID, native field preservation, unrelated/lost ownership, API failure, PNG CRC and allocation/DB-wrapper cleanup. Native ARM compilation retains size/offset assertions for the 0x100-byte NewEvent ABI.

Hardware checklist on FW3.65:

1. Install the paired VPK, reboot, launch the producer and queue a fresh VPK.
2. Check that `notification.ready` is recreated and `notice-metadata-update` succeeds in the producer's background-install log.
3. Verify the application icon during preparation and after completion; press the notification and confirm that the correct LiveArea opens.
4. Repeat for a first installation, reinstall and File Manager self-update, with Wi-Fi off for a local VPK.
5. Confirm one terminal notice and unchanged notifications from other applications.

Host tests and compilation do not substitute for these physical checks. A failed association may leave the system's generic icon; persistent task state remains authoritative.

## References

- [VitaSDK SceLsdb declarations and ABI](https://docs.vitasdk.org/lsdb_8h_source.html)
- [Public firmware export identifiers](https://github.com/vitasdk/vita-headers/blob/master/db/360/SceLsdb.yml)
- [NotificationUtil lifecycle](https://docs.vitasdk.org/group__SceNotificationUtilUser.html)

The runtime observations came from this project's test console; no private configuration or database dump is included in this repository.

### Delayed native persistence (revision 3)

Native IPC may return before the event is persisted. The worker retries briefly and preserves a pending completion for at most five seconds, without reissuing ProgressFinish or creating another notice. Tests cover both short and delayed completion, including bounded UTF-16 message copies. Each new channel records `notice-extension: 0x00000003` in the background-install log, identifying resident revision 3.
