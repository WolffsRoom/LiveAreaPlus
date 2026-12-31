# Local source synchronization — 2026-12-31

The source snapshot is based on main fc88de95a87d92fd97a0b6cbe041880f6465a20a. It preserves that branch’s sleep/resume guard and bounded notification-finish recovery, and adds the local integration files previously absent from the repository.

Included: streamed HTTP response bodies and provider normalization; staged data merges and recovery; optional opaque VPK downloads and existing beta transport; native notification metadata revision 4; finalization busy dialog and its PAF dependency subset; File Manager cards/activity publisher; client-side vdb_daemon compatibility guard; documentation and regression fixtures.

The installer and endpoint authentication policies are preserved. No new tai entry, resident auto-installation, browser hook or firmware change is introduced. The USB kernel-path fix belongs to File Manager and is not part of this service update.

Validation of the publication snapshot:

- Clean VitaSDK Release build, LP_ENABLE_RE4_TEST=OFF: resident SUPRX and client static library completed.
- Host suite: contract/loader tests plus sanitizer-backed notification, power lifecycle, response framing, provider parsing, publication, merge, native dialog, cards, VPK delivery and compatibility-guard tests. Beta transfer scope/range tests also run.
- No binary release or tag is created by this source synchronization. Existing running modules are not replaced; compatible applications must bundle the new module, and a previously loaded resident requires a reboot.

Compilation and mocked tests do not establish firmware compatibility or full console stability. Transient notification popup icons can still be generic; broader sleep/coexistence and transfer acceptance remains tracked in the feature documents.
