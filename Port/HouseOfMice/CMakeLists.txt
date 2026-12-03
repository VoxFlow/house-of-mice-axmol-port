# /****************************************************************************
# Copyright (c) 2013-2014 cocos2d-x.org
# Copyright (c) 2019-present Axmol Engine contributors (see AUTHORS.md).
#
# https://axmol.dev/
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:

# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.

# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
# ****************************************************************************/

cmake_minimum_required(VERSION 3.22...4.1)

set(APP_NAME HouseOfMice)

project(${APP_NAME})

if(XCODE)
  set(CMAKE_XCODE_GENERATE_TOP_LEVEL_PROJECT_ONLY TRUE)
endif()

set(_is_axmol_embed FALSE)
set(_AX_USE_PREBUILT FALSE)

set(CMAKE_MODULE_PATH
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules
)

# Lean engine on every platform (ARCHITECTURE_DECISION): no Axmol physics (its Box2D 2.4 would clash with the
# game's Box2D 2.1.2 in third_party), no 3D, scripting or editor extensions, no HTTP or websocket clients (the
# game has none; curl stays: Axmol's core always builds its curl Downloader). Cache defaults, so a command line
# -D still wins; they used to be passed only on the Windows configure line.
foreach(_ax_off AX_ENABLE_PHYSICS AX_ENABLE_3D AX_ENABLE_CONSOLE AX_ENABLE_EXT_ASSETMANAGER AX_ENABLE_EXT_COCOSTUDIO
        AX_ENABLE_EXT_DRAGONBONES AX_ENABLE_EXT_EFFEKSEER AX_ENABLE_EXT_FAIRYGUI AX_ENABLE_EXT_GUI AX_ENABLE_EXT_IMGUI
        AX_ENABLE_EXT_JSONDEFAULT AX_ENABLE_EXT_LIVE2D AX_ENABLE_EXT_LUA AX_ENABLE_EXT_SPINE
        AX_ENABLE_HTTP AX_ENABLE_WEBSOCKET)
  set(${_ax_off} OFF CACHE BOOL "House of Mice lean engine")
endforeach()

# No build-machine paths in the binaries: __FILE__ (Axmol's Android logging) would store the folder the repository was
# cloned to. Clang and GCC map the source roots to neutral names; MSVC builds keep no __FILE__ path in the Release exe.
if(NOT MSVC)
  get_filename_component(_hom_repo "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
  add_compile_options("-ffile-prefix-map=${_hom_repo}/=")
  if(DEFINED ENV{AX_ROOT})
    file(TO_CMAKE_PATH "$ENV{AX_ROOT}" _hom_ax)
    add_compile_options("-ffile-prefix-map=${_hom_ax}/=axmol/")
  endif()
endif()

# NOTE: The order of the cmake module "include(AXGame...)" statements matters
include(AXGameEngineOptions)
include(AXGameEngineSetup)

# cocos2d 1.0's CCMoveTo/CCMoveBy/CCJumpBy are absolute (-[CCMoveTo update:] 0x4fbd4 sets startPosition + delta * t);
# Axmol's default 'stackable' versions add the node's movement since the last update, so two moves on one node (a
# second swipe during a menu snap) left the page off its slot (audit 2026-11-30). PUBLIC: the game sees the same value.
if(TARGET axmol)
  target_compile_definitions(axmol PUBLIC AX_ENABLE_STACKABLE_ACTIONS=0)
endif()

# The common cross-platforms source files and header files
file(GLOB_RECURSE GAME_HEADER
  Source/*.h Source/*.hpp
)

file(GLOB_RECURSE GAME_SOURCE
  Source/*.cpp Source/*.c
)

set(GAME_INC_DIRS
  "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

set(content_folder
  "${CMAKE_CURRENT_SOURCE_DIR}/Content"
)

if(APPLE)
  ax_mark_multi_resources(common_content_files RES_TO "Resources" FOLDERS ${content_folder})
elseif(WINDOWS)
  ax_mark_multi_resources(common_content_files RES_TO "Content" FOLDERS ${content_folder})
endif()

include(AXGameSourceSetup)

# mark app complie info and libs info
set(APP_SOURCES
  ${GAME_HEADER}
  ${GAME_SOURCE}
)

if(LINUX OR MACOSX OR WINDOWS)
  option(_AX_TESTS "Enable doctest" OFF)
endif()

if(_AX_TESTS)
  set(TEST_TARGET_NAME "${APP_NAME}_test")

  file(GLOB_RECURSE TEST_HEADER CONFIGURE_DEPENDS
    Tests/*.h Tests/*.hpp
  )
  list(APPEND TEST_HEADER ${GAME_HEADER})

  file(GLOB_RECURSE TEST_SOURCE CONFIGURE_DEPENDS
    Tests/*.cpp Tests/*.c
  )
  list(APPEND TEST_SOURCE ${GAME_SOURCE})

  set(TEST_TARGET_SOURCES
    ${APP_SOURCES}
    ${TEST_HEADER}
    ${TEST_SOURCE}
  )

 set(TEST_INC_DIRS
   "${CMAKE_CURRENT_SOURCE_DIR}/Tests"
   "${CMAKE_CURRENT_SOURCE_DIR}/Source"
 )
endif()

include(AXGameTargetSetup)

# The original's icon when Tools/prepare_icons.py has made it (git-ignored game file); else Axmol's template icon
if(WINDOWS AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/icons/win32/game.ico)
  set_property(SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/proj.win32/game.rc APPEND PROPERTY COMPILE_DEFINITIONS HOM_ICON)
endif()

# mark app resources, resource will be copy auto after mark
ax_setup_app_config(${APP_NAME})

if(_AX_TESTS)
  ax_setup_app_config(${TEST_TARGET_NAME} CONSOLE)
endif()

# Add any libraries you need to link to the project after this point
# House of Mice gameplay core (pure C++, Box2D 2.1.2).
  add_subdirectory(core)
target_link_libraries(${APP_NAME} hom_core)

# Release on Windows ships without symbols but writes a PDB next to the exe for crash stacks (kept private, not
# packaged). /PDBALTPATH stores only the file name in the exe, not the build folder (no user path in what ships).
# /Zi and /DEBUG do not change the generated code; /OPT:REF,ICF keep Release's size (/DEBUG would turn them off).
if(MSVC)
  target_compile_options(${APP_NAME} PRIVATE $<$<CONFIG:Release>:/Zi>)
    foreach(_t hom_core hom_box2d)
      target_compile_options(${_t} PRIVATE $<$<CONFIG:Release>:/Zi>)
    endforeach()
  target_link_options(${APP_NAME} PRIVATE $<$<CONFIG:Release>:/DEBUG /OPT:REF /OPT:ICF /PDBALTPATH:%_PDB%>)
endif()

# Default Platform-specific setup
include(AXGamePlatformSetup)

# Make sure the AXGameFinalSetup is included at the end of this file
include(AXGameFinalSetup)
