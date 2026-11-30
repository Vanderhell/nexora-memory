# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.16)
project(nexora-memory VERSION 0.1.0 LANGUAGES C)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(NEXORA_BUILD_TESTS "Build selected deterministic regression tests" OFF)
option(NEXORA_BUILD_EXAMPLES "Build the examples" OFF)
option(NEXORA_BUILD_BENCHMARKS "Build benchmarks (not run by default)" OFF)
option(NEXORA_BUILD_RESEARCH "Build historical experimental components and campaigns" OFF)

add_library(nexora_memory
  src/structural_memory.c
)
add_library(nexora::memory ALIAS nexora_memory)
add_library(structural_memory ALIAS nexora_memory)
set_target_properties(nexora_memory PROPERTIES EXPORT_NAME memory INTERFACE_NEXORA_LICENSE "Apache-2.0")
target_include_directories(nexora_memory
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_features(nexora_memory PUBLIC c_std_11)
if(MSVC)
  target_compile_options(nexora_memory PRIVATE /W4 /WX)
else()
  target_compile_options(nexora_memory PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

if(NEXORA_BUILD_TESTS)
  include(CTest)
  if(BUILD_TESTING)
    add_executable(nexora_memory_test_test_structural_memory tests/test_structural_memory.c tests/reference_model.c)
    target_link_libraries(nexora_memory_test_test_structural_memory PRIVATE nexora_memory)
    if(MSVC)
      target_compile_options(nexora_memory_test_test_structural_memory PRIVATE /UNDEBUG /W4 /WX)
    else()
      target_compile_options(nexora_memory_test_test_structural_memory PRIVATE -UNDEBUG -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME nexora_memory_test_structural_memory COMMAND nexora_memory_test_test_structural_memory)
  endif()
endif()

if(NEXORA_BUILD_EXAMPLES)
  foreach(example minimal application_fixed_memory)
    add_executable(nexora_memory_example_${example} examples/${example}.c)
    target_link_libraries(nexora_memory_example_${example} PRIVATE nexora_memory)
  endforeach()
  if(NEXORA_BUILD_TESTS AND BUILD_TESTING)
    add_test(NAME nexora_memory_example_minimal COMMAND nexora_memory_example_minimal)
    add_test(NAME nexora_memory_example_application COMMAND nexora_memory_example_application_fixed_memory)
  endif()
endif()

if(NEXORA_BUILD_BENCHMARKS)
  add_executable(nexora_memory_benchmark bench/bench_structural_memory.c)
  target_link_libraries(nexora_memory_benchmark PRIVATE nexora_memory)
endif()

if(NEXORA_BUILD_RESEARCH)
  add_executable(nexora_memory_learning_campaign tests/learning_campaign.c)
  target_link_libraries(nexora_memory_learning_campaign PRIVATE nexora_memory)
endif()

install(TARGETS nexora_memory
  EXPORT NEXORAmemoryTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT NEXORAmemoryTargets
  FILE nexora-memoryTargets.cmake
  NAMESPACE nexora::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nexora-memory
)
configure_package_config_file(
  cmake/nexora-memoryConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-memoryConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nexora-memory
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-memoryConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-memoryConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/nexora-memoryConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nexora-memory
)
