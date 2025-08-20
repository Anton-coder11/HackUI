# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\HackerUi_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\HackerUi_autogen.dir\\ParseCache.txt"
  "HackerUi_autogen"
  )
endif()
