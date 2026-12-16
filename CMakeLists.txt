cmake_minimum_required(VERSION 3.18)
project(netmeeting_decomp VERSION 4.4.3399 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Portable T.120 / TPKT / X.224 / MCS / GCC / Chat / ILS framing library
add_library(nm_t120 STATIC
    src/t120/t120_proto.cpp
    src/t120/mcs_gcc.cpp
)
target_include_directories(nm_t120 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src/t120
)

if(WIN32)
    # 100% decompiled cb32.exe (Chat launcher)
    add_executable(cb32 WIN32 src/cb32/cb32.cpp src/cb32/cb32.rc)
    target_include_directories(cb32 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(cb32 PRIVATE ole32 uuid)

    # 100% decompiled wb32.exe (Whiteboard launcher)
    add_executable(wb32 WIN32 src/wb32/wb32.cpp src/wb32/wb32.rc)
    target_include_directories(wb32 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/wb32)
    target_link_libraries(wb32 PRIVATE ole32 oleaut32 user32 uuid)

    # Decompiled nmpgmgrp.exe (Program Group shortcut helper)
    add_executable(nmpgmgrp WIN32 src/nmpgmgrp/nmpgmgrp.cpp src/nmpgmgrp/nmpgmgrp.rc)
    target_link_libraries(nmpgmgrp PRIVATE ole32 shell32 uuid)

    # Decompiled mnmsrvc.exe (Remote Desktop Sharing service)
    add_executable(mnmsrvc src/mnmsrvc/mnmsrvc.cpp src/mnmsrvc/mnmsrvc.rc)
    target_link_libraries(mnmsrvc PRIVATE advapi32 user32 kernel32)

    # Decompiled nmasnt.dll (NT Application Sharing hook + WDDM fallback seam, 10/10 export parity)
    add_library(nmasnt SHARED src/nmasnt/nmasnt.cpp src/nmasnt/nmasnt.def src/nmasnt/nmasnt.rc)
    set_target_properties(nmasnt PROPERTIES PREFIX "")
    target_include_directories(nmasnt PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/nmasnt)
    target_link_libraries(nmasnt PRIVATE gdi32 user32 kernel32)

    # Decompiled nmmkcert.dll (X.509 self-signed cert helper, 2/2 export parity)
    add_library(nmmkcert SHARED src/nmmkcert/nmmkcert.cpp src/nmmkcert/nmmkcert.def src/nmmkcert/nmmkcert.rc)
    set_target_properties(nmmkcert PROPERTIES PREFIX "")
    target_include_directories(nmmkcert PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/nmmkcert)
    target_link_libraries(nmmkcert PRIVATE crypt32 advapi32 kernel32)

    # Decompiled msconf.dll (callto: / .cnf handler & COM shell, 9/9 export parity)
    add_library(msconf SHARED src/msconf/msconf.cpp src/msconf/msconf.def src/msconf/msconf.rc)
    set_target_properties(msconf PROPERTIES PREFIX "")
    target_include_directories(msconf PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/msconf)
    target_link_libraries(msconf PRIVATE ole32 oleaut32 user32 advapi32 uuid)

    # Modernized conf.exe LocalServer32 host (CLSID_NmManager / IInternalConfExe)
    add_executable(conf WIN32 src/conf/conf.cpp src/conf/conf.rc)
    target_include_directories(conf PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src/msconf
        ${CMAKE_CURRENT_SOURCE_DIR}/src/t120
    )
    target_link_libraries(conf PRIVATE nm_t120 ole32 oleaut32 ws2_32 comctl32 user32 gdi32 uuid)

    if(MINGW)
        foreach(dll_target nmasnt nmmkcert msconf)
            target_link_options(${dll_target} PRIVATE "-Wl,--enable-stdcall-fixup")
        endforeach()
    endif()
else()
    enable_testing()
    find_package(Threads REQUIRED)
    add_executable(test_netmeeting_core
        tests/test_netmeeting_core.cpp
    )
    target_include_directories(test_netmeeting_core PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src/wb32
        ${CMAKE_CURRENT_SOURCE_DIR}/src/nmmkcert
        ${CMAKE_CURRENT_SOURCE_DIR}/src/msconf
        ${CMAKE_CURRENT_SOURCE_DIR}/src/t120
    )
    target_link_libraries(test_netmeeting_core PRIVATE nm_t120 Threads::Threads)
    add_test(NAME test_netmeeting_core COMMAND test_netmeeting_core)
endif()
