# Authenticated beta VPK background downloads

Store 1.3.27 uses the existing device-bound beta credential and server ACL. No
backend/authentication rules were changed. Only main/isolated Store owners and
the exact original /v1/download/project/asset HTTPS endpoint receive headers.
Cross-origin or changed-path redirects never receive the credential. Buffers
are cleared after use; credentials stay in their existing app data file, never
in a queue record, icon metadata or log. beta-device stores only the derived
device identifier so Shell can use the existing credential while Store closes.

The ordinary data-job ABI is unchanged. beta-download.ready is a live capability
probe cleared before checking, preventing an old resident from accepting beta
jobs without the required transport. Restart after updating the bundled module.
Transfer accounting is stable across ranges and resumes and completed by the
Store worker on return, outside the UI/startup restoration path.

Project PNGs are copied into the queue before publishing its request. The native
adapter validates PNG dimensions and CRC, uses a bounded cache, and falls back
to the owner icon for malformed or missing imagery. Download completion still
launches Store; VPK installation uses the existing app installer.

Host tests cover original and redirected origins/paths, owner scope, malformed
credentials, ranges, stable transfer tracking, native custom icons and corrupt
image fallback. The beta backend's existing ACL/Range/revoke tests passed.
Physical-console end-to-end testing remains pending.
