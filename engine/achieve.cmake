# achieve.cmake -- RECOMP ACHIEVEMENTS (RecompLauncher, third_party/rl_achievements = elripalda/RecompAchievements, its own licence) for a program
# that does not use engine/engine.cmake: the System 21 and System 23 games. engine/eng_ach_host.h calls it.
if(NOT TARGET rl_achievements)
  add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../third_party/rl_achievements ${CMAKE_BINARY_DIR}/rl_achievements EXCLUDE_FROM_ALL)
  set_target_properties(rl_achievements PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "")   # its header is included by path: a new include folder on the whole program would
endif()                                                                          # compile all of its translated code again
