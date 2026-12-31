# Native installation finalization dialog

Restores the native CommonGuiDialog busy popup immediately before the existing promotion call: “Finalizando instalação do <app>. / Aguarde...” (or English equivalent). The existing call site and presentation delay are unchanged. It closes before the existing success/error notice, including on failed installs. Repeated calls reuse the owned dialog; a missing native UI falls back to the existing notification without blocking installation.

The UI uses Shell's indicator_plugin, real PAF UTF-16 strings and the PAF main-thread mutex. Only the required known imports are linked. No new PAF heap, application C++ runtime, overlay thread, global hook or tai configuration entry is introduced. Promotion/queue/authentication implementation is unchanged.

File Manager and Store bundle the same shared module. Restart after updating both VPKs to replace the resident from the previous boot. Native rendering and lock/unlock behavior still require hardware acceptance.
