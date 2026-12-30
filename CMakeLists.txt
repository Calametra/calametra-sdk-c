# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.16)
project(calametra_sdk_c LANGUAGES C)

add_library(calametra_guest INTERFACE)
add_library(calametra::guest ALIAS calametra_guest)

target_include_directories(calametra_guest
  INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

option(CALAMETRA_SDK_LOCAL_STUB "Enable deterministic local host stub outside Calametra VMX" OFF)
if(CALAMETRA_SDK_LOCAL_STUB)
  target_compile_definitions(calametra_guest INTERFACE CALAMETRA_SDK_LOCAL_STUB=1)
endif()

option(CALAMETRA_SDK_NO_IRQ_MASK "Disable ARM/RV32 IRQ masking around MCU MMIO sequences" OFF)
if(CALAMETRA_SDK_NO_IRQ_MASK)
  target_compile_definitions(calametra_guest INTERFACE CALAMETRA_SDK_NO_IRQ_MASK=1)
endif()
