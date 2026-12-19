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
    set(NM_WIN32_LINK_FLAGS "")
    if(MINGW)
        # Produce 100% standalone Win32 binaries (zero external libgcc/libstdc++/winpthread DLLs)
        set(NM_WIN32_LINK_FLAGS "-static-libgcc" "-static-libstdc++" "-Wl,-Bstatic" "-lwinpthread" "-Wl,-Bdynamic")
    endif()

    # Executables (5)
    add_executable(cb32 WIN32 src/cb32/cb32.cpp src/cb32/cb32.rc)
    target_include_directories(cb32 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(cb32 PRIVATE ole32 uuid)

    add_executable(wb32 WIN32 src/wb32/wb32.cpp src/wb32/wb32.rc)
    target_include_directories(wb32 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/wb32)
    target_link_libraries(wb32 PRIVATE ole32 oleaut32 user32 uuid)

    add_executable(nmpgmgrp WIN32 src/nmpgmgrp/nmpgmgrp.cpp src/nmpgmgrp/nmpgmgrp.rc)
    target_link_libraries(nmpgmgrp PRIVATE ole32 shell32 uuid)

    add_executable(mnmsrvc src/mnmsrvc/mnmsrvc.cpp src/mnmsrvc/mnmsrvc.rc)
    target_link_libraries(mnmsrvc PRIVATE advapi32 user32 kernel32)

    add_executable(conf WIN32 src/conf/conf.cpp src/conf/directory.cpp src/conf/conf.rc)
    target_include_directories(conf PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src/msconf
        ${CMAKE_CURRENT_SOURCE_DIR}/src/t120
    )
    target_link_libraries(conf PRIVATE nm_t120 ole32 oleaut32 ws2_32 comctl32 user32 gdi32 uuid advapi32 msimg32 comdlg32)

    foreach(exe_target cb32 wb32 nmpgmgrp mnmsrvc conf)
        target_link_options(${exe_target} PRIVATE ${NM_WIN32_LINK_FLAGS})
    endforeach()

    # Test-only binary, deliberately excluded from standalone distributions.
    add_executable(test_netmeeting_gui EXCLUDE_FROM_ALL tests/test_netmeeting_gui.cpp)
    add_dependencies(test_netmeeting_gui conf nmchat nmwb)
    target_link_libraries(test_netmeeting_gui PRIVATE user32 comctl32)
    target_link_options(test_netmeeting_gui PRIVATE ${NM_WIN32_LINK_FLAGS})

    # DLLs (11 — 50/50 verified exact ordinal + name exports!)
    add_library(nmasnt SHARED src/nmasnt/nmasnt.cpp src/nmasnt/nmasnt.def src/nmasnt/nmasnt.rc)
    target_include_directories(nmasnt PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/nmasnt)
    target_link_libraries(nmasnt PRIVATE gdi32 user32 kernel32)

    add_library(nmmkcert SHARED src/nmmkcert/nmmkcert.cpp src/nmmkcert/nmmkcert.def src/nmmkcert/nmmkcert.rc)
    target_include_directories(nmmkcert PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/nmmkcert)
    target_link_libraries(nmmkcert PRIVATE crypt32 advapi32 kernel32)

    add_library(msconf SHARED src/msconf/msconf.cpp src/msconf/msconf.def src/msconf/msconf.rc)
    target_include_directories(msconf PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/msconf)
    target_link_libraries(msconf PRIVATE ole32 oleaut32 user32 advapi32 uuid)

    add_library(nmcom SHARED src/nmcom/nmcom.cpp src/nmcom/nmcom.def)
    target_include_directories(nmcom PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(nmcom PRIVATE ole32 uuid)

    add_library(nmchat SHARED src/nmchat/nmchat.cpp src/nmchat/nmchat.def src/nmchat/nmchat.rc)
    target_include_directories(nmchat PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/t120)
    target_link_libraries(nmchat PRIVATE nm_t120 comctl32 comdlg32 user32 gdi32 advapi32 msimg32)

    add_library(nmwb SHARED src/nmwb/nmwb.cpp src/nmwb/nmwb.def)
    target_include_directories(nmwb PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(nmwb PRIVATE comctl32 comdlg32 user32 gdi32 advapi32 msimg32)

    add_library(nmft SHARED src/nmft/nmft.cpp src/nmft/nmft.def)
    target_link_libraries(nmft PRIVATE kernel32)

    add_library(nmoldwb SHARED src/nmoldwb/nmoldwb.cpp src/nmoldwb/nmoldwb.def)
    target_link_libraries(nmoldwb PRIVATE kernel32)

    add_library(mst120 SHARED src/mst120/mst120.cpp src/mst120/mst120.def)
    target_include_directories(mst120 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/t120)
    target_link_libraries(mst120 PRIVATE nm_t120 ws2_32)

    add_library(mst123 SHARED src/mst123/mst123.cpp src/mst123/mst123.def)
    target_link_libraries(mst123 PRIVATE kernel32)

    add_library(ils SHARED src/ils/ils.cpp src/ils/ils.def)
    target_include_directories(ils PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src/t120)
    target_link_libraries(ils PRIVATE nm_t120 ole32)

    foreach(dll_target nmasnt nmmkcert msconf nmcom nmchat nmwb nmft nmoldwb mst120 mst123 ils)
        set_target_properties(${dll_target} PROPERTIES PREFIX "")
        if(MINGW)
            target_link_options(${dll_target} PRIVATE "-Wl,--enable-stdcall-fixup" ${NM_WIN32_LINK_FLAGS})
        endif()
    endforeach()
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
    add_executable(test_wb_geometry tests/test_wb_geometry.cpp)
    target_include_directories(test_wb_geometry PRIVATE src/nmwb)
    add_test(NAME test_wb_geometry COMMAND test_wb_geometry)
endif()

# Optional interactive regression fixture. No original media required.
if(WIN32)
    add_executable(test_art_setup EXCLUDE_FROM_ALL tests/test_art_setup.cpp)
    target_include_directories(test_art_setup PRIVATE include)
    target_link_libraries(test_art_setup PRIVATE user32 comdlg32 advapi32)
    if(MINGW)
        # This per-user dialog fixture needs no installer privileges.
        target_sources(test_art_setup PRIVATE tests/test_art_setup.rc)
        target_include_directories(test_art_setup PRIVATE tests)
        target_link_options(test_art_setup PRIVATE -static)
    endif()
endif()
