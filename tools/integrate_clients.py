"""Opt-in integration for the reviewed Store 1.3.14 and File Manager 1.06 snapshots."""
import argparse, pathlib, shutil
def update(root,rel,fn):
    p=root/rel
    s=p.read_text(encoding="utf-8")
    t=fn(s)
    if t==s:raise RuntimeError("Expected input not found: "+str(p))
    b=p.with_name(p.name+".before-livearea-unified.bak")
    if not b.exists():shutil.copy2(p,b)
    p.write_text(t,encoding="utf-8")
def once(s,a,b):
    if s.count(a)!=1:raise RuntimeError("Unexpected source layout: "+a[:100])
    return s.replace(a,b,1)
CONFIG='''set(LP_SERVICE_SOURCE "" CACHE PATH "LiveAreaPlus shared service source")
set(LP_SERVICE_BINARY "" CACHE FILEPATH "Pinned shared service SUPRX")
set(LP_SERVICE_SHA256 "" CACHE STRING "Expected SHA-256 of the shared SUPRX")
if(LP_SERVICE_BINARY)
  if(NOT EXISTS "@{LP_SERVICE_BINARY}" OR NOT EXISTS "@{LP_SERVICE_SOURCE}/client/service_client.c")
    message(FATAL_ERROR "Missing shared service source or binary")
  endif()
  file(SHA256 "@{LP_SERVICE_BINARY}" LP_ACTUAL_SERVICE_SHA256)
  if(NOT LP_ACTUAL_SERVICE_SHA256 STREQUAL LP_SERVICE_SHA256)
    message(FATAL_ERROR "Shared service SHA-256 mismatch")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "@{LP_SERVICE_BINARY}")
endif()
'''.replace("@{","$\u007b")
def cm(s):return s.replace("@{","$\u007b")
def store(root):
    def cmake(s):
        s=once(s,'option(WS_BACKGROUND_DATA',CONFIG+'\noption(WS_BACKGROUND_DATA')
        a='  set(WS_DISPLAY_NAME "Wolff\'s Store - Beta")\nendif()'
        s=once(s,a,a+'''
if(LP_SERVICE_BINARY)
  if(NOT WS_BETA_TEST)
    message(FATAL_ERROR "Shared service integration is experimental: enable WS_BETA_TEST")
  endif()
  set(WS_SFO_VERSION "01.45")
  set(WS_FILE_VERSION "1.3.15-beta")
  set(WS_VPK_NAME "WolffsStore-v1.3.15-UnifiedBeta.vpk")
endif()
''')
        s=once(s,'  add_subdirectory(resident)\n',cm('''  if(LP_SERVICE_BINARY)
    target_sources(@{PROJECT_NAME} PRIVATE "@{LP_SERVICE_SOURCE}/client/service_client.c")
    target_include_directories(@{PROJECT_NAME} PRIVATE "@{LP_SERVICE_SOURCE}/include")
    target_compile_definitions(@{PROJECT_NAME} PRIVATE WS_UNIFIED_SERVICE=1)
    target_link_libraries(@{PROJECT_NAME} SceRtc_stub)
  else()
    add_subdirectory(resident)
  endif()
'''))
        a=cm('  set(ws_background_files "@{CMAKE_CURRENT_BINARY_DIR}/resident/wolffs-download-service.suprx" module/wolffs-download-service.suprx)')
        s=once(s,a,cm('''  if(LP_SERVICE_BINARY)
    set(ws_background_files "@{LP_SERVICE_BINARY}" module/livearea-service.suprx)
  else()
''')+a+'\n  endif()')
        s=once(s,cm('if(WS_BACKGROUND_DATA)\n  add_dependencies(@{WS_VPK_NAME}-vpk wolffs-download-service.suprx-self)'),cm('if(WS_BACKGROUND_DATA AND NOT LP_SERVICE_BINARY)\n  add_dependencies(@{WS_VPK_NAME}-vpk wolffs-download-service.suprx-self)'))
        return s
    def loader(s):
        s=once(s,'#define WS_HELPER_PATH "ux0:app/" WS_BG_OWNER "/module/wolffs-download-service.suprx"','''#if WS_UNIFIED_SERVICE
#include "liveareaplus/service.h"
#define WS_HELPER_PATH "ux0:app/" WS_BG_OWNER "/" LP_SERVICE_MODULE
#else
#define WS_HELPER_PATH "ux0:app/" WS_BG_OWNER "/module/wolffs-download-service.suprx"
#endif''')
        a=s.index("static int ensure(void){")
        b=s.index("static const char *direct_url",a)
        return s[:a]+'''#if WS_UNIFIED_SERVICE
static int ensure(void){
 unsigned required=LP_CAP_DATA;
#if WS_R2_TEST
 required|=LP_CAP_R2_TEST;
#endif
 ws_log("resident: unified probe start");
 int r=lp_service_ensure(WS_HELPER_PATH,required);
 ws_log("resident: unified ensure %08X",(unsigned)r);
 return r;
}
#else
'''+s[a:b]+'#endif\n\n'+s[b:]
    update(root,"CMakeLists.txt",cmake)
    update(root,"src/background_data.c",loader)
def fm(root):
    def cmake(s):
        s=once(s,'option(FM_SHARED_DATA_SERVICE',CONFIG+'\noption(FM_SHARED_DATA_SERVICE')
        a='add_subdirectory(modules/bginstaller)'
        s=once(s,a,a+cm('''
set(FM_INSTALL_RESIDENT "@{CMAKE_BINARY_DIR}/modules/bginstaller/bginstaller.suprx")
set(FM_INSTALL_RESIDENT_NAME module/bginstaller_v9.suprx)
if(LP_SERVICE_BINARY)
  if(FM_SHARED_DATA_SERVICE)
    message(FATAL_ERROR "Do not build a second shared resident")
  endif()
  set(FM_INSTALL_RESIDENT "@{LP_SERVICE_BINARY}")
  set(FM_INSTALL_RESIDENT_NAME module/livearea-service.suprx)
endif()
'''))
        a='add_dependencies(FileManager fm-livearea.suprx-self kernel.skprx-self user.suprx-self vitashell_user_stubs usbdevice.skprx-self bginstaller.suprx-self)'
        s=once(s,a,cm('''add_dependencies(FileManager fm-livearea.suprx-self kernel.skprx-self user.suprx-self vitashell_user_stubs usbdevice.skprx-self)
if(LP_SERVICE_BINARY)
  target_sources(FileManager PRIVATE "@{LP_SERVICE_SOURCE}/client/service_client.c")
  target_include_directories(FileManager PRIVATE "@{LP_SERVICE_SOURCE}/include")
  target_compile_definitions(FileManager PRIVATE FM_UNIFIED_SERVICE=1)
  target_link_libraries(FileManager SceRtc_stub SceProcessmgr_stub)
else()
  add_dependencies(FileManager bginstaller.suprx-self)
endif()
'''))
        s=once(s,cm('"@{CMAKE_BINARY_DIR}/modules/usbdevice/usbdevice.skprx" "@{CMAKE_BINARY_DIR}/modules/bginstaller/bginstaller.suprx"'),cm('"@{CMAKE_BINARY_DIR}/modules/usbdevice/usbdevice.skprx" "@{FM_INSTALL_RESIDENT}"'))
        s=once(s,cm('@{CMAKE_BINARY_DIR}/modules/bginstaller/bginstaller.suprx module/bginstaller_v9.suprx'),cm('@{FM_INSTALL_RESIDENT} @{FM_INSTALL_RESIDENT_NAME}'))
        return s
    def loader(s):
        a='\tint32_t EnsureBackgroundInstaller()\n\t{'
        s=once(s,a,a+'''
#if FM_UNIFIED_SERVICE
        s_residentSnapshot=false;
        int32_t result=lp_service_ensure("ux0:app/FILEMGR01/" LP_SERVICE_MODULE,LP_CAP_INSTALL);
        BackgroundInstallLog("unified-service-ensure",result);
        if(result==0)s_residentSnapshot=true;
        return result==LP_SERVICE_RESTART||result==LP_SERVICE_BUSY?FM_INSTALL_SERVICE_OLD:result;
#else''')
        a='\t\treturn result;\n\t}\n\n    int BackgroundQueueActive()'
        s=once(s,a,'\t\treturn result;\n#endif\n\t}\n\n    int BackgroundQueueActive()')
        i=s.index('#include')
        s=s[:i]+'''#if FM_UNIFIED_SERVICE
#include "liveareaplus/service.h"
#endif
'''+s[i:]
        return s
    update(root,"CMakeLists.txt",cmake)
    update(root,"src/browser_menu.cpp",loader)
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--store",type=pathlib.Path)
    p.add_argument("--file-manager",type=pathlib.Path)
    a=p.parse_args()
    if a.store:store(a.store)
    if a.file_manager:fm(a.file_manager)
    print("Opt-in client integrations applied. Original source backed up.")
