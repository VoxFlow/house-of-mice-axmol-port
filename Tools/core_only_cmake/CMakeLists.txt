# Top-level wrapper for the gameplay core alone (hom_box2d, hom_core, hom_core_tests), which the app's
# CMakeLists otherwise adds as a subdirectory. Used by android_core_tests.ps1 (NDK).
cmake_minimum_required(VERSION 3.22...4.1)
project(hom_core_only CXX)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../Port/HouseOfMice/core core)
