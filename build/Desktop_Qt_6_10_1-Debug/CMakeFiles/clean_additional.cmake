# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles/RiskRlSimulation_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/RiskRlSimulation_autogen.dir/ParseCache.txt"
  "RiskRlSimulation_autogen"
  )
endif()
