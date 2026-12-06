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

function(xp_create_self out target yml)
  vita_create_self(${out} ${target} CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/${yml}" UNSAFE)
endfunction()

# --- kernel helper: ur0:tai/xmbprobe.skprx under *KERNEL ---
add_executable(xmbprobe_kernel kernel.c)
target_compile_definitions(xmbprobe_kernel PRIVATE __VITA_KERNEL__)
# No FPU/NEON in kernel code: one such instruction at boot crashes the Vita.
target_compile_options(xmbprobe_kernel PRIVATE -mgeneral-regs-only -fno-tree-vectorize)
set_target_properties(xmbprobe_kernel PROPERTIES LINK_FLAGS "-nostdlib -Wl,-q")
target_link_libraries(xmbprobe_kernel SceSysmemForDriver_stub gcc)
xp_create_self(xmbprobe.skprx xmbprobe_kernel xmbprobe_kernel.yml)
vita_create_stubs(xmbprobe_kernel_stubs xmbprobe_kernel "${CMAKE_CURRENT_SOURCE_DIR}/xmbprobe_kernel.yml" KERNEL)

# The stub's folder differs between VitaSDK versions: copy it to a fixed path.
set(XP_STUB "${CMAKE_BINARY_DIR}/xpstub/libXmbProbeKernel_stub.a")
add_custom_command(OUTPUT "${XP_STUB}"
  COMMAND sh -c "f=$(find . -name libXmbProbeKernel_stub.a -not -path './xpstub/*' | head -n 1); test -n \"$f\" && mkdir -p xpstub && cp \"$f\" xpstub/"
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
  DEPENDS xmbprobe_kernel_stubs
  VERBATIM)
add_custom_target(xmbprobe_kernel_stub_copy DEPENDS "${XP_STUB}")
add_dependencies(xmbprobe_kernel_stub_copy xmbprobe_kernel_stubs)

# --- probe: ur0:tai/xmbprobe.suprx under *main ---
add_executable(xmbprobe probe.c)
set_target_properties(xmbprobe PROPERTIES LINK_FLAGS "-nostdlib -Wl,-q")
add_dependencies(xmbprobe xmbprobe_kernel_stub_copy)
# Strong import: without xmbprobe.skprx loaded, the probe refuses to load
# instead of running without safe reads.
target_link_libraries(xmbprobe
  "${XP_STUB}"
  taihen_stub
  SceLibKernel_stub
  SceIofilemgr_stub
  SceKernelThreadMgr_stub
  SceKernelModulemgr_stub
  gcc)
xp_create_self(xmbprobe.suprx xmbprobe xmbprobe.yml)
