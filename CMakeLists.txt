cmake_minimum_required(VERSION 3.18)
project(netmeeting_decomp VERSION 4.4.3399 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Portable T.120 / TPKT / X.224 framing library (builds on Linux, macOS, and Windows)
add_library(nm_t120 STATIC
    src/t120/t120_proto.cpp
)
target_include_directories(nm_t120 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src/t120
)

if(WIN32)
    # 100% decompiled cb32.exe (Chat launcher)
    add_executable(cb32 WIN32
        src/cb32/cb32.cpp
        src/cb32/cb32.rc
    )
    target_include_directories(cb32 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(cb32 PRIVATE ole32 uuid)

    # 100% decompiled wb32.exe (Whiteboard launcher)
    add_executable(wb32 WIN32
        src/wb32/wb32.cpp
        src/wb32/wb32.rc
    )
    target_include_directories(wb32 PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src/wb32
    )
    target_link_libraries(wb32 PRIVATE ole32 oleaut32 user32 uuid)

    # Decompiled nmasnt.dll (NT Application Sharing hook & OSI escape bridge)
    add_library(nmasnt SHARED
        src/nmasnt/nmasnt.cpp
        src/nmasnt/nmasnt.def
        src/nmasnt/nmasnt.rc
    )
    set_target_properties(nmasnt PROPERTIES PREFIX "")
    target_include_directories(nmasnt PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(nmasnt PRIVATE gdi32 user32 kernel32)
    if(MINGW)
        target_link_options(nmasnt PRIVATE "-Wl,--enable-stdcall-fixup")
    endif()
else()
    enable_testing()
    add_executable(test_netmeeting_core
        tests/test_netmeeting_core.cpp
    )
    target_include_directories(test_netmeeting_core PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src/wb32
        ${CMAKE_CURRENT_SOURCE_DIR}/src/t120
    )
    target_link_libraries(test_netmeeting_core PRIVATE nm_t120)
    add_test(NAME test_netmeeting_core COMMAND test_netmeeting_core)
endif()
