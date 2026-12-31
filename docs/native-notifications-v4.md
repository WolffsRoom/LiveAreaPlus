# Native notifications — revision 4

This build bundles the same shared service as the companion File Manager. Store download mode, installer and authentication are unchanged. Background downloads remain optional.

The metadata update clears popup sequencing explicitly while preserving unread state and native message/action fields. It accepts only the exact bound row, app title, owner/channel and a previously observed subtitle when live progress and history update at different times. A delayed completion still requires exact correlation before an icon/launch target update. Cancellation acknowledged by our own native callback retires that local progress channel without finishing it again. Unknown terminal IPC failures retain bounded retries and fail-closed behavior.

Host regressions and native builds passed. A physical check of startup popups, completion icon/launch and cancelling followed by a new job remains required. Updating a file cannot replace the resident in memory: install both companion VPKs, then restart once. No tai changes, hooks or private database export are part of this change.
