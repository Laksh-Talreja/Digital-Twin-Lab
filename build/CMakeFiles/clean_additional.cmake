# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\DigitalTwinLab_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\DigitalTwinLab_autogen.dir\\ParseCache.txt"
  "DigitalTwinLab_autogen"
  )
endif()
