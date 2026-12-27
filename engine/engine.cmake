# engine/engine.cmake -- the shared Namco System 22 / Super 22 engine.
# Included by every game's CMakeLists (Prop Cycle at the root, raverace/, ...):
#   include(<path>/engine/engine.cmake)
# gives NAMCO22_ENGINE_DIR, NAMCO22_ENGINE_GL_SRC (geometry, display-list walker,
# texture bake, GL rasteriser, render target) and NAMCO22_ENGINE_SND_SRC (C352,
# the sound MCU's on-chip peripherals). A fix here is a fix for every game.
get_filename_component(NAMCO22_ENGINE_DIR ${CMAKE_CURRENT_LIST_DIR} ABSOLUTE)
set(NAMCO22_ENGINE_GL_SRC
    ${NAMCO22_ENGINE_DIR}/eng.c
    ${NAMCO22_ENGINE_DIR}/geo_hw.c
    ${NAMCO22_ENGINE_DIR}/slave_list.c
    ${NAMCO22_ENGINE_DIR}/eng_ghost.c
    ${NAMCO22_ENGINE_DIR}/tex_bake.c
    ${NAMCO22_ENGINE_DIR}/render_target.c
    ${NAMCO22_ENGINE_DIR}/quad_gl.c
    ${NAMCO22_ENGINE_DIR}/hud_edges.c
    ${NAMCO22_ENGINE_DIR}/post_gl.c
)
# the Super 22 layers every Super 22 game shares: depth fog + mixer state, the C374 sprites, the text tilemap. Each
# game fills them from its own RAM (Prop Cycle src/pc_live2d.c, Tokyo Wars tokyowar/src/tw_video.c)
set(NAMCO22_ENGINE_SS22_SRC
    ${NAMCO22_ENGINE_DIR}/fog_hw.c
    ${NAMCO22_ENGINE_DIR}/sprite_hw.c
    ${NAMCO22_ENGINE_DIR}/text_hw.c
    ${NAMCO22_ENGINE_DIR}/ss22_gl.c
    ${NAMCO22_ENGINE_DIR}/frame_rule.c
)
# LINK PLAY (docs/LINK_NOTES.md): the C139 link chip, the network between cabinets, the host's options and start-up gathering. Part of
# the Super 22 host below; Rave Racer (raverace/) links it too.
set(NAMCO22_ENGINE_LINK_SRC
    ${NAMCO22_ENGINE_DIR}/lan139.c
    ${NAMCO22_ENGINE_DIR}/link_net.c
    ${NAMCO22_ENGINE_DIR}/link_host.c
)
# THE HOST of the Super 22 games whose 68K is a lifted program (Tokyo Wars, Dirt Dash): the window, the controls, the board (memory map
# and devices), the master DSP and sound-MCU hosts, the video RAM -> engine, the trace environment and the scheduler/command line
# (ss22_run.c). A game is one table (src/<game>_game.c, engine/ss22_game.h). Needs the menu group below
# a cabinet's steering motor on a force-feedback wheel (SDL haptic): Dirt Dash through ss22_input.c, Rave Racer's own host
set(NAMCO22_ENGINE_FFB_SRC ${NAMCO22_ENGINE_DIR}/eng_ffb.c)
set(NAMCO22_ENGINE_SS22_HOST_SRC
    ${NAMCO22_ENGINE_DIR}/ss22_host.c
    ${NAMCO22_ENGINE_DIR}/ss22_out.c
    ${NAMCO22_ENGINE_DIR}/ss22_input.c
    ${NAMCO22_ENGINE_DIR}/twin_stick.c
    ${NAMCO22_ENGINE_FFB_SRC}
    ${NAMCO22_ENGINE_DIR}/ss22_board.c
    ${NAMCO22_ENGINE_DIR}/ss22_link.c
    ${NAMCO22_ENGINE_DIR}/c139.c
    ${NAMCO22_ENGINE_DIR}/ss22_dsp.c
    ${NAMCO22_ENGINE_DIR}/ss22_snd.c
    ${NAMCO22_ENGINE_DIR}/ss22_video.c
    ${NAMCO22_ENGINE_DIR}/ss22_env.c
    ${NAMCO22_ENGINE_DIR}/ss22_run.c
    ${NAMCO22_ENGINE_LINK_SRC}
)
# THE MENU AND THE DISPLAY CHOICES (Nuklear): a settings file, the display modes (widescreen, window mode/size, resolution,
# aspect, scaling) and the menu bar every game's Escape menu is. Its own list because eng_ui.c defines Nuklear's
# implementation: a binary links it OR Prop Cycle's src/ui_menu.c, never both.
set(NAMCO22_ENGINE_UI_SRC
    ${NAMCO22_ENGINE_DIR}/eng_cfg.c
    ${NAMCO22_ENGINE_DIR}/eng_display.c
    ${NAMCO22_ENGINE_DIR}/eng_ui.c
    ${NAMCO22_ENGINE_DIR}/eng_crosshair.c
)
# ONLINE PLAY (docs/NETPLAY.md): the NMN2 client every game shares (net.c), the built-in LAN host (net_host.c) and the Online
# menu page for the shared menu (eng_net_ui.c; needs NAMCO22_ENGINE_UI_SRC). A game supplies one eng_net_game (net.h).
# Windows: link ws2_32.
set(NAMCO22_ENGINE_NET_SRC
    ${NAMCO22_ENGINE_DIR}/net.c
    ${NAMCO22_ENGINE_DIR}/net_host.c
)
set(NAMCO22_ENGINE_NET_UI_SRC ${NAMCO22_ENGINE_DIR}/eng_net_ui.c)
# first-run ROM setup from MAME's zips (table-driven: the game supplies its chip list) and Windows start-up; needs zlib
set(NAMCO22_ENGINE_ROMZIP_SRC
    ${NAMCO22_ENGINE_DIR}/romzip.c
    ${NAMCO22_ENGINE_DIR}/win_startup.c
)
# the master DSP: bus, semantics, step (the program itself is each game's
# translation, gen/<game>_c25.c, made by tools/gen/c25_translate.py)
set(NAMCO22_ENGINE_C25_SRC
    ${NAMCO22_ENGINE_DIR}/c25/c25_bus.c
    ${NAMCO22_ENGINE_DIR}/c25/c25_core.c
    ${NAMCO22_ENGINE_DIR}/c25/c71_bios.c      # the DSP BIOS, built in: no c71.bin / namcoc71.zip needed
)
# the interpreter ORACLE the translations are gated against: dev builds only
get_filename_component(NAMCO22_TOOLS_DIR ${NAMCO22_ENGINE_DIR}/../tools ABSOLUTE)
set(NAMCO22_C25_ORACLE_SRC ${NAMCO22_TOOLS_DIR}/c25oracle/c25_interp.c)
# the 68K host runtime of the LIFTED games (register file, shadow return stack, interrupt entry,
# trace hook); the memory map, devices and scheduler stay with each game
set(NAMCO22_ENGINE_LIFT_SRC
    ${NAMCO22_ENGINE_DIR}/lift_cpu.c
    ${NAMCO22_ENGINE_DIR}/lift_env.c
)
set(NAMCO22_ENGINE_SND_SRC
    ${NAMCO22_ENGINE_DIR}/c352.c
    ${NAMCO22_ENGINE_DIR}/audio_out.c
    ${NAMCO22_ENGINE_DIR}/snd/m377_periph.c
)
include_directories(${NAMCO22_ENGINE_DIR} ${NAMCO22_ENGINE_DIR}/snd ${NAMCO22_ENGINE_DIR}/c25 ${NAMCO22_TOOLS_DIR}/c25oracle)
set_source_files_properties(${NAMCO22_ENGINE_NET_SRC} ${NAMCO22_ENGINE_NET_UI_SRC} ${NAMCO22_ENGINE_GL_SRC} ${NAMCO22_ENGINE_SS22_SRC} ${NAMCO22_ENGINE_SS22_HOST_SRC} ${NAMCO22_ENGINE_UI_SRC} ${NAMCO22_ENGINE_ROMZIP_SRC} ${NAMCO22_ENGINE_SND_SRC} ${NAMCO22_ENGINE_C25_SRC} ${NAMCO22_ENGINE_LIFT_SRC}
    PROPERTIES COMPILE_FLAGS "-Wall -Wno-unused-variable -Wno-unused-function -Wno-misleading-indentation")

include(${CMAKE_CURRENT_LIST_DIR}/../packaging/windows/version.cmake)   # publisher and version details on each Windows program

# SAVE STATES (eng_savestate.c): a program with the Super 22 scheduler (ss22_run.c) or Rave Racer's (raverace/src/rr_main.c) gets its sources in a new LINK ORDER -- the
# begin marker, the emulated machine's files, the end marker and eng_savestate.c, then the PC's side (window, OpenGL, sound out,
# input, menu, settings, network) -- so everything between the markers is the machine's state. ss22_gl.c is INSIDE: its text and
# sprite layers' latches are the machine's (a load without them drew the frame wrong); its OpenGL names are made in the same order by
# every run of a build, so a load puts back the same values. A file of the PC's side placed
# inside would have its values (an OpenGL texture's name, a socket) put back by a load: add it to NAMCO22_SS_HOST.
set(NAMCO22_SS_HOST audio_out.c eng_cfg.c eng_crosshair.c eng_display.c eng_ffb.c eng_net_ui.c eng_ui.c gl_dyn.c hud_edges.c link_host.c
    link_net.c net.c net_host.c post_gl.c quad_gl.c render_target.c romzip.c ss22_host.c ss22_input.c ss22_out.c ss22_link.c
    tex_bake.c twin_stick.c win_startup.c rr_view.c rr_win.c rr_romzip.c
    main.c renderer_2d.c renderer_3d.c audio.c ui_menu.c input.c pedal_enc.c pedal_enc_serial.c screenshot.c framedump.c rom_zip.c
    rom_loader.c flight_rec.c trace.c)   # (the last two lines: Prop Cycle's own, src/; its audio_hle.c is INSIDE -- the C352)
# (raverace/src/rr_audio.c is INSIDE: it holds the C352 sound chip -- its PC side, the device and the ring, is eng_ss_keep'd)
function(namco22_savestate_order)
  get_property(targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
  foreach(t IN LISTS targets)
    get_target_property(src ${t} SOURCES)
    if(NOT src OR NOT "${src}" MATCHES "(ss22_run|rr_main|src/main)\\.c")
      continue()
    endif()
    set(state "") 
    set(host "")
    foreach(f IN LISTS src)
      get_filename_component(n "${f}" NAME)
      if(NOT n MATCHES "\\.c$" OR n IN_LIST NAMCO22_SS_HOST OR n MATCHES "_(net|host|input|ui|gl)\\.c$")
        list(APPEND host "${f}")
      else()
        list(APPEND state "${f}")
      endif()
    endforeach()
    if("${src}" MATCHES "src/main\\.c")             # Prop Cycle: no lifted 68000 -- the save point is its main loop (src/main.c)
      set_source_files_properties(${NAMCO22_ENGINE_DIR}/eng_savestate.c TARGET_DIRECTORY ${t} PROPERTIES COMPILE_DEFINITIONS ENG_SS_NO_RR)
    endif()
    set_property(TARGET ${t} PROPERTY SOURCES ${NAMCO22_ENGINE_DIR}/eng_ss_begin.c ${state} ${NAMCO22_ENGINE_DIR}/eng_ss_end.c
                 ${NAMCO22_ENGINE_DIR}/eng_savestate.c ${host})
  endforeach()
endfunction()
cmake_language(DEFER CALL namco22_savestate_order)

# RECOMP ACHIEVEMENTS (RecompLauncher, third_party/rl_achievements = elripalda/RecompAchievements v1.2.0, its own licence): a game that fires
# events (rr_game_t.achieve) talks to the launcher through it; linked into every game on the raverace runtime (rr_main.c calls it).
if(NOT TARGET rl_achievements)
  add_subdirectory(${NAMCO22_ENGINE_DIR}/../third_party/rl_achievements ${CMAKE_BINARY_DIR}/rl_achievements EXCLUDE_FROM_ALL)
endif()
link_libraries(rl_achievements)
# the release number (packaging/windows/version.cmake) for the launcher's "versions" check
file(STRINGS ${NAMCO22_ENGINE_DIR}/../packaging/windows/version.cmake _pzv REGEX "set\\(POLYGONIZER_VERSION [0-9.]+\\)")
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" _pzv "${_pzv}")
# (for that one file: on every file, a new version number would compile all the translated code again)
set_property(SOURCE ${NAMCO22_ENGINE_DIR}/../raverace/src/rr_main.c ${NAMCO22_ENGINE_DIR}/ss22_run.c APPEND PROPERTY COMPILE_DEFINITIONS POLYGONIZER_VERSION_STR="${_pzv}")
