# version.cmake -- every Windows program of the package carries its publisher and version details (Properties > Details).
# An unsigned program with none looks the least trustworthy to an antivirus; this is what the free side of that can do.
# Included by engine/engine.cmake, s23/host.cmake, the System 21 games' and the launcher's CMakeLists: at the end of the
# including folder, each of its programs gets a generated .rc. Raise POLYGONIZER_VERSION with each release.
set(POLYGONIZER_VERSION 0.21.3)
# every system: the number on the window's title and in the Esc menu (engine/eng_version.h). Given to these files only: on every file, a new number
# would compile all the translated code again
if(NOT POLYGONIZER_VERSION_SHOWN)
  set(POLYGONIZER_VERSION_SHOWN 1)
  foreach(f engine/eng_ui.c engine/ss22_host.c engine/link_host.c raverace/src/rr_ui.c raverace/src/rr_host.c s23/src/eng/eng_ui.c s23/src/s23_window.c
            src/ui_menu.c src/main.c s23/src/s23_ach.c winrun/src/host/cs21_main.c driveyes/src/host/cs21_main.c cybsled/src/host/cs21_main.c
            aircomb/src/host/cs21_main.c solvalou/src/host/cs21_main.c starblad/src/host/cs21_main.c)
    get_filename_component(f ${CMAKE_CURRENT_LIST_DIR}/../../${f} ABSOLUTE)
    set_property(SOURCE ${f} APPEND PROPERTY COMPILE_DEFINITIONS POLYGONIZER_VERSION_STR="${POLYGONIZER_VERSION}")
  endforeach()
endif()
if(WIN32 AND NOT POLYGONIZER_VERSION_INFO)
  set(POLYGONIZER_VERSION_INFO 1)
  enable_language(RC)
  # REPRODUCIBLE programs: no link-time stamp, so a version of a game is the same file every build -- once an antivirus has cleared
  # it (a false-positive report, its cloud check), every copy stays cleared, instead of each build being a new, unknown file
  add_link_options(-Wl,--no-insert-timestamp)
  function(polygonizer_version_info)
    string(REPLACE "." "," v4 "${POLYGONIZER_VERSION}.0")
    get_property(targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(t IN LISTS targets)
      get_target_property(type ${t} TYPE)
      if(NOT type STREQUAL "EXECUTABLE")
        continue()
      endif()
      set(rc "${CMAKE_CURRENT_BINARY_DIR}/${t}_version.rc")
      file(WRITE "${rc}" "#include <winver.h>
VS_VERSION_INFO VERSIONINFO
FILEVERSION ${v4}
PRODUCTVERSION ${v4}
FILEOS VOS_NT_WINDOWS32
FILETYPE VFT_APP
BEGIN
  BLOCK \"StringFileInfo\"
  BEGIN
    BLOCK \"080904b0\"
    BEGIN
      VALUE \"CompanyName\", \"Polygonizer project (open source)\"
      VALUE \"FileDescription\", \"Polygonizer - arcade game port\"
      VALUE \"FileVersion\", \"${POLYGONIZER_VERSION}\"
      VALUE \"InternalName\", \"${t}\"
      VALUE \"LegalCopyright\", \"Open source - see LICENSE at github.com/LuKa-86/polygonizer-arcade-lan\"
      VALUE \"ProductName\", \"Polygonizer\"
      VALUE \"ProductVersion\", \"${POLYGONIZER_VERSION}\"
    END
  END
  BLOCK \"VarFileInfo\"
  BEGIN
    VALUE \"Translation\", 0x809, 1200
  END
END
")
      target_sources(${t} PRIVATE "${rc}")
    endforeach()
  endfunction()
  cmake_language(DEFER CALL polygonizer_version_info)
endif()
