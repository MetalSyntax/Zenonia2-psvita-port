## This file is a quick tutorial on writing CMakeLists for targeting the Vita
cmake_minimum_required(VERSION 3.10)

## This includes the Vita toolchain, must go before project definition
# It is a convenience so you do not have to type
# -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake for cmake. It is
# highly recommended that you include this block for all projects.
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
  else()
    message(FATAL_ERROR "Please define VITASDK to point to your SDK path!")
  endif()
endif()
## Define project parameters here
# Name of the project
project(zenonia_2)
# This line adds Vita helper macros, must go after project definition in order
# to build Vita specific artifacts (self/vpk).
include("${VITASDK}/share/vita.cmake" REQUIRED)

## Configuration options for this app
# Display name (under bubble in LiveArea)
set(VITA_APP_NAME "Zenonia 2")
# Unique ID must be exactly 9 characters. Recommended: XXXXYYYYY where X =
# unique string of developer and Y = a unique number for this app
set(VITA_TITLEID  "PSVZ00002")
# Optional version string to show in LiveArea's more info screen
set(VITA_VERSION  "01.00")

## Currently unused by loader/so_util.c (reverted to the original, non-kubridge
## memory strategy after the Vita3K vitaGL crash turned out to be emulator
## session instability, not a memory-layout bug -- see port_progress.md §9.4).
## Kept as a no-op flag in case a Vita3K-specific path is reintroduced later.
## Real hardware is the default target now.
option(EMULATOR_BUILD "Target Vita3K instead of real hardware (currently unused, see comment above)" OFF)
if (EMULATOR_BUILD)
  add_definitions(-DEMULATOR_BUILD)
endif()

## Verbose JNI tracing (every GetMethodID/GetStaticMethodID lookup and
## dispatch). OFF by default -- Prince of Persia's Fixes_Log.md #12/13
## documents this exact setting (FALSOJNI_DEBUGLEVEL=0) making the game
## unplayably slow, since every JNI call pays a full file open+write+close.
## Turn ON only to debug a specific boot issue, then back OFF.
option(ENABLE_VERBOSE_JNI_LOG "Log every FalsoJNI call (debug only, slow)" OFF)
if (ENABLE_VERBOSE_JNI_LOG)
  add_definitions(-DFALSOJNI_DEBUGLEVEL=0)
endif()

## Botones virtuales en pantalla (D-pad y botones táctiles de Android).
## OFF por defecto: la PS Vita tiene botones físicos reales y se oculta el HUD
## táctil en pantalla aplicando un parche no-op a drawDpad y drawButton.
option(ENABLE_VIRTUAL_BUTTONS "Display virtual buttons/D-pad on screen (OFF = clean screen for PS Vita buttons)" OFF)
if (NOT ENABLE_VIRTUAL_BUTTONS)
  add_definitions(-DHIDE_VIRTUAL_BUTTONS)
endif()

## Shader de post-proceso (sharpen) opcional sobre el blit final del motor
## (compositor por-software 400x240 -> pantalla completa, ver
## port_progress.md Backlog B.1). OFF por defecto: el .vpk resultante es
## BIT-A-BIT equivalente al build ya confirmado en consola (postprocess.c
## queda en no-op, ver loader/postprocess.c). Compilar con esta opcion en ON
## en un build/VPK aparte (build.sh acepta un 2do argumento "shader") para
## poder comparar contra el build normal sin arriesgar la version ya probada.
option(ENABLE_POSTPROCESS_SHADER "Apply an experimental sharpen post-process shader to the engine's software-composited frame (see port_progress.md Backlog B.1)" OFF)
if (ENABLE_POSTPROCESS_SHADER)
  add_definitions(-DPOSTPROCESS_SHADER)
endif()

## Option to build a safe VPK without copyrighted assets
option(SAFE_DISTRIBUTION "Build VPK without copyrighted assets for safe distribution" OFF)

## Experimento: subir el buffer del compositor (400x240 RGB565) directo a
## vitaGL con GL_RGB/GL_UNSIGNED_SHORT_5_6_5, sin la conversion a RGBA8888 en
## CPU que loader/dynlib.c hace hoy (convert_rgb565_to_rgba8888, ver
## port_progress.md Fase 16.1).
option(ENABLE_SHARP_SCALING "Store the engine's 400x240 frame at 2x (nearest) so the final stretch to 960x544 is near-crisp instead of blurry bilinear" ON)
if (ENABLE_SHARP_SCALING)
  add_definitions(-DSHARP_SCALING)
endif()
option(ENABLE_NATIVE_RGB565_TEST "Experiment: upload RGB565 straight to vitaGL without the CPU conversion, to test whether GL_INVALID_ENUM still happens (see port_progress.md Fase 18)" ON)
if (ENABLE_NATIVE_RGB565_TEST)
  add_definitions(-DNATIVE_RGB565_TEST)
endif()

if (NOT DEFINED VPK_SUFFIX)
  if (ENABLE_POSTPROCESS_SHADER)
    set(VPK_SUFFIX "_shader")
  elseif (SAFE_DISTRIBUTION)
    set(VPK_SUFFIX "_safe")
  else()
    set(VPK_SUFFIX "")
  endif()
endif()

## Flags and includes for building
# Note that we make sure not to overwrite previous flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11")
# Optional. You can specify more param.sfo flags this way.
# ATTRIBUTE2=12 requests the extended/high memory budget. Without it, vitaGL's
# SceShaccCg (Cg shader compiler) initialization deterministically null-derefs
# inside Vita3K's call_import while starting the module -- confirmed by
# comparing against Prince of Persia's working Vita3K config, which sets this.
set(VITA_MKSFOEX_FLAGS "${VITA_MKSFOEX_FLAGS} -d PARENTAL_LEVEL=1 -d ATTRIBUTE2=12")
# Add any additional include paths here
include_directories(
  ./common # This is for debugScreenPrintf(), you shouldn't need it in your projects
  ./lib    # for <falso_jni/FalsoJNI.h>
  ./lib/vitagl/source # vendored vitaGL header, before the vitasdk sysroot one
)

# Add any additional library paths here
# ${CMAKE_CURRENT_BINARY_DIR} lets you use any library currently being built
link_directories(
  ${CMAKE_CURRENT_BINARY_DIR}
)

## Build and link
# Add all the files needed to compile here
add_executable(${PROJECT_NAME}
  ./loader/main.c
  ./loader/dynlib.c
  ./loader/so_util.c
  ./loader/java.c
  ./loader/audio.c
  ./loader/postprocess.c
  ./loader/image_load.c
  ./loader/controls.c
  ./common/debugScreen.c
  ./lib/falso_jni/FalsoJNI.c
  ./lib/falso_jni/FalsoJNI_ImplBridge.c
  ./lib/falso_jni/FalsoJNI_Logger.c
)

## vitaGL + vitaShaRK vendored in lib/ (same setup as Zenonia3-vita, confirmed on
## hardware). The SDK's prebuilt libvitaGL.a is not built with SOFTFP_ABI=1, which this
## softfp loader needs -> black screen from the menu on (log_1793915751, no GL errors).
## patches/vitagl-disable-system-app-mode.patch: second known black-screen cause.
## TEXTURES_SPEEDHACK: skip vitaGL's per-upload copy of the whole texture (it was copying
## the 1024x1024 compositor texture every frame); safe here since the GPU finishes the single
## fullscreen quad long before the engine's next ~20 ms software frame is uploaded.
set(VITAGL_MAKE_FLAGS_STR "SOFTFP_ABI=1 NO_SPLASHSCREEN=1 NO_DEBUG=1 TEXTURES_SPEEDHACK=1")
separate_arguments(VITAGL_MAKE_FLAGS UNIX_COMMAND "${VITAGL_MAKE_FLAGS_STR}")
set(VITAGL_STAMP "${CMAKE_BINARY_DIR}/vitagl.stamp")
add_custom_target(vitaGL_lib
  COMMAND bash "${CMAKE_SOURCE_DIR}/scripts/build_vitagl.sh" "${VITAGL_MAKE_FLAGS_STR}" "${VITAGL_STAMP}" "${CMAKE_SOURCE_DIR}/lib/vitagl" "${CMAKE_SOURCE_DIR}/patches"
  COMMAND make -C "${CMAKE_SOURCE_DIR}/lib/vitagl" ${VITAGL_MAKE_FLAGS}
  BYPRODUCTS "${CMAKE_SOURCE_DIR}/lib/vitagl/libvitaGL.a"
  COMMENT "Building vitaGL with ${VITAGL_MAKE_FLAGS_STR}..."
)
add_dependencies(${PROJECT_NAME} vitaGL_lib)
add_custom_target(vitashark_lib
  COMMAND make -C "${CMAKE_SOURCE_DIR}/lib/vitashark"
  BYPRODUCTS "${CMAKE_SOURCE_DIR}/lib/vitashark/libvitashark.a"
  COMMENT "Building vitaShaRK..."
)
add_dependencies(${PROJECT_NAME} vitashark_lib)

add_subdirectory("/Volumes/TOSHIBA EXT/PSVITA Develop/menu-extras-vita" vita_extras_menu)

# Library to link to (drop the -l prefix).
target_link_libraries(${PROJECT_NAME}
  vita_extras_menu
  "${CMAKE_SOURCE_DIR}/lib/vitagl/libvitaGL.a"
  stdc++ # vitaGL's shader preprocessor is C++
  "${CMAKE_SOURCE_DIR}/lib/vitashark/libvitashark.a"
  mathneon
  m
  # Decodificador OGG Vorbis (Tremor, punto fijo) para loader/audio.c
  vorbisidec
  ogg
  -Wl,--whole-archive pthread -Wl,--no-whole-archive
  SceDisplay_stub
  SceCtrl_stub
  SceTouch_stub
  SceAudio_stub
  SceAudioIn_stub
  SceAppMgr_stub
  SceAppUtil_stub
  SceSysmodule_stub
  ScePower_stub
  SceGxm_stub
  SceShaccCg_stub
  SceShaccCgExt
  SceCommonDialog_stub
  SceKernelDmacMgr_stub
  SceLibKernel_stub
  taihen_stub
  kubridge_stub
)

## Create Vita files
vita_create_self(${PROJECT_NAME}.self ${PROJECT_NAME} UNSAFE NOASLR)
# The FILE directive lets you add additional files to the VPK, the syntax is
# FILE src_path dst_path_in_vpk. In this case, we add the LiveArea paths.

if(SAFE_DISTRIBUTION)
  vita_create_vpk(${PROJECT_NAME}${VPK_SUFFIX}.vpk ${VITA_TITLEID} ${PROJECT_NAME}.self
    VERSION ${VITA_VERSION}
    NAME ${VITA_APP_NAME}
  )
else()
  vita_create_vpk(${PROJECT_NAME}${VPK_SUFFIX}.vpk ${VITA_TITLEID} ${PROJECT_NAME}.self
    VERSION ${VITA_VERSION}
    NAME ${VITA_APP_NAME}
    FILE sce_sys/icon0.png sce_sys/icon0.png
    FILE sce_sys/livearea/contents/bg0.png sce_sys/livearea/contents/bg0.png
    FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
    FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
    FILE extras/manual/en/001.png sce_sys/manual/001.png
    FILE extras/manual/en/002.png sce_sys/manual/002.png
    FILE extras/manual/en/003.png sce_sys/manual/003.png
    FILE extras/manual/en/001.png sce_sys/manual/01/001.png
    FILE extras/manual/en/002.png sce_sys/manual/01/002.png
    FILE extras/manual/en/003.png sce_sys/manual/01/003.png
    FILE extras/manual/en/001.png sce_sys/manual/18/001.png
    FILE extras/manual/en/002.png sce_sys/manual/18/002.png
    FILE extras/manual/en/003.png sce_sys/manual/18/003.png
    FILE extras/manual/es/001.png sce_sys/manual/03/001.png
    FILE extras/manual/es/002.png sce_sys/manual/03/002.png
    FILE extras/manual/es/003.png sce_sys/manual/03/003.png
    FILE extras/manual/pt/001.png sce_sys/manual/07/001.png
    FILE extras/manual/pt/002.png sce_sys/manual/07/002.png
    FILE extras/manual/pt/003.png sce_sys/manual/07/003.png
    FILE extras/manual/pt/001.png sce_sys/manual/17/001.png
    FILE extras/manual/pt/002.png sce_sys/manual/17/002.png
    FILE extras/manual/pt/003.png sce_sys/manual/17/003.png
    # logo.png/title.png/touch.png (splash/titulo/aviso "toca para continuar"
    # que el loader dibuja en vez de la pantalla blanca de logo/titulo, ver
    # splash_* en main.c) ya NO se empaquetan en el VPK: se decodifican en el
    # dispositivo desde ux0:data/zenonia-2/drawable/, deployado por FTP igual
    # que el resto de los assets (ver manage_vita.py e INSTALL.md).
  )
endif()