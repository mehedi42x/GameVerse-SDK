cmake_minimum_required(VERSION 3.20)
project(GameVerseSDK VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- Modular switches: use only what you need -------------------------------
# Each module has its own SemVer + git tag (<module>/v<version>); see
# modules.json and docs/VERSIONING.md. scripts/check_modules.py enforces
# that modules.json and the GV_MODULE_VERSION values below stay in sync.
option(GV_SDK_HEADERS    "Developer API headers (gv/sdk.hpp)" ON)
option(GV_SDK_VALIDATION "Capability/argument validation (gv/sdk_validation.hpp)" ON)
option(GV_SDK_PACKAGE    "Package format reader (gv/gvpkg.hpp)" ON)
option(GV_SDK_EXAMPLES   "Build examples against the reference host stub" ON)
option(GV_SDK_TESTS      "Build C++ tests" ON)
option(GV_SDK_SANITIZERS "ASan+UBSan (dev/test)" OFF)

if(GV_SDK_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -g)
  add_link_options(-fsanitize=address,undefined)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Helper: one header-only module = one INTERFACE target with its own version.
function(gv_sdk_module target export_name module_name module_version)
  add_library(${target} INTERFACE)
  add_library(gv::sdk::${export_name} ALIAS ${target})
  target_include_directories(${target} INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
  target_compile_features(${target} INTERFACE cxx_std_20)
  set_target_properties(${target} PROPERTIES
      GV_MODULE_NAME "${module_name}" GV_MODULE_VERSION "${module_version}"
      EXPORT_NAME "sdk::${export_name}")
endfunction()

set(GV_SDK_INSTALL_TARGETS "")
if(GV_SDK_HEADERS)
  gv_sdk_module(gv_sdk headers sdk-headers 0.1.0)
  add_library(gv::sdk ALIAS gv_sdk)  # primary developer target
  gv_sdk_module(gv_sdk_version version sdk-version 0.1.0)
  list(APPEND GV_SDK_INSTALL_TARGETS gv_sdk gv_sdk_version)
endif()
if(GV_SDK_VALIDATION)
  gv_sdk_module(gv_sdk_validation validation sdk-validation 0.1.0)
  if(GV_SDK_HEADERS)
    target_link_libraries(gv_sdk_validation INTERFACE gv_sdk)
  endif()
  list(APPEND GV_SDK_INSTALL_TARGETS gv_sdk_validation)
endif()
if(GV_SDK_PACKAGE)
  gv_sdk_module(gv_sdk_package package package-format 0.1.0)
  list(APPEND GV_SDK_INSTALL_TARGETS gv_sdk_package)
endif()

# Reference host stub: implements every gv::sdk host import in memory so
# examples/templates can run locally. Test/example use only — production
# hosts provide the real capability bridge. Never ship it in a package.
if(GV_SDK_EXAMPLES AND GV_SDK_HEADERS)
  add_library(gv_sdk_host_stub examples/host_stub.cpp)
  target_link_libraries(gv_sdk_host_stub PUBLIC gv_sdk)
  foreach(example quest_inventory checkpoint_timer interaction)
    add_executable(gv_example_${example} examples/${example}.cpp)
    target_compile_definitions(gv_example_${example} PRIVATE GV_EXAMPLE_MAIN)
    target_link_libraries(gv_example_${example} gv_sdk_host_stub)
  endforeach()
endif()

if(GV_SDK_TESTS)
  enable_testing()
  if(GV_SDK_VALIDATION)
    add_executable(gv_sdk_validation_test tests/sdk_validation_test.cpp)
    target_link_libraries(gv_sdk_validation_test gv_sdk_validation gv_sdk_version)
    add_test(NAME gv_sdk_validation_test COMMAND gv_sdk_validation_test)
  endif()
  if(GV_SDK_PACKAGE)
    add_executable(gv_gvpkg_reader_test tests/gvpkg_reader_test.cpp)
    target_link_libraries(gv_gvpkg_reader_test gv_sdk_package)
    add_test(NAME gv_gvpkg_reader_test COMMAND gv_gvpkg_reader_test)
  endif()
  if(GV_SDK_EXAMPLES AND GV_SDK_HEADERS)
    foreach(example quest_inventory checkpoint_timer interaction)
      add_test(NAME gv_example_${example} COMMAND gv_example_${example})
    endforeach()
  endif()
  find_program(GV_PYTHON3 python3)
  if(GV_PYTHON3)
    add_test(NAME gv_package_builder_test
      COMMAND ${GV_PYTHON3} -m unittest discover -s tests -p "test_*.py" -v
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME gv_check_modules
      COMMAND ${GV_PYTHON3} tools/check_modules.py
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  endif()
endif()

# ---- Install / package config (find_package(GameVerseSDK)) ------------------
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
if(GV_SDK_INSTALL_TARGETS)
  install(TARGETS ${GV_SDK_INSTALL_TARGETS} EXPORT GameVerseSDKTargets)
  install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  install(EXPORT GameVerseSDKTargets
          NAMESPACE gv::
          DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/GameVerseSDK)
  configure_package_config_file(cmake/GameVerseSDKConfig.cmake.in
      ${CMAKE_CURRENT_BINARY_DIR}/GameVerseSDKConfig.cmake
      INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/GameVerseSDK)
  write_basic_package_version_file(
      ${CMAKE_CURRENT_BINARY_DIR}/GameVerseSDKConfigVersion.cmake
      VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/GameVerseSDKConfig.cmake
                ${CMAKE_CURRENT_BINARY_DIR}/GameVerseSDKConfigVersion.cmake
          DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/GameVerseSDK)
endif()
install(PROGRAMS tools/gvpack.py tools/new_project.py
        DESTINATION ${CMAKE_INSTALL_BINDIR})
