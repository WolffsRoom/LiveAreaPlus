# Validation — experimental shared service

## Local evidence (2026-12-14)

- Standard hard-float VitaSDK: resident and static client library compiled.
- GCC host tests: data record, validated owners, protected roots, pinned fixtures, pause eligibility, exact capabilities, local install ABI, READY wait and interrupted promotion.
- No live firmware changes or forced restart. No secrets embedded.

## Physical acceptance matrix

| Test | Expected result | Status |
| --- | --- | --- |
| Fresh boot Store first, then File Manager | One shared resident; local install works | Pending |
| Fresh boot File Manager first, then Store | Same resident reused; diagnostic ZIP works | Pending |
| Local VPK offline | Verified install and terminal result | Pending |
| 8 MiB diagnostic, close Store | Staged commit succeeds | Pending |
| Authenticated test fixture | Range, SHA-256 and ZIP save | Pending |
| Pause, resume, cancel | Acknowledgment and integrity | Pending |
| Icons / native callbacks | Correct attribution or fallback; no unrelated notices changed | Pending |
| Concurrent queued jobs | One active heavy operation, no duplicate | Pending |
| Reboot with pending task | Recovery without replaying promotion | Pending |
| Incompatible legacy resident | Controlled restart instruction | Pending |
| Memory pressure | No C1-3490-6 or unexpected Shell crash | Pending |

The source compiles and host checks pass; this is not proof of physical stability. Previous VPKs are retained for rollback. Never install the shared service as an additional taiHEN boot plugin.

## Paired build evidence

Both VitaSDK client builds completed. ZIP integrity, Title IDs WFFS90042 / FILEMGR01 and the identical shared SUPRX were verified. No old independent service is packaged in either pair. The Store external updater executable and assets match 1.3.14 (version SFO changes only). The actual shared loader passed host simulations for Store-first and File Manager-first, stale markers, old and unknown responders, required capabilities, failed-load claim and new boot.

Internal R2-enabled paired module: 329472 bytes, SHA-256 05baa49e4f38b471cbe2c5faaa50f8c771b84d7b2d2b955c6b777120586a83e6. Hardware acceptance remains pending.

The standard build with LP_ENABLE_RE4_TEST=OFF also compiled successfully using the same VitaSDK toolchain. No private fixture authorization was needed for the build.
