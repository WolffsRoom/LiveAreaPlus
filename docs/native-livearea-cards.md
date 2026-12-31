# File Manager native LiveArea cards

Three native a5 frames replace the content_manager layout. The existing gate/background assets remain in use. Continue browsing shows the latest successfully loaded physical directory and its cached item count; returning to a cached page updates the snapshot too. Missing/deleted folders fall back to the current page. Archives, temporary mounts and pseudo paths are not persisted as physical destinations.

Downloads and installations displays the shared resident's latest task name/stage/progress, or its terminal result. It is a snapshot of the last activity, not a promise that an interrupted task is still running after reboot. Quick access rotates every six seconds between Downloads, Favorites (folders only), and Recent files. Recent files honors the existing setting and prompts to enable it when off.

Exact psla launch commands are parsed through AppUtil at startup/resume; targets cannot inject arbitrary paths or commands. Actions defer while a dialog, another page or an operation owns the interface. Continue folder changes coalesce to at most one native frame1 update per second; frame3 activity is updated at most once per ten seconds, with immediate terminal results. No file-tree scan, screenshot, custom overlay, new resident thread, tai entry or direct database modification is added.

Publishing uses SceLiveAreaUpdateFrameSync in the app and the documented FW3.60 ForTitleAsync export from the resident. Only FILEMGR01 is targeted. The resident requires a successful File Manager opt-in marker and the matching installed panel asset. It limits pending native IPC to fifteen seconds and disables this optional publisher after a permanent native error; installation/download and their notifications continue independently.

State lives under ux0:data/FileManager/livearea: last-folder.txt (with recovery backup), activity.bin (with recovery backup), enabled, and bounded frames.log/frames.previous.log. Only a 903-byte PNG8 panel and native text are required for the cards. No fonts or image thumbnails are allocated by the resident publisher. Native busy finalization, package installation and authentication are preserved.

Install the updated File Manager and companion Store beta, restart once, then open File Manager to initialize its frames. A companion Store package bundles the same resident so launch order cannot select the older worker. LiveArea layout/cache behavior, cold-start and resume taps, and progress while File Manager is closed still require hardware acceptance.

Reference APIs and NIDs: https://docs.vitasdk.org/group__SceLiveAreaUtilUser.html and https://github.com/vitasdk/vita-headers/blob/master/db/360/SceLiveAreaUtil.yml . Geometry: File Manager src/core/livearea_slots.h (ScePaf-RE/LiveAreaDesigner native frame slots).
