cmake_minimum_required(VERSION 3.24)
project(CarryAll VERSION 0.3.3 LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "CarryAll requires a Windows x64 compiler and the separately obtained VISE SDK. For Linux mock tests see tests/run-mock.sh.")
endif()

set(CARRYALL_SDK_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/sdk/VISE-Offline-Luau-0.1.0-windows-x64"
    CACHE PATH "Root of the extracted VISE Developer SDK")
if(NOT EXISTS "${CARRYALL_SDK_DIR}/include/vise.h")
    message(FATAL_ERROR "Missing VISE SDK include/vise.h. Extract the SDK or pass -DCARRYALL_SDK_DIR=<sdk root>.")
endif()

set(CARRYALL_SNAPSHOTS "${CMAKE_CURRENT_SOURCE_DIR}/snapshots" CACHE PATH
    "Directory for optional inventory diagnostics")
file(TO_CMAKE_PATH "${CARRYALL_SNAPSHOTS}" CARRYALL_SNAPSHOTS_NORMALIZED)

# The plugin uses the VISE C ABI function table (minimum ABI 1.1).
# XInput is dynamically loaded from Windows' system directory.
add_library(CarryAll MODULE src/CarryAll.cpp)
target_include_directories(CarryAll PRIVATE "${CARRYALL_SDK_DIR}/include")
target_compile_features(CarryAll PRIVATE cxx_std_20)
target_compile_definitions(CarryAll PRIVATE
    WIN32_LEAN_AND_MEAN NOMINMAX
    "CARRYALL_SNAPSHOT_DIR=\"${CARRYALL_SNAPSHOTS_NORMALIZED}\"")
target_link_libraries(CarryAll PRIVATE user32)
set_target_properties(CarryAll PROPERTIES
    PREFIX ""
    OUTPUT_NAME "CarryAll"
    SUFFIX ".asi"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")
