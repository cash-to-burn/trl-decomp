cmake_minimum_required(VERSION 3.20)
project(trl_hook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

get_filename_component(TRL_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../src" ABSOLUTE)

# Tier 1 pure __cdecl decompiled translation units linked directly from src/
set(TRL_HOOK_TIER1_SRCS
    "${TRL_SRC_DIR}/game/math3d.cpp"
    "${TRL_SRC_DIR}/game/camera/camerasupport.cpp"
    "${TRL_SRC_DIR}/game/physicslegacy.cpp"
    "${TRL_SRC_DIR}/game/g2/quatg2.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideSphere.cpp"
)

# Tier 2 Multibody collision translation units linked directly from src/
set(TRL_HOOK_TIER2_COLLISION_SRCS
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideBoxAndBox.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideBoxAndCapsule.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideCapsule.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideMesh.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollidePlane.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideSegment.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideSweptSphere.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideTriAndBox.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideTriAndCapsule.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideTriAndSphere.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/CollideUtils.cpp"
    "${TRL_SRC_DIR}/game/Multibody/collision/Mesh.cpp"
)

add_library(trl_hook_dll SHARED
    winmm_proxy.cpp
    detour.cpp
    log.cpp
    hooks_tier1.cpp
    hooks_tier2_collision.cpp
    retail_bindings.cpp
    winmm.def
    ${TRL_HOOK_TIER1_SRCS}
    ${TRL_HOOK_TIER2_COLLISION_SRCS}
)

set_target_properties(trl_hook_dll PROPERTIES
    PREFIX ""
    OUTPUT_NAME "winmm"
    SUFFIX ".dll"
)

target_include_directories(trl_hook_dll PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${TRL_SRC_DIR}"
)

target_compile_definitions(trl_hook_dll PRIVATE
    _WIN32
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

target_compile_options(trl_hook_dll PRIVATE
    -Wall
    -Wextra
    -Werror
    -Wno-packed-not-aligned
    -mstackrealign
    -ffunction-sections
    -fdata-sections
)

target_link_options(trl_hook_dll PRIVATE
    -shared
    -Wl,--exclude-all-symbols
    -Wl,--gc-sections
    -Wl,--enable-stdcall-fixup
    -Wl,--defsym,_g_gameTracker=0x010E52B0
    -Wl,--defsym,_MB_CurrentEntity=0x01116144
    -static-libgcc
    -static-libstdc++
)
