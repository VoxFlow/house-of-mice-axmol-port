# House of Mice gameplay core.
# - hom_box2d: Box2D 2.1.2 as cocos2d-iphone 1.0.0 bundled it, plus the proven differences of the game's
#   own copy (third_party/Box2D_2_1_2/HOM_DEVIATIONS.md),
#   its sinf/cosf/atan2f go through hom_math via a forced include (COMPAT_DEBT P4).
# - hom_core: engine-independent game logic (no Axmol), so it runs headless against the oracle.
# - hom_core_tests: unit tests (Apple random reference values, float contraction probe, libm golden values, type table).

set(HOM_BOX2D_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/Box2D_2_1_2)
file(GLOB_RECURSE HOM_BOX2D_SOURCES CONFIGURE_DEPENDS ${HOM_BOX2D_DIR}/Box2D/*.cpp)

# Float policy for every gameplay target: IEEE single precision, no fused multiply-add,
# no fast-math. The original ARMv7 VFP code is unfused; contraction would change results.
function(hom_float_policy target)
  if(MSVC AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    # clang-cl: SSE scalar math, one rounding per operation; contraction off explicitly.
    target_compile_options(${target} PRIVATE /fp:precise /clang:-ffp-contract=off /clang:-fno-fast-math)
  elseif(MSVC)
    # MSVC 2022 does not contract under /fp:precise unless /fp:contract is given. Windows builds are x64: MSVC's x86 code
    # uses the x87 unit and keeps a*b+c in extended precision, which the float probe in hom_core_tests catches.
    target_compile_options(${target} PRIVATE /fp:precise)
  else()
    target_compile_options(${target} PRIVATE -ffp-contract=off -fno-fast-math)
  endif()
endfunction()

add_library(hom_box2d STATIC ${HOM_BOX2D_SOURCES})
target_include_directories(hom_box2d PUBLIC ${HOM_BOX2D_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
  target_compile_options(hom_box2d PRIVATE /FI${CMAKE_CURRENT_SOURCE_DIR}/include/hom/box2d_prefix.h /W1)
else()
  target_compile_options(hom_box2d PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/include/hom/box2d_prefix.h -w)
endif()
hom_float_policy(hom_box2d)

file(GLOB HOM_CORE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(hom_core STATIC ${HOM_CORE_SOURCES})
target_include_directories(hom_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hom_core PUBLIC hom_box2d)
target_compile_features(hom_core PUBLIC cxx_std_17)
hom_float_policy(hom_core)

add_executable(hom_core_tests ${CMAKE_CURRENT_SOURCE_DIR}/tests/hom_core_tests.cpp)
target_link_libraries(hom_core_tests PRIVATE hom_core)
hom_float_policy(hom_core_tests)

