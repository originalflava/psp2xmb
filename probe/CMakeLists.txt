cmake_minimum_required(VERSION 3.15)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "VitaSDK toolchain")
  else()
    message(FATAL_ERROR "Set VITASDK first.")
  endif()
endif()

project(xmbprobe LANGUAGES C)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

add_compile_options(-std=gnu11 -Wall -Wextra -O2 -fno-builtin)

add_executable(xmbprobe probe.c)
set_target_properties(xmbprobe PROPERTIES LINK_FLAGS "-nostdlib -Wl,-q")
target_link_libraries(xmbprobe
  taihen_stub
  SceLibKernel_stub
  SceIofilemgr_stub
  SceKernelThreadMgr_stub
  SceKernelModulemgr_stub
  gcc)
vita_create_self(xmbprobe.suprx xmbprobe CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/xmbprobe.yml" UNSAFE)
