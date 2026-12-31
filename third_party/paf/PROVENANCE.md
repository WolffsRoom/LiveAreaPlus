# Native busy dialog declarations

PAF string/mutex dependency headers and NID mappings copied unchanged from File Manager's `paf/` directory (ScePaf-RE project). The CommonGuiDialog declarations in src/install/native_busy_api.h are narrowed from its existing common_gui_dialog.h, with identical signatures and enum values. The original native finalization popup in File Manager/modules/bginstaller/native_ui.cpp is the behavioral reference. No application CRT, PAF initialization or new PAF heap is linked into SceShell. Existing copyright comments are retained.
