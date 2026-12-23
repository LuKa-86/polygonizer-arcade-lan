cmake_minimum_required(VERSION 3.16)
project(motoxgo C)
# Motocross Go! (Namco System 23) on the SHARED System 23 host (../s23/host.cmake): this directory adds only the game's table
# (src/mx_game.c), its lifted main program (gen/motoxgo_lifted_NN.c), its two translated H8 programs and the AMC board's translated
# F2MC-16 program. Ported from spacestate1's namco22-decompile 0.11.0 (motoxgo/ on its tc2/ host).
# gen/motoxgo_lifted_NN.c: ghidra/run_all.sh, then (see PLAN.md)
#   LIFT_IDLE_LOOPS=tools/idle_loops.txt python3 ../tc2/tools/lift/lift.py decompiled/pcode.txt gen motoxgo prog.bin
#   python3 ../tc2/tools/lift/lift_split.py gen/motoxgo_lifted.c 16 && rm gen/motoxgo_lifted.c
# MEMORY: each lifted part needs ~1 GB of gcc; the machine has no swap -- build with few jobs (JOBS=4 ./build.sh).
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)
add_compile_options(-fno-strict-aliasing -fwrapv)
include(${CMAKE_CURRENT_SOURCE_DIR}/../s23/host.cmake)
file(GLOB MX_LIFTED CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/gen/motoxgo_lifted_*.c)
if(NOT MX_LIFTED)
  message(FATAL_ERROR "gen/motoxgo_lifted_NN.c missing: run the lift (see the comment above)")
endif()
set_source_files_properties(${MX_LIFTED} PROPERTIES COMPILE_OPTIONS "-O1;-foptimize-sibling-calls;-w;-include;${S23_HOST_DIR}/include/s23_mips_rt.h")
# THE TWO H8 PROGRAMS, translated at build time with the System 23 translator from sub.bin / io.bin (tools/make_prog.py) and MAME's coverage of them
file(GLOB H8SUB_COV CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cov/h8sub_*.pcs)
file(GLOB H8IO_COV CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cov/h8io_*.pcs)
string(REPLACE ".pcs" "" H8SUB_PREFIX "${H8SUB_COV}")
string(REPLACE ".pcs" "" H8IO_PREFIX "${H8IO_COV}")
set(H8T ${S23_HOST_DIR}/tools/h8)
set(H8_TOOLS ${H8T}/h8_translate.py ${H8T}/h8_decode.py ${H8T}/h8_ops.txt ${H8T}/h8_timing.txt)
add_custom_command(OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/gen/mx_sub.c
    COMMAND python3 ${H8T}/h8_translate.py sub.bin 1 s23sub gen/mx_sub.c ${H8SUB_PREFIX}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/sub.bin ${H8_TOOLS} ${H8SUB_COV} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
add_custom_command(OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/gen/mx_io.c
    COMMAND ${CMAKE_COMMAND} -E env H8_ROMSIZE=0x4000 python3 ${H8T}/h8_translate.py io.bin 0 s23io gen/mx_io.c ${H8IO_PREFIX}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/io.bin ${H8_TOOLS} ${H8IO_COV} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
# THE AMC BOARD'S PROGRAM (MB90611A, F2MC-16), translated at build time from exio.bin (tools/make_prog.py) and the static walk of it
# (cov/amc_static.pcs: every instruction reachable from the vectors; no computed jumps)
set(F2T ${CMAKE_CURRENT_SOURCE_DIR}/../tools/f2mc16)
add_custom_command(OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/gen/mx_amc.c
    COMMAND python3 ${F2T}/f2mc_translate.py exio.bin FE0000 cov/amc_static.pcs --name mx_amc_run --out gen/mx_amc.c
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/exio.bin ${F2T}/f2mc_translate.py ${CMAKE_CURRENT_SOURCE_DIR}/cov/amc_static.pcs WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
set(MX_SRC ${S23_HOST_SRC} src/mx_game.c gen/mx_sub.c gen/mx_io.c gen/mx_amc.c ${MX_LIFTED} ${S23_HOST_TAIL} ${CMAKE_CURRENT_SOURCE_DIR}/../finfurl/src/ff_link.c)   # (the cabinet link: Final Furlong's, src/mx_game.c)
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/../finfurl/src/ff_link.c PROPERTIES COMPILE_DEFINITIONS LINK_GAME_MX)
option(PORTABLE "Bind glibc symbols to baseline versions (runs on glibc >= 2.34)" ON)
if(PORTABLE AND NOT WIN32 AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
  add_compile_options(-include ${S23_HOST_DIR}/include/glibc_compat.h)
endif()
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
if(WIN32)
  set(ZLIB_USE_STATIC_LIBS ON)
endif()
find_package(ZLIB REQUIRED)
find_package(Threads REQUIRED)
if(WIN32)
  # Windows (MinGW-w64, ./build-windows.sh): Time Crisis 2's block -- no console, one static .exe, opengl32, Winsock for the recoil output
  add_compile_options(-include ${S23_HOST_DIR}/include/win_compat.h)
  set(MX_TARGETS motoxgo)
  set(MX_SYS_LIBS opengl32 ws2_32)
  set(MX_LINK_OPTS -mwindows -static -static-libgcc -Wl,--stack,268435456)   # 256 MB main stack (as Gunmen Wars and Crisis Zone: the lifted code nests a C frame per MIPS call)
else()
  set(OpenGL_GL_PREFERENCE GLVND)
  find_package(OpenGL REQUIRED)
  set(MX_TARGETS motoxgo motoxgo_trace)
  set(MX_SYS_LIBS OpenGL::GL m)
  set(MX_LINK_OPTS "")
endif()
foreach(t ${MX_TARGETS})
  add_executable(${t} ${MX_SRC})
  # include/ first: its s23_lifted.h names THIS game's lifted program
  target_include_directories(${t} PRIVATE include gen ${S23_HOST_INCLUDE} ${SDL2_INCLUDE_DIRS})
  if(WIN32)
    target_link_libraries(${t} ${SDL2_STATIC_LDFLAGS} ZLIB::ZLIB Threads::Threads ${MX_SYS_LIBS})
  else()
    target_link_libraries(${t} ${SDL2_LIBRARIES} ZLIB::ZLIB Threads::Threads ${MX_SYS_LIBS})
  endif()
  target_link_options(${t} PRIVATE ${MX_LINK_OPTS})
endforeach()
if(TARGET motoxgo_trace)
  target_compile_definitions(motoxgo_trace PRIVATE RR_TRACE)
endif()
