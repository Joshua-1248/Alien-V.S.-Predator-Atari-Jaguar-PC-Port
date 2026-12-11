# Standalone platform presentation test. Does not build or require the game/ROM.
cmake_minimum_required(VERSION 3.18)
project(avp_gl_native_smoke_r721 LANGUAGES C CXX)
enable_testing()
if(APPLE)
  enable_language(OBJC)
  add_executable(avp_gl_native_smoke ../test_pc_gl_cocoa_r721.m)
  find_library(COCOA_FRAMEWORK Cocoa REQUIRED)
  find_library(OPENGL_FRAMEWORK OpenGL REQUIRED)
  target_link_libraries(avp_gl_native_smoke PRIVATE ${COCOA_FRAMEWORK} ${OPENGL_FRAMEWORK} ${CMAKE_DL_LIBS})
  target_compile_options(avp_gl_native_smoke PRIVATE -fno-objc-arc -Wno-deprecated-declarations)
  set_target_properties(avp_gl_native_smoke PROPERTIES OBJC_STANDARD 11 OBJC_EXTENSIONS ON)
elseif(WIN32)
  if(NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    message(FATAL_ERROR "Use MinGW-w64 GCC or Clang with a Windows SDK; GNU typeof is used by the renderer")
  endif()
  add_executable(avp_gl_native_smoke ../test_pc_gl_wgl_r721.c)
  target_include_directories(avp_gl_native_smoke PRIVATE ../../include)
  target_link_libraries(avp_gl_native_smoke PRIVATE user32 gdi32)
else()
  find_package(X11 REQUIRED)
  add_executable(avp_gl_native_smoke ../test_pc_gl_present_r702.c)
  target_include_directories(avp_gl_native_smoke PRIVATE ${X11_INCLUDE_DIR})
  target_link_libraries(avp_gl_native_smoke PRIVATE ${X11_LIBRARIES} ${CMAKE_DL_LIBS})
endif()
set_target_properties(avp_gl_native_smoke PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
# Tests must retain assertions even in a Release build.
target_compile_options(avp_gl_native_smoke PRIVATE -UNDEBUG)
add_test(NAME avp_gl_native_smoke COMMAND avp_gl_native_smoke)
set_tests_properties(avp_gl_native_smoke PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 30)

# R722: same source-world fixture and shader on all native platforms.
set(AVP_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(WORLD_TEST "${AVP_ROOT}/new/pc_host/tests/test_pc_gl_world_r704.c")
if(APPLE)
  set(WORLD_TEST "${AVP_ROOT}/new/pc_host/tests/test_pc_gl_world_cocoa_r722.m")
endif()
add_executable(avp_gl_native_world "${WORLD_TEST}"
  "${AVP_ROOT}/new/pc_host/src/pc_vignette.c"
  "${AVP_ROOT}/new/pc_host/src/pc_vr_preview.c"
  "${AVP_ROOT}/new/pc_host/src/pc_hybrid_overlay.c"
  "${AVP_ROOT}/new/pc_host/src/pc_vulkan_layered_frame.c"
  "${AVP_ROOT}/new/pc_host/src/pc_vulkan_flat_projection.c"
  "${AVP_ROOT}/new/pc_host/src/pc_vulkan_wall_layers.c"
  "${AVP_ROOT}/new/jaguar/avp_gpu/world_scene_packet.c"
  "${AVP_ROOT}/new/jaguar/avp_gpu/world_texture_transfer.c"
  "${AVP_ROOT}/new/jaguar/avp_gpu/texture_filter.c"
  "${AVP_ROOT}/new/jaguar/avp_gpu/maze2_column.c"
  "${AVP_ROOT}/new/jaguar/hw/cry.c"
  "${AVP_ROOT}/new/jaguar/avp_gpu/projection.cpp")
set_target_properties(avp_gl_native_world PROPERTIES C_STANDARD 11 C_EXTENSIONS ON CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_include_directories(avp_gl_native_world PRIVATE "${AVP_ROOT}/include")
target_compile_options(avp_gl_native_world PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
if(APPLE)
  set_target_properties(avp_gl_native_world PROPERTIES OBJC_STANDARD 11 OBJC_EXTENSIONS ON)
  target_compile_options(avp_gl_native_world PRIVATE "$<$<COMPILE_LANGUAGE:OBJC>:-fno-objc-arc;-Wno-deprecated-declarations>")
  target_link_libraries(avp_gl_native_world PRIVATE ${COCOA_FRAMEWORK} ${OPENGL_FRAMEWORK} ${CMAKE_DL_LIBS})
  target_link_options(avp_gl_native_world PRIVATE -Wl,-dead_strip)
elseif(WIN32)
  target_link_libraries(avp_gl_native_world PRIVATE user32 gdi32)
  target_link_options(avp_gl_native_world PRIVATE -Wl,--gc-sections)
else()
  find_package(Threads REQUIRED)
  target_include_directories(avp_gl_native_world PRIVATE ${X11_INCLUDE_DIR})
  target_link_libraries(avp_gl_native_world PRIVATE ${X11_LIBRARIES} ${CMAKE_DL_LIBS} m Threads::Threads)
  target_link_options(avp_gl_native_world PRIVATE -Wl,--gc-sections)
endif()
add_test(NAME avp_gl_native_world COMMAND avp_gl_native_world)
set_tests_properties(avp_gl_native_world PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 90)

# R724: exercise the actual Win32 frontend resize event translation.
if(WIN32)
  add_executable(avp_win32_dpi_host ../test_pc_win32_dpi_r724.c
    ../../src/pc_win32_xlib_compat.c ../../src/pc_win32_keymap.c)
  target_include_directories(avp_win32_dpi_host PRIVATE ../../include)
  target_compile_options(avp_win32_dpi_host PRIVATE -UNDEBUG)
  target_link_libraries(avp_win32_dpi_host PRIVATE user32 gdi32)
  set_target_properties(avp_win32_dpi_host PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
  add_test(NAME avp_win32_dpi_host COMMAND avp_win32_dpi_host)
  set_tests_properties(avp_win32_dpi_host PROPERTIES TIMEOUT 30 ENVIRONMENT "AVP_WIN32_PER_MONITOR_DPI=1")
  set_tests_properties(avp_gl_native_smoke avp_gl_native_world PROPERTIES ENVIRONMENT "AVP_WIN32_PER_MONITOR_DPI=1")
endif()

# R782 CPU reference/fallback policy, no display or ROM needed.
add_executable(avp_gl_reference_policy_r782 ../test_pc_gl_reference_policy_r782.c)
target_compile_options(avp_gl_reference_policy_r782 PRIVATE -UNDEBUG)
set_target_properties(avp_gl_reference_policy_r782 PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
add_test(NAME avp_gl_reference_policy_r782 COMMAND avp_gl_reference_policy_r782)

# R791: real GPU wall-span rasterization using the existing compact column wire.
if(UNIX AND NOT APPLE)
  target_sources(avp_gl_native_world PRIVATE "${AVP_ROOT}/new/jaguar/avp_gpu/thermal_vision.c")
  add_executable(avp_gl_wall_spans_r791 ../test_pc_gl_wall_r703.c
    "${AVP_ROOT}/new/pc_host/src/pc_vulkan_wall_projection.c"
    "${AVP_ROOT}/new/pc_host/src/pc_vulkan_wall_pixel_oracle.c")
  target_include_directories(avp_gl_wall_spans_r791 PRIVATE "${AVP_ROOT}/include" ${X11_INCLUDE_DIR})
  target_compile_options(avp_gl_wall_spans_r791 PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
  target_link_options(avp_gl_wall_spans_r791 PRIVATE -Wl,--gc-sections)
  target_link_libraries(avp_gl_wall_spans_r791 PRIVATE ${X11_LIBRARIES} ${CMAKE_DL_LIBS} m)
  set_target_properties(avp_gl_wall_spans_r791 PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
  add_test(NAME avp_gl_wall_spans_r791 COMMAND avp_gl_wall_spans_r791)
  set_tests_properties(avp_gl_wall_spans_r791 PROPERTIES TIMEOUT 60)
endif()

# R801: real compute replay of the reconstructed Jaguar VIEW3D Blitter
# command stream. Requires OpenGL 4.3; synthetic test needs no ROM.
if(UNIX AND NOT APPLE)
  add_executable(avp_gl_jag_blitter_r801 ../test_pc_gl_jag_blitter_r801.c
    "${AVP_ROOT}/new/jaguar/avp_gpu/view3d.c"
    "${AVP_ROOT}/new/jaguar/hw/blitter_trm.c"
    "${AVP_ROOT}/new/jaguar/hw/cry.c"
    "${AVP_ROOT}/new/jaguar/hw/jrisc.c")
  target_include_directories(avp_gl_jag_blitter_r801 PRIVATE "${AVP_ROOT}/include" ${X11_INCLUDE_DIR})
  target_compile_options(avp_gl_jag_blitter_r801 PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
  target_link_options(avp_gl_jag_blitter_r801 PRIVATE -Wl,--gc-sections)
  target_link_libraries(avp_gl_jag_blitter_r801 PRIVATE ${X11_LIBRARIES} ${CMAKE_DL_LIBS})
  set_target_properties(avp_gl_jag_blitter_r801 PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
  add_test(NAME avp_gl_jag_blitter_r801 COMMAND avp_gl_jag_blitter_r801)
  set_tests_properties(avp_gl_jag_blitter_r801 PROPERTIES TIMEOUT 90 SKIP_RETURN_CODE 77)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_executable(avp_gl_menu_r807 ../test_pc_gl_menu_r807.c)
  target_link_libraries(avp_gl_menu_r807 PRIVATE ${X11_LIBRARIES} ${CMAKE_DL_LIBS})
  target_compile_options(avp_gl_menu_r807 PRIVATE -UNDEBUG)
  set_target_properties(avp_gl_menu_r807 PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
  add_test(NAME avp_gl_menu_r807 COMMAND avp_gl_menu_r807)
  set_tests_properties(avp_gl_menu_r807 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 30)
endif()
