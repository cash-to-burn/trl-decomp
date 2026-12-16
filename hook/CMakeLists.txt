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

# Tier 3A Multibody solver & broadphase translation units linked directly from src/
set(TRL_HOOK_TIER3_MULTIBODY_SRCS
    "${TRL_SRC_DIR}/game/Multibody/MultiBodySettings.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/Body.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/Buoyancy.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/CollisionBroker.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/CollisionManager.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/ContactCache.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/ContactJoint.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/Geometry.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/Joint.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/LineProbe.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/MassProperties.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/MultibodySystem.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/SweepAndPrune.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/SweptSphere.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/TimeStep.cpp"
    "${TRL_SRC_DIR}/game/Multibody/src/Tunnel.cpp"
)

# Tier 4 HUD/2D/Font & PlayerLib translation units linked directly from src/
set(TRL_HOOK_TIER4_SDK_SRCS
    "${TRL_SRC_DIR}/game/Draw2D.cpp"
    "${TRL_SRC_DIR}/game/HUDMeter.cpp"
    "${TRL_SRC_DIR}/game/font.cpp"
    "${TRL_SRC_DIR}/game/player/playerlib.cpp"
)

# Tier 5 PC Transform, RenderLayer & Pipe3d translation units linked directly from src/
set(TRL_HOOK_TIER5_RENDER_SRCS
    "${TRL_SRC_DIR}/game/pc/transform.cpp"
    "${TRL_SRC_DIR}/game/pc/RenderLayer.cpp"
    "${TRL_SRC_DIR}/game/Pipe3d.cpp"
)

# Tier 6 Shadow, PC D3D Texture/FX/Shadow & DrawGroupController translation units
set(TRL_HOOK_TIER6_SHADOW_D3D_SRCS
    "${TRL_SRC_DIR}/game/shadow.cpp"
    "${TRL_SRC_DIR}/game/drawgroupcontroller.cpp"
    "${TRL_SRC_DIR}/game/pc/D3D/d3dshadow.cpp"
    "${TRL_SRC_DIR}/game/pc/D3D/d3dtextr.cpp"
    "${TRL_SRC_DIR}/game/pc/D3D/d3dfxdraw.cpp"
    "${TRL_SRC_DIR}/game/pc/D3D/isse.cpp"
)

# Tier 7 PC D3D World & Character Renderer translation units
set(TRL_HOOK_TIER7_D3D_WORLD_SRCS
    "${TRL_SRC_DIR}/game/pc/D3D/d3dinstance.cpp"
    "${TRL_SRC_DIR}/game/pc/D3D/d3dterrain.cpp"
    "${TRL_SRC_DIR}/game/pc/D3D/pcbgobject.cpp"
    "${TRL_SRC_DIR}/game/pc/D3D/RenderRA.cpp"
)

# Tier 8 Terrain, Wet/Dirty FX & PC VRAM Cache translation units
set(TRL_HOOK_TIER8_TERRAIN_FX_VRAM_SRCS
    "${TRL_SRC_DIR}/game/terrain.cpp"
    "${TRL_SRC_DIR}/game/fxWetDirty.cpp"
    "${TRL_SRC_DIR}/game/pc/vram.cpp"
)

# Tier 9 Light3d, Weather, ObjectFX & PC Image translation units
set(TRL_HOOK_TIER9_LIGHT_WEATHER_OBJFX_IMAGE_SRCS
    "${TRL_SRC_DIR}/game/Light3d.cpp"
    "${TRL_SRC_DIR}/game/weather.cpp"
    "${TRL_SRC_DIR}/game/Objects/objectFx.cpp"
    "${TRL_SRC_DIR}/game/pc/image.cpp"
)

# Tier 10 PC D3D Core Renderer translation unit
set(TRL_HOOK_TIER10_RND_D3D_SRCS
    "${TRL_SRC_DIR}/game/pc/D3D/rnd_d3d.cpp"
)

# Tier 11 FXDraw translation unit (RenderLayer.cpp already linked in Tier 5)
set(TRL_HOOK_TIER11_FXDRAW_SRCS
    "${TRL_SRC_DIR}/game/fxdraw.cpp"
)

# Tier 12 EnvironmentalAwareness & Core UI translation units
set(TRL_HOOK_TIER12_ENV_UI_SRCS
    "${TRL_SRC_DIR}/game/EnvironmentalAwareness.cpp"
    "${TRL_SRC_DIR}/game/menu/UIFadeGroup.cpp"
    "${TRL_SRC_DIR}/game/menu/UIAnimation.cpp"
    "${TRL_SRC_DIR}/game/menu/UIScrollbar.cpp"
    "${TRL_SRC_DIR}/game/menu/UIStyle.cpp"
)

# Tier 13 Core UI (Text, ButtonConfig, CommandManager, MemoryManager, Mouse) translation units
set(TRL_HOOK_TIER13_UI_CORE_SRCS
    "${TRL_SRC_DIR}/game/menu/UIText.cpp"
    "${TRL_SRC_DIR}/game/menu/UIButtonConfig.cpp"
    "${TRL_SRC_DIR}/game/menu/UICommandManager.cpp"
    "${TRL_SRC_DIR}/game/menu/UIMemoryManager.cpp"
    "${TRL_SRC_DIR}/game/menu/UIMouse.cpp"
)

# Tier 14 Fullscreen Post-Processing FX (cdcRender/pc/fsfx) translation units
set(TRL_HOOK_TIER14_FSFX_SRCS
    "${TRL_SRC_DIR}/cdc/runtime/cdcRender/pc/shared/PCInternalResource.cpp"
    "${TRL_SRC_DIR}/cdc/runtime/cdcRender/pc/fsfx/PCBloomEffect.cpp"
    "${TRL_SRC_DIR}/cdc/runtime/cdcRender/pc/fsfx/PCColorDOFEffect.cpp"
    "${TRL_SRC_DIR}/cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.cpp"
    "${TRL_SRC_DIR}/cdc/runtime/cdcRender/pc/fsfx/PCFeedbackEffect.cpp"
    "${TRL_SRC_DIR}/cdc/runtime/cdcRender/pc/fsfx/PCFinishEffect.cpp"
    "${TRL_SRC_DIR}/cdc/runtime/cdcRender/pc/fsfx/PCNoiseEffect.cpp"
    "${TRL_SRC_DIR}/cdc/runtime/cdcRender/pc/fsfx/PCWaterEffect.cpp"
)

# Tier 15 Core Gameplay Systems (List, GameValue, Rewards, stats, unlocks, chronicle, TimeTrial)
set(TRL_HOOK_TIER15_GAMEPLAY_SRCS
    "${TRL_SRC_DIR}/game/List.cpp"
    "${TRL_SRC_DIR}/game/GameValue.cpp"
    "${TRL_SRC_DIR}/game/Rewards.cpp"
    "${TRL_SRC_DIR}/game/stats.cpp"
    "${TRL_SRC_DIR}/game/unlocks.cpp"
    "${TRL_SRC_DIR}/game/chronicle.cpp"
    "${TRL_SRC_DIR}/game/TimeTrial.cpp"
)

# Tier 16 Math3D, G2 Pool/Timer/Quat, Splines, Vertex Morph & Player ForceManager
# (game/math3d.cpp and game/g2/quatg2.cpp are already linked in Tier 1)
set(TRL_HOOK_TIER16_MATH_G2_SPLINE_VM_SRCS
    "${TRL_SRC_DIR}/game/g2/poolmmg2.cpp"
    "${TRL_SRC_DIR}/game/g2/timerg2.cpp"
    "${TRL_SRC_DIR}/game/spline.cpp"
    "${TRL_SRC_DIR}/game/vm.cpp"
    "${TRL_SRC_DIR}/game/player/playerforcemanager.cpp"
)

# Tier 17 Player Control, Steering, Legacy Physics & Camera Support
# (game/physicslegacy.cpp and game/camera/camerasupport.cpp are already linked in Tier 1)
set(TRL_HOOK_TIER17_PLAYER_CAMERA_PHYS_SRCS
    "${TRL_SRC_DIR}/game/player/control.cpp"
    "${TRL_SRC_DIR}/game/player/steering.cpp"
)

add_library(trl_hook_dll SHARED
    winmm_proxy.cpp
    detour.cpp
    log.cpp
    hooks_tier1.cpp
    hooks_tier2_collision.cpp
    hooks_tier3_multibody.cpp
    hooks_tier4_sdk.cpp
    hooks_tier5_render_player.cpp
    hooks_tier6_shadow_d3d.cpp
    hooks_tier7_d3d_world.cpp
    hooks_tier8_terrain_fx_vram.cpp
    hooks_tier9_light_weather_objfx_image.cpp
    hooks_tier10_rnd_d3d.cpp
    hooks_tier11_fxdraw_renderlayer.cpp
    hooks_tier12_env_ui.cpp
    hooks_tier13_ui_core.cpp
    hooks_tier14_fsfx.cpp
    hooks_tier15_gameplay.cpp
    hooks_tier16_math_g2_spline_vm.cpp
    hooks_tier17_player_camera_phys.cpp
    retail_bindings.cpp
    winmm.def
    ${TRL_HOOK_TIER1_SRCS}
    ${TRL_HOOK_TIER2_COLLISION_SRCS}
    ${TRL_HOOK_TIER3_MULTIBODY_SRCS}
    ${TRL_HOOK_TIER4_SDK_SRCS}
    ${TRL_HOOK_TIER5_RENDER_SRCS}
    ${TRL_HOOK_TIER6_SHADOW_D3D_SRCS}
    ${TRL_HOOK_TIER7_D3D_WORLD_SRCS}
    ${TRL_HOOK_TIER8_TERRAIN_FX_VRAM_SRCS}
    ${TRL_HOOK_TIER9_LIGHT_WEATHER_OBJFX_IMAGE_SRCS}
    ${TRL_HOOK_TIER10_RND_D3D_SRCS}
    ${TRL_HOOK_TIER11_FXDRAW_SRCS}
    ${TRL_HOOK_TIER12_ENV_UI_SRCS}
    ${TRL_HOOK_TIER13_UI_CORE_SRCS}
    ${TRL_HOOK_TIER14_FSFX_SRCS}
    ${TRL_HOOK_TIER15_GAMEPLAY_SRCS}
    ${TRL_HOOK_TIER16_MATH_G2_SPLINE_VM_SRCS}
    ${TRL_HOOK_TIER17_PLAYER_CAMERA_PHYS_SRCS}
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
    TRL_USE_RETAIL_GLOBALS
)

target_compile_options(trl_hook_dll PRIVATE
    -Wall
    -Wextra
    -Werror
    -Wno-packed-not-aligned
    -msse2
    -mfpmath=sse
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
    -Wl,--defsym,_gameTrackerX=0x010E52B0
    -Wl,--defsym,_theCamera=0x010FC5A0
    -Wl,--defsym,_MB_CurrentEntity=0x01116144
    -Wl,--defsym,_gPlayer=0x0111707C
    -Wl,--defsym,_gPlayerSM=0x01117494
    -Wl,--defsym,_playerData=0x01116F90
    -Wl,--defsym,_s_playerInstance=0x010E52BC
    -Wl,--defsym,_s_timeScale=0x010E53D8
    -Wl,--defsym,_ControlFlag=0x01117078
    -Wl,--defsym,_ExternalForces=0x01118720
    -Wl,--defsym,_adjustmentTable=0x011187D0
    -Wl,--defsym,_adjustmentMaxSpeed=0x011187D4
    -Wl,--defsym,_targetRot=0x011187E0
    -Wl,--defsym,_currentRot=0x011187F0
    -Wl,--defsym,_debugRazielFlags1=0x01075AC8
    -Wl,--defsym,_gPlayerControl_Enabled=0x00F159F4
    -Wl,--defsym,_INPUT_instances=0x011015C0
    -Wl,--defsym,_gRndSeed=0x010E591C
    -Wl,--defsym,_globalInfo=0x010C0998
    -Wl,--defsym,_GlobalSave=0x0113F794
    -Wl,--defsym,_GlobalSaved=0x0113F798
    -Wl,--defsym,__ZN3cdc15PCDeviceManager11s_pInstanceE=0x01392D58
    -Wl,--defsym,__ZN3cdc5Alloc13s_initializedE=0x01159CF4
    -Wl,--defsym,__ZN3cdc5Alloc14s_defAllocatorE=0x01159CFC
    # Route cross-TU Tier 2 collision calls from Tier 3A through Tier 2 differential hooks
    -Wl,--wrap=_Z16CollideBoxAndBoxP6CPointRKN3cdc7Vector3ES4_S4_S4_RKNS1_4QuatES7_
    -Wl,--wrap=_Z20CollideBoxAndCapsuleP6CPointRKN3cdc7Vector3ERKNS1_4QuatES4_S4_S4_f
    -Wl,--wrap=_Z17CollideMeshAndBoxP6CPointiRK4OBoxPK4Meshh
    -Wl,--wrap=_Z21CollideMeshAndCapsuleP6CPointiPK4MeshRKN3cdc7Vector3ES7_fRK4BBoxh
    -Wl,--wrap=_Z23CollideSegmentAndSpherePfPN3cdc7Vector3ERKS1_S4_RK7MSphere
    -Wl,--wrap=_Z20CollideSegmentAndBoxPfPN3cdc7Vector3ERKS1_S4_RK4MBox
    -Wl,--wrap=_Z24CollideSegmentAndCapsulePfPN3cdc7Vector3ERKS1_S4_S4_S4_f
    -Wl,--wrap=_ZN4Mesh14CollideSegmentEPN3cdc7Vector3ES2_RKS1_S4_h
    # Route cross-TU Tier 3A calls through Tier 3A hit-counting hooks
    -Wl,--wrap=_ZN12ContactJoint3SetEP8BodyImplS1_PK7ContactiRKN3cdc7Vector3Ef
    -Wl,--wrap=_ZNK12ContactJoint15ComputeJacobianEP18ContactJacobianRowPfS2_S2_S2_iPK17ContactStepParams
    -Wl,--wrap=_ZNK9JointImpl15ComputeJacobianEP18ContactJacobianRowPfS2_S2_S2_iPK11JointParams
    -Wl,--wrap=_ZN13SweepAndPrune7MoveBoxEP6SAPBoxRKN3cdc7Vector3ES5_
    -Wl,--wrap=_ZN13SweepAndPrune8QueryBoxERKN3cdc7Vector3ES3_PPvi
    -Wl,--wrap=_ZN13SweepAndPrune9LineProbeEPfPN3cdc7Vector3ERKS2_S5_jPFbS0_S3_S5_S5_PvS6_ES6_
    -Wl,--wrap=_ZN15MultibodySystem19LineProbeGeometriesEP15LineProbeReportRKN3cdc7Vector3ES5_N13SweepAndPrune8TestAxesEPFbP8GeometryPvESA_
    -static-libgcc
    -static-libstdc++
)
