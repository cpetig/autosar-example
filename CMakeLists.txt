cmake_minimum_required(VERSION 3.20)
project(SeatHeaterAutosarExample LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(SEATHEATER_WERROR "Treat warnings as errors" ON)
option(SEATHEATER_COVERAGE "Build with gcov instrumentation" OFF)

enable_testing()

# ---------------------------------------------------------------------------
# Unity test framework
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
  unity
  GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
  GIT_TAG        v2.6.1
  GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(unity)   # provides target "unity"

# ---------------------------------------------------------------------------
# Common settings for production code and tests
# ---------------------------------------------------------------------------
add_library(seatheater_options INTERFACE)
target_include_directories(seatheater_options INTERFACE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/include/rte
  ${CMAKE_CURRENT_SOURCE_DIR}/src/IoHwAb_SeatHeater
  ${CMAKE_CURRENT_SOURCE_DIR}/test/stubs
)
target_compile_options(seatheater_options INTERFACE -Wall -Wextra -Wpedantic)
if(SEATHEATER_WERROR)
  target_compile_options(seatheater_options INTERFACE -Werror)
endif()
if(SEATHEATER_COVERAGE)
  target_compile_options(seatheater_options INTERFACE --coverage -O0)
  target_link_options(seatheater_options INTERFACE --coverage)
endif()

set(SEATHEATER_SWCS
  SeatHeaterHmi
  SeatTempSensor
  SeatHeaterCtrl
  HeaterConfigMgr
  SeatHeaterActuator
  IoHwAb_SeatHeater
)

# ---------------------------------------------------------------------------
# Unit tests: one executable per SWC = SWC source + its RTE stub + test
# ---------------------------------------------------------------------------
foreach(swc IN LISTS SEATHEATER_SWCS)
  set(sources
    test/unit/test_${swc}.c
    src/${swc}/${swc}.c
  )
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/test/stubs/Rte_Stub_${swc}.c)
    list(APPEND sources test/stubs/Rte_Stub_${swc}.c)
  endif()
  add_executable(test_${swc} ${sources})
  target_link_libraries(test_${swc} PRIVATE seatheater_options unity)
  add_test(NAME unit.${swc} COMMAND test_${swc})
  set_tests_properties(unit.${swc} PROPERTIES LABELS unit)
endforeach()

# ---------------------------------------------------------------------------
# Integration test: all SWCs on the virtual RTE
# ---------------------------------------------------------------------------
set(all_swc_sources)
foreach(swc IN LISTS SEATHEATER_SWCS)
  list(APPEND all_swc_sources src/${swc}/${swc}.c)
endforeach()
add_executable(test_SeatHeaterSystem
  test/integration/test_SeatHeaterSystem.c
  test/integration/VirtualRte.c
  ${all_swc_sources}
)
target_include_directories(test_SeatHeaterSystem PRIVATE test/integration)
target_link_libraries(test_SeatHeaterSystem PRIVATE seatheater_options unity)
add_test(NAME integration.SeatHeaterSystem COMMAND test_SeatHeaterSystem)
set_tests_properties(integration.SeatHeaterSystem PROPERTIES LABELS integration)

# ---------------------------------------------------------------------------
# Model checks
# ---------------------------------------------------------------------------
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_test(NAME model.RteConsistency
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_rte_consistency.py
            ${CMAKE_CURRENT_SOURCE_DIR})
  set_tests_properties(model.RteConsistency PROPERTIES LABELS model)
endif()

find_program(BASH_PROGRAM bash)
if(BASH_PROGRAM)
  add_test(NAME model.ArxmlValidation
    COMMAND ${BASH_PROGRAM} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_arxml.sh)
  set_tests_properties(model.ArxmlValidation PROPERTIES LABELS model SKIP_RETURN_CODE 77)
endif()
