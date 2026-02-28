cmake_minimum_required(VERSION 3.16)
project(diaglabr VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DIAGLABR_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
option(DIAGLABR_ENABLE_SANITIZERS "Build with ASan+UBSan" OFF)

if (MSVC)
  add_compile_options(/W4)
  if (DIAGLABR_WARNINGS_AS_ERRORS)
    add_compile_options(/WX)
  endif()
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
  if (DIAGLABR_WARNINGS_AS_ERRORS)
    add_compile_options(-Werror)
  endif()
endif()

if (DIAGLABR_ENABLE_SANITIZERS AND NOT MSVC)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

add_library(diagcore
  diagcore/src/test_registry.cpp
  diagcore/src/runner.cpp
  diagcore/src/json_utils.cpp
  diagcore/src/system_utils.cpp
)
target_include_directories(diagcore PUBLIC diagcore/include)

add_executable(diaglabr
  cli/main.cpp
  tests/plugins/cpu_feature_topology_test.cpp
  tests/plugins/memory_numa_sanity_test.cpp
  tests/plugins/pcie_topology_link_health_test.cpp
  tests/plugins/linux_driver_health_snapshot_test.cpp
  tests/plugins/gpu_smoke_test.cpp
)
target_link_libraries(diaglabr PRIVATE diagcore)

enable_testing()
add_test(NAME diaglabr_help COMMAND diaglabr)
add_test(NAME diaglabr_list COMMAND diaglabr list)
