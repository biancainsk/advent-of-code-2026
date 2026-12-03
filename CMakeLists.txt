cmake_minimum_required(VERSION 3.20)
project(aoc2026 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(aoc_common INTERFACE)
target_include_directories(aoc_common INTERFACE ${CMAKE_SOURCE_DIR}/common)
target_compile_options(aoc_common INTERFACE -Wall -Wextra -Wpedantic)

# Every folder named dayNN under days/ becomes an executable called dayNN.
file(GLOB DAY_DIRS RELATIVE ${CMAKE_SOURCE_DIR}/days ${CMAKE_SOURCE_DIR}/days/day*)
foreach(day ${DAY_DIRS})
  if(IS_DIRECTORY ${CMAKE_SOURCE_DIR}/days/${day})
    file(GLOB SRC ${CMAKE_SOURCE_DIR}/days/${day}/*.cpp)
    add_executable(${day} ${SRC})
    target_link_libraries(${day} PRIVATE aoc_common)
    # Default input path baked in: inputs/dayNN.txt
    target_compile_definitions(${day} PRIVATE
      AOC_DEFAULT_INPUT="${CMAKE_SOURCE_DIR}/inputs/${day}.txt")
  endif()
endforeach()
