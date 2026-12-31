# LiveAreaPlus data transport — Store beta 1.3.20

Optional background ZIP data downloads support GitHub redirects, direct HTTPS/R2 URLs and public Google Drive links. In Store remains the default choice. The existing foreground VPK installer and package authentication are unchanged; VPK downloads are not submitted through this new ZIP worker.

The existing R2 endpoint uses its existing Store token, only for the exact configured URL and after TLS verification. Redirects do not receive that token. Public Drive confirmation forms are supported with bounded parsing and matching file IDs; private links, login pages and quota restrictions are not bypassed.

ZIP data is extracted under ux0:data. An explicit catalog data_root selects the game directory; otherwise the archive must contain one unambiguous top-level game directory. Paths are validated and unrelated destinations are rejected. The RE4 R2 entry targets ux0:data/re4gc and keeps its pinned size/hash. It no longer stops at a ZIP in Downloads.

Extraction is staged before publication. Existing files absent from the ZIP, including configurations, are preserved; payload files replace files with the same path. File/directory conflicts stop without replacing the old directory. Publication records support recovery after interruption. Extra free space is required for staging and preserved files.

Progress uses Downloading... / Baixando..., without Data/dados. The service continues after closing Store and reports through LiveArea. Actual system suspension pauses work until resources resume; screen-off/lock alone does not require closing the task.

Install this isolated WFFS90042 beta, then restart the Vita and open Store before another older client loads its resident. A fresh LiveAreaDataTransport1 probe rejects an older already-loaded worker and requests a restart instead of loading a duplicate. No permanent tai entry is added.

Validation: native module build, streaming HTTP/body tests, provider normalization/confirmation tests, real staged-merge filesystem tests, publication recovery tests, optional/default Store eligibility and mode-picker checks. All 49 primary post files were audited (20 GitHub/Drive links including mirrors). Metadata probes found one Drive login redirect (Cave) and one timeout (TWD2); full game archives and on-device end-to-end acceptance remain to be tested. An existing queue-layout snapshot test expects old fixed text positions and fails on the pre-existing icon layout; the mode-picker checks pass.

Transient start/end popup icons remain a separate known native limitation. This transport change does not modify installer or notification implementation.
