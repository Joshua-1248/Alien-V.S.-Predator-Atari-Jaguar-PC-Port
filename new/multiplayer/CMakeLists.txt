set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_library(avp_local_multiplayer STATIC local_mp.c local_mp_input.c local_mp_mice.c local_mp_compositor.c local_mp_worlds.c local_mp_retail_maps.c local_mp_collision.c local_mp_move_guard.c local_mp_doors_native.c local_mp_player_native.c local_mp_weapon_native.c local_mp_actor_native.c local_mp_amp_native.c local_mp_amp_targets.c local_mp_native_context.c local_mp_native_input.c local_mp_commands.c local_mp_respawn_policy.c local_mp_life.c local_mp_deathmatch.c local_mp_dm_loot.c local_mp_corpses.c local_mp_transition.c local_mp_chamber.c local_mp_native_backend.c local_mp_gamepads.c local_mp_bot.c local_mp_bot_levels.c local_mp_walktest.c)
target_compile_definitions(avp_local_multiplayer PRIVATE AVP_LOCAL_MULTIPLAYER=1 AVP_LOCAL_MULTIPLAYER_AUDIO_BRIDGE=1)
target_include_directories(avp_local_multiplayer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(avp_local_multiplayer PRIVATE -Wall -Wextra -Werror)
endif()
add_executable(test_local_multiplayer_setup tests/test_local_mp_setup.c)
target_link_libraries(test_local_multiplayer_setup PRIVATE avp_local_multiplayer)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_multiplayer_setup PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(test_local_mp_spy_entity_history tests/test_local_mp_spy_entity_history.c)
target_include_directories(test_local_mp_spy_entity_history PRIVATE
  ${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR})
if(AVP_STRICT)
  target_compile_options(test_local_mp_spy_entity_history PRIVATE -Wall -Wextra -Werror -UNDEBUG)
endif()

add_executable(test_local_mp_spycam tests/test_local_mp_spycam.c)
target_link_libraries(test_local_mp_spycam PRIVATE avp_local_multiplayer)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_spycam PRIVATE -Wall -Wextra -Werror -UNDEBUG)
endif()

add_executable(test_local_multiplayer_input tests/test_local_mp_input.c)
target_link_libraries(test_local_multiplayer_input PRIVATE avp_local_multiplayer)
target_include_directories(test_local_multiplayer_input PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_multiplayer_input PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(test_local_mp_gamepads tests/test_local_mp_gamepads.c)
target_link_libraries(test_local_mp_gamepads PRIVATE avp_local_multiplayer)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_gamepads PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(test_local_mp_commands tests/test_local_mp_commands.c)
target_link_libraries(test_local_mp_commands PRIVATE avp_local_multiplayer)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_commands PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(test_local_multiplayer_compositor tests/test_local_mp_compositor.c)
target_link_libraries(test_local_multiplayer_compositor PRIVATE avp_local_multiplayer)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_multiplayer_compositor PRIVATE -Wall -Wextra -Werror)
endif()

# Host-only RE31 compositor equivalence to R2's exact division-based
# nearest-neighbor sampling, including all split layouts and terminal overlay.
add_executable(test_local_mp_compositor_exact tests/test_local_mp_compositor_exact.c)
target_link_libraries(test_local_mp_compositor_exact PRIVATE avp_local_multiplayer)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_compositor_exact PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(test_local_mp_chamber tests/test_local_mp_chamber.c)
target_link_libraries(test_local_mp_chamber PRIVATE avp_local_multiplayer)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_chamber PRIVATE -Wall -Wextra -Werror)
endif()
add_executable(test_local_multiplayer_worlds tests/test_local_mp_worlds.c)
target_link_libraries(test_local_multiplayer_worlds PRIVATE avp_local_multiplayer)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_multiplayer_worlds PRIVATE -Wall -Wextra -Werror)
endif()

# Host-level smoke: physically present one combined frame in ONE X11 window.
# Test renders distinct synthetic full frames solely to check the presentation
# contract; no simulated co-op gameplay, second windows or child processes.
# The production pc_video_x11.c presentation path is shared with Win32's
# existing Xlib compatibility shim, and has no OS-conditional MP algorithm.
if(UNIX AND NOT APPLE AND TARGET X11::X11)
  add_executable(test_local_mp_one_window_x11 tests/test_local_mp_one_window_x11.c)
  target_link_libraries(test_local_mp_one_window_x11 PRIVATE avp_local_multiplayer X11::X11)
  if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test_local_mp_one_window_x11 PRIVATE -Wall -Wextra -Werror)
  endif()
  # R15: exercise the real F12 video menu and the renderer's route choice.
  # The menu must be composed offscreen at all 21 presentation rates (not
  # just those above 60 Hz); no retail ROM or physical display is needed.
  if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_executable(test_pc_f12_atomic_route
      ${PROJECT_SOURCE_DIR}/tests/test_pc_show_fps_menu.c
      ${PROJECT_SOURCE_DIR}/new/pc_host/src/pc_vignette.c
      ${PROJECT_SOURCE_DIR}/new/pc_host/src/pc_original_cheat_input.c
      ${PROJECT_SOURCE_DIR}/new/jaguar/avp_gpu/automap.c
      ${PROJECT_SOURCE_DIR}/new/jaguar/avp_gpu/state.c
      ${PROJECT_SOURCE_DIR}/new/map_maker/map_maker.c
      ${PROJECT_SOURCE_DIR}/new/map_maker/map_maker_scripts.c
      ${PROJECT_SOURCE_DIR}/new/map_maker/map_maker_objects.c
      # RE47 R342: the source-inclusion F12 test uses the host's current
      # texture-filter and Vulkan GPU-selection helpers.
      ${PROJECT_SOURCE_DIR}/new/jaguar/avp_gpu/texture_filter.c
      ${PROJECT_SOURCE_DIR}/new/pc_host/src/pc_vulkan_probe.c)
    target_include_directories(test_pc_f12_atomic_route PRIVATE
      ${PROJECT_SOURCE_DIR}/include
      ${PROJECT_SOURCE_DIR}/new/multiplayer
      ${PROJECT_SOURCE_DIR}/new/game_micro_optimization
      ${PROJECT_SOURCE_DIR}/new/map_maker)
    target_compile_definitions(test_pc_f12_atomic_route PRIVATE
      _POSIX_C_SOURCE=200809L AVP_LOCAL_MULTIPLAYER=1 AVP_LOCAL_MULTIPLAYER_AUDIO_BRIDGE=1)
    target_compile_options(test_pc_f12_atomic_route PRIVATE
      -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
    target_link_options(test_pc_f12_atomic_route PRIVATE -Wl,--gc-sections)
    target_link_libraries(test_pc_f12_atomic_route PRIVATE X11::X11 m ${CMAKE_DL_LIBS})
    add_test(NAME pc_f12_atomic_route COMMAND test_pc_f12_atomic_route)
  endif()
  # R12: real X11 XShm parity for the deathmatch banner on direct/window
  # versus the R11 full back-pixmap presentation, with FPS text overlap.
  add_executable(test_pc_dm_status_direct_x11 tests/test_pc_dm_status_direct_x11.c)
  target_link_libraries(test_pc_dm_status_direct_x11 PRIVATE X11::X11)
  if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test_pc_dm_status_direct_x11 PRIVATE -Wall -Wextra -Werror)
  endif()
endif()

# Independent real retail-maze copies and campaign persistence; no engine globals.
add_executable(test_local_mp_retail_maps tests/test_local_mp_retail_maps.c)
target_link_libraries(test_local_mp_retail_maps PRIVATE avp_local_multiplayer)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_retail_maps PRIVATE -Wall -Wextra -Werror)
endif()

# Optional original-ROM resource audit, never distributes the user-owned ROM.
# Retails's decoder lives in the existing game; function-section GC removes
# unrelated ROM-to-game bindings to avoid pulling in the global game engine.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_retail_rom
    tests/test_local_mp_retail_rom.c
    ${PROJECT_SOURCE_DIR}/new/jaguar/avp_resources/retail_resources.c
    ${PROJECT_SOURCE_DIR}/src/game/collision.c
    ${PROJECT_SOURCE_DIR}/src/game/doors.c
    ${PROJECT_SOURCE_DIR}/src/game/levels.c)
  target_include_directories(test_local_mp_retail_rom PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_local_mp_retail_rom PRIVATE avp_local_multiplayer ZLIB::ZLIB)
  target_compile_options(test_local_mp_retail_rom PRIVATE -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_retail_rom PRIVATE -Wl,--gc-sections)
endif()

# Original COLLIDE.S runtime parity in a single process/window: exercise the
# unmodified reconstructed collision.c and InitDoors() against scoped retail
# maps. GC removes unrelated game modules from this small test executable.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_collision_original
    tests/test_local_mp_collision_original.c
    ${PROJECT_SOURCE_DIR}/src/game/collision.c
    ${PROJECT_SOURCE_DIR}/src/game/doors.c)
  target_include_directories(test_local_mp_collision_original PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_local_mp_collision_original PRIVATE avp_local_multiplayer m)
  target_compile_options(test_local_mp_collision_original PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_collision_original PRIVATE -Wl,--gc-sections)
endif()

# The door-machine snapshot extension is an optional, isolated include at the
# tail of doors.c. Match that flag in the small original-engine integration test.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_doors_native
    tests/test_local_mp_doors_native.c
    ${PROJECT_SOURCE_DIR}/src/game/doors.c)
  target_include_directories(test_local_mp_doors_native PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_local_mp_doors_native PRIVATE avp_local_multiplayer)
  target_compile_definitions(test_local_mp_doors_native PRIVATE AVP_LOCAL_MULTIPLAYER_DOOR_BRIDGE=1)
  target_compile_options(test_local_mp_doors_native PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_doors_native PRIVATE -Wl,--gc-sections)
endif()

# Original PLAYER.S runtime-state capture. Test links the real player.c and
# exercises real original movement and RNG routines; never a substitute model.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_player_native
    tests/test_local_mp_player_native.c
    ${PROJECT_SOURCE_DIR}/src/game/player.c)
  target_include_directories(test_local_mp_player_native PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_local_mp_player_native PRIVATE avp_local_multiplayer m)
  target_compile_definitions(test_local_mp_player_native PRIVATE AVP_LOCAL_MULTIPLAYER_PLAYER_BRIDGE=1)
  target_compile_options(test_local_mp_player_native PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_player_native PRIVATE -Wl,--gc-sections)
endif()

# Original MAZESCRN.S first-person script machine and WEAPONS.S Predator
# private unlock state, with unused engine sections GC'd from the focused test.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_weapon_native
    tests/test_local_mp_weapon_native.c
    ${PROJECT_SOURCE_DIR}/src/game/mazescrn.c
    ${PROJECT_SOURCE_DIR}/src/game/weapons.c)
  target_include_directories(test_local_mp_weapon_native PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_local_mp_weapon_native PRIVATE avp_local_multiplayer m)
  target_compile_definitions(test_local_mp_weapon_native PRIVATE AVP_LOCAL_MULTIPLAYER_WEAPON_BRIDGE=1)
  target_compile_options(test_local_mp_weapon_native PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_weapon_native PRIVATE -Wl,--gc-sections)
  add_test(NAME test_local_mp_weapon_native COMMAND test_local_mp_weapon_native)
endif()

# Native combined actor transaction. All three original C units run in the
# same executable; outputs/physics *unused* by this focused test are link stubs.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_actor_native
    tests/test_local_mp_actor_native.c
    ${PROJECT_SOURCE_DIR}/src/game/player.c
    ${PROJECT_SOURCE_DIR}/src/game/mazescrn.c
    ${PROJECT_SOURCE_DIR}/src/game/weapons.c
    ${PROJECT_SOURCE_DIR}/src/game/hud_message.c
    ${PROJECT_SOURCE_DIR}/src/game/hud.c)
  target_include_directories(test_local_mp_actor_native PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_local_mp_actor_native PRIVATE avp_local_multiplayer m)
  target_compile_definitions(test_local_mp_actor_native PRIVATE
    AVP_LOCAL_MULTIPLAYER_PLAYER_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_WEAPON_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_HUDMSG_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_HUDVIEW_BRIDGE=1)
  target_compile_options(test_local_mp_actor_native PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_actor_native PRIVATE -Wl,--gc-sections)
endif()

# Original AMP.S allocator, grids, persistent placement, NPC records and private
# per-world counters. Focused test links the original amp.c only.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_amp_native
    tests/test_local_mp_amp_native.c
    tests/test_amp_link_stubs_r253.c
    ${PROJECT_SOURCE_DIR}/src/game/amp.c)
  target_include_directories(test_local_mp_amp_native PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_local_mp_amp_native PRIVATE avp_local_multiplayer)
  target_compile_definitions(test_local_mp_amp_native PRIVATE AVP_LOCAL_MULTIPLAYER_AMP_BRIDGE=1)
  target_compile_options(test_local_mp_amp_native PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_amp_native PRIVATE -Wl,--gc-sections)
  # R13: exercise the same original AMP allocator capture/restore pipeline
  # with the optional read-only bitmap validator wired in, and then removed.
  add_executable(test_game_micro_amp_scope
    tests/test_local_mp_amp_native.c
    tests/test_amp_link_stubs_r253.c
    ${PROJECT_SOURCE_DIR}/src/game/amp.c
    ${PROJECT_SOURCE_DIR}/new/game_micro_optimization/amp_free_list.c)
  target_include_directories(test_game_micro_amp_scope PRIVATE
    ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/game_micro_optimization)
  target_link_libraries(test_game_micro_amp_scope PRIVATE avp_local_multiplayer)
  target_compile_definitions(test_game_micro_amp_scope PRIVATE
    AVP_LOCAL_MULTIPLAYER_AMP_BRIDGE=1 AVP_TEST_FAST_AMP_VALIDATOR=1)
  target_compile_options(test_game_micro_amp_scope PRIVATE
    -O2 -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_game_micro_amp_scope PRIVATE -Wl,--gc-sections)
  # R14: benchmark actual original AMP capture with R13 bitmap validation
  # and new opt-in direct destination capture, on the same live state.
  add_executable(bench_game_micro_amp_capture
    ${PROJECT_SOURCE_DIR}/new/game_micro_optimization/tests/bench_amp_capture.c
    tests/test_amp_link_stubs_r253.c
    ${PROJECT_SOURCE_DIR}/src/game/amp.c
    ${PROJECT_SOURCE_DIR}/new/game_micro_optimization/amp_free_list.c)
  target_include_directories(bench_game_micro_amp_capture PRIVATE
    ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/multiplayer
    ${PROJECT_SOURCE_DIR}/new/game_micro_optimization)
  target_link_libraries(bench_game_micro_amp_capture PRIVATE avp_local_multiplayer)
  target_compile_definitions(bench_game_micro_amp_capture PRIVATE
    AVP_LOCAL_MULTIPLAYER_AMP_BRIDGE=1)
  target_compile_options(bench_game_micro_amp_capture PRIVATE
    -O3 -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(bench_game_micro_amp_capture PRIVATE -Wl,--gc-sections)


endif()

# RE26: integrated original-game scope transaction: original weapon/player,
# AMP allocator, doors and collision on two genuinely separate level maps.
# Link-only stubs cover ONLY unrelated hardware/audio output, not mechanics.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_native_context
    tests/test_local_mp_native_context.c
    ${PROJECT_SOURCE_DIR}/src/game/player.c
    ${PROJECT_SOURCE_DIR}/src/game/mazescrn.c
    ${PROJECT_SOURCE_DIR}/src/game/weapons.c
    ${PROJECT_SOURCE_DIR}/src/game/amp.c
    ${PROJECT_SOURCE_DIR}/src/game/doors.c
    ${PROJECT_SOURCE_DIR}/src/game/collision.c
    ${PROJECT_SOURCE_DIR}/src/game/hud_message.c
    ${PROJECT_SOURCE_DIR}/src/game/hud.c)
  target_include_directories(test_local_mp_native_context PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_local_mp_native_context PRIVATE avp_local_multiplayer m)
  target_compile_definitions(test_local_mp_native_context PRIVATE
    AVP_LOCAL_MULTIPLAYER_PLAYER_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_WEAPON_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_AMP_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_DOOR_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_HUDMSG_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_HUDVIEW_BRIDGE=1)
  target_compile_options(test_local_mp_native_context PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_native_context PRIVATE -Wl,--gc-sections)
endif()

# End-to-end integration of the existing session coordinator with the real
# isolated Jaguar-derived actor/world state. Synthetic pixels ONLY in test.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_native_backend
    tests/test_local_mp_native_backend.c
    ${PROJECT_SOURCE_DIR}/src/game/player.c
    ${PROJECT_SOURCE_DIR}/src/game/mazescrn.c
    ${PROJECT_SOURCE_DIR}/src/game/weapons.c
    ${PROJECT_SOURCE_DIR}/src/game/amp.c
    ${PROJECT_SOURCE_DIR}/src/game/doors.c
    ${PROJECT_SOURCE_DIR}/src/game/collision.c
    ${PROJECT_SOURCE_DIR}/src/game/hud_message.c
    ${PROJECT_SOURCE_DIR}/src/game/hud.c)
  target_include_directories(test_local_mp_native_backend PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_local_mp_native_backend PRIVATE avp_local_multiplayer m)
  target_compile_definitions(test_local_mp_native_backend PRIVATE
    AVP_LOCAL_MULTIPLAYER_PLAYER_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_WEAPON_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_AMP_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_DOOR_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_HUDMSG_BRIDGE=1
    AVP_LOCAL_MULTIPLAYER_HUDVIEW_BRIDGE=1)
  target_compile_options(test_local_mp_native_backend PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_native_backend PRIVATE -Wl,--gc-sections)
endif()

# S62 original PLAYER.S actor/world split, tested against the exact legacy
# UpdatePlayer output (not a rewritten physics model).
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_player_step
    tests/test_local_mp_player_step.c
    ${PROJECT_SOURCE_DIR}/src/game/player.c)
  target_include_directories(test_local_mp_player_step PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_local_mp_player_step PRIVATE avp_local_multiplayer m)
  target_compile_definitions(test_local_mp_player_step PRIVATE AVP_LOCAL_MULTIPLAYER_PLAYER_BRIDGE=1)
  target_compile_options(test_local_mp_player_step PRIVATE -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_player_step PRIVATE -Wl,--gc-sections)
endif()

# RE26 S68: option-scoped Marine shotgun starting loadout (no ROM needed).
add_executable(test_pc_marine_start_shotgun tests/test_pc_marine_start_shotgun.c)
target_include_directories(test_pc_marine_start_shotgun PRIVATE ${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR})
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_pc_marine_start_shotgun PRIVATE -Wall -Wextra -Werror)
endif()

# Source transition intent ownership: four different original-level exits cannot overwrite.
add_executable(test_local_mp_transition tests/test_local_mp_transition.c local_mp_transition.c)
target_include_directories(test_local_mp_transition PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_transition PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(test_local_mp_respawn_policy tests/test_local_mp_respawn_policy.c local_mp_respawn_policy.c)
target_include_directories(test_local_mp_respawn_policy PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_respawn_policy PRIVATE -Wall -Wextra -Werror)
endif()

# S72: Player-local original-rate death fade and independent restart lifecycle.
add_executable(test_local_mp_life tests/test_local_mp_life.c)
target_include_directories(test_local_mp_life PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(test_local_mp_life PRIVATE avp_local_multiplayer)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_life PRIVATE -Wall -Wextra -Werror)
endif()

# S76: No synthetic audio: validates source-level membership cue decisions
# and that the exact existing single-player analog lift chord is preserved.
add_executable(test_local_mp_ambient_policy tests/test_local_mp_ambient_policy.c)
target_include_directories(test_local_mp_ambient_policy PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_ambient_policy PRIVATE -Wall -Wextra -Werror)
endif()

# Corpse artwork, death-SFX identity and isolated-world persistence contract.
add_executable(test_local_mp_corpses tests/test_local_mp_corpses.c)
target_link_libraries(test_local_mp_corpses PRIVATE avp_local_multiplayer)
target_include_directories(test_local_mp_corpses PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_corpses PRIVATE -Wall -Wextra -Werror)
endif()

# RE27 S80: source-AMP campaign script must not inherit a mixed AI target's
# species; disabled-multiplayer/single-player still uses retail actor type.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_queen_campaign
    tests/test_local_mp_queen_campaign.c
    ${PROJECT_SOURCE_DIR}/src/game/amp.c
    tests/test_amp_link_stubs_r253.c
    tests/test_local_mp_queen_link_stubs_r254.c)
  target_include_directories(test_local_mp_queen_campaign PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_compile_options(test_local_mp_queen_campaign PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_queen_campaign PRIVATE -Wl,--gc-sections)
endif()

# S81: visual-only native Jaguar AMP attack frame selection; no physics changes.
add_executable(test_local_mp_sprite_pose tests/test_local_mp_sprite_pose.c)
target_include_directories(test_local_mp_sprite_pose PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_sprite_pose PRIVATE -Wall -Wextra -Werror)
endif()

# Render-only Marine angle test against the ACTUAL host sprite_choice code.
# GC discards unrelated GPU entry points from this no-ROM source unit.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_marine_sprite_facing
    ${PROJECT_SOURCE_DIR}/tests/test_marine_run_facing.c)
  target_include_directories(test_local_mp_marine_sprite_facing PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_compile_options(test_local_mp_marine_sprite_facing PRIVATE -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_marine_sprite_facing PRIVATE -Wl,--gc-sections)
  target_link_libraries(test_local_mp_marine_sprite_facing PRIVATE m)
endif()

# Real GPU automap simulation/level-history behavior, no ROM redistribution.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_automap_history
    tests/test_local_mp_automap_history.c
    ${PROJECT_SOURCE_DIR}/new/jaguar/avp_gpu/automap.c
    ${PROJECT_SOURCE_DIR}/new/jaguar/avp_gpu/state.c)
  target_include_directories(test_local_mp_automap_history PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_compile_options(test_local_mp_automap_history PRIVATE -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_automap_history PRIVATE -Wl,--gc-sections)
endif()

add_executable(test_local_mp_waveform_proximity tests/test_local_mp_waveform_proximity.c)
target_include_directories(test_local_mp_waveform_proximity PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_waveform_proximity PRIVATE -Wall -Wextra -Werror)
endif()

# Real host projection geometry: default 4:3 path stays original; wide modes
# increase sampled ray columns while keeping the authored Jaguar HUD centered.
add_executable(test_widescreen_geometry tests/test_widescreen_geometry.c)
target_include_directories(test_widescreen_geometry PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_widescreen_geometry PRIVATE -Wall -Wextra -Werror)
endif()

# Native session-wide pause rising-edge contract (no retail ROM required).
add_executable(test_local_mp_pause tests/test_local_mp_pause.c)
target_include_directories(test_local_mp_pause PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_pause PRIVATE -Wall -Wextra -Werror)
endif()

# Exercise the original collectible engine with stale world-table selection.
add_executable(test_local_mp_pickup_levels tests/test_local_mp_pickup_levels.c
    ${PROJECT_SOURCE_DIR}/src/game/collectables.c)
target_include_directories(test_local_mp_pickup_levels PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_pickup_levels PRIVATE -Wall -Wextra -Werror)
endif()

# RE28: four independently selected source-command AI slots.
add_executable(test_local_mp_bot tests/test_local_mp_bot.c)
target_link_libraries(test_local_mp_bot PRIVATE avp_local_multiplayer)
target_include_directories(test_local_mp_bot PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(NOT WIN32)
  target_link_libraries(test_local_mp_bot PRIVATE m)
endif()
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  # R115: Release builds set NDEBUG; keep routing/door test assertions live.
  target_compile_options(test_local_mp_bot PRIVATE -Wall -Wextra -Werror -UNDEBUG)
endif()

# RE44 R293: negative-on-R292 reproduction of the acid-adjacent blind
# recovery spin and of an original wall-margin escape at measured bot XY.
foreach(case IN ITEMS acid_steering acid_margin)
  add_executable(test_re44_r293_${case}
    tests/test_re44_r293_${case}.c)
  target_link_libraries(test_re44_r293_${case} PRIVATE avp_local_multiplayer)
  target_include_directories(test_re44_r293_${case} PRIVATE ${PROJECT_SOURCE_DIR}/include)
  if(NOT WIN32)
    target_link_libraries(test_re44_r293_${case} PRIVATE m)
  endif()
  if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test_re44_r293_${case} PRIVATE
      -Wall -Wextra -Werror -UNDEBUG)
  endif()
endforeach()

# RE30 R8: sensory acquisition, 15-m motion tracker and finite contact memory.
add_executable(test_local_mp_bot_awareness tests/test_local_mp_bot_awareness.c)
target_include_directories(test_local_mp_bot_awareness PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
if(NOT WIN32)
  target_link_libraries(test_local_mp_bot_awareness PRIVATE m)
endif()
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_bot_awareness PRIVATE -Wall -Wextra -Werror)
endif()

# R49: screen-space automap contacts use the existing smooth-world pose
# interpolation, never the original 10-Hz Marine scanner coordinates.
add_executable(test_local_mp_automap_dots_smooth
  tests/test_local_mp_automap_dots_smooth.c
  ${PROJECT_SOURCE_DIR}/new/jaguar/avp_gpu/presentation_interp.c)
target_include_directories(test_local_mp_automap_dots_smooth PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_automap_dots_smooth PRIVATE -Wall -Wextra -Werror)
endif()

# RE30 R16: player contacts on the original Marine scanner in all local modes.
add_executable(test_local_mp_tracker_peers tests/test_local_mp_tracker_peers.c)
target_include_directories(test_local_mp_tracker_peers PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(NOT WIN32)
  target_link_libraries(test_local_mp_tracker_peers PRIVATE m)
endif()
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_tracker_peers PRIVATE -Wall -Wextra -Werror)
endif()

# Validate the ACTUAL hosted Jaguar tracker implementation without a ROM.
# Discard unrelated renderer sections to keep the test self-contained.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_tracker_renderer tests/test_local_mp_tracker_renderer.c
    ${PROJECT_SOURCE_DIR}/src/game/maze.c)
  target_include_directories(test_local_mp_tracker_renderer PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_compile_options(test_local_mp_tracker_renderer PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_tracker_renderer PRIVATE -Wl,--gc-sections)
  target_link_libraries(test_local_mp_tracker_renderer PRIVATE m)
endif()

# RE29 S112: authored vent/lift world-graph routing and jammed storage escape.
add_executable(test_local_mp_bot_levels tests/test_local_mp_bot_levels.c)
target_link_libraries(test_local_mp_bot_levels PRIVATE avp_local_multiplayer m)
target_include_directories(test_local_mp_bot_levels PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_bot_levels PRIVATE -Wall -Wextra -Werror)
endif()
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_bot_retail_graph
    tests/test_local_mp_bot_retail_graph.c
    ${PROJECT_SOURCE_DIR}/new/jaguar/avp_resources/retail_resources.c
    ${PROJECT_SOURCE_DIR}/src/game/doors.c)
  target_link_libraries(test_local_mp_bot_retail_graph PRIVATE avp_local_multiplayer ZLIB::ZLIB m)
  target_include_directories(test_local_mp_bot_retail_graph PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_compile_options(test_local_mp_bot_retail_graph PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_bot_retail_graph PRIVATE -Wl,--gc-sections)
endif()

add_executable(test_local_mp_dm_loot tests/test_local_mp_dm_loot.c)
target_link_libraries(test_local_mp_dm_loot PRIVATE avp_local_multiplayer)
target_include_directories(test_local_mp_dm_loot PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_dm_loot PRIVATE -Wall -Wextra -Werror)
endif()
# R41: 10 Hz deathmatch HUD notifications are strictly per-human viewport,
# while kill attribution still covers all 16 human/bot roster slots.
add_executable(test_local_mp_kill_notice tests/test_local_mp_kill_notice.c)
target_include_directories(test_local_mp_kill_notice PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_kill_notice PRIVATE -Wall -Wextra -Werror)
endif()

# Original Jaguar HUD glyph placement into 320x228 and scaled split views.
# Compile only the renderer's used text functions via section GC. No retail ROM.
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_local_mp_kill_notice_raster
    tests/test_local_mp_kill_notice_raster.c
    ${PROJECT_SOURCE_DIR}/new/jaguar/avp_gpu/software_renderer.c)
  target_include_directories(test_local_mp_kill_notice_raster PRIVATE
    ${PROJECT_SOURCE_DIR}/include)
  target_compile_options(test_local_mp_kill_notice_raster PRIVATE
    -ffunction-sections -fdata-sections -Wall -Wextra -Werror)
  target_link_options(test_local_mp_kill_notice_raster PRIVATE -Wl,--gc-sections)
  target_link_libraries(test_local_mp_kill_notice_raster PRIVATE m)
endif()

# R42: species-dependent ink applies to ALL original HUD_MSG popups;
# their original zero-ink blink phases are never colored over.
add_executable(test_local_mp_popup_ink tests/test_local_mp_popup_ink.c)
target_include_directories(test_local_mp_popup_ink PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_popup_ink PRIVATE -Wall -Wextra -Werror)
endif()

add_executable(test_local_mp_deathmatch tests/test_local_mp_deathmatch.c)
target_include_directories(test_local_mp_deathmatch PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(test_local_mp_deathmatch PRIVATE avp_local_multiplayer)
if(AVP_STRICT)
  target_compile_options(test_local_mp_deathmatch PRIVATE -Wall -Wextra -Werror)
endif()

# PC-only bot stereo spatialization contract (uses the original contact range).
add_executable(test_local_mp_spatial_audio tests/test_local_mp_spatial_audio.c)
target_include_directories(test_local_mp_spatial_audio PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(test_local_mp_spatial_audio PRIVATE m)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_spatial_audio PRIVATE -Wall -Wextra -Werror)
endif()

# PC opt-in short input enhancements apply to every local player (P1 keeps
# its original path; P2-P4 use the same buffered tick semantics).
add_executable(test_local_mp_enhancement_buffer tests/test_enhancement_buffer.c)
target_include_directories(test_local_mp_enhancement_buffer PRIVATE
    ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/multiplayer)
if(NOT MSVC)
  target_compile_options(test_local_mp_enhancement_buffer PRIVATE -Wall -Wextra -Werror)
endif()

# R70: validate full player floor footprint and fast-mode swept original collision.
add_executable(test_local_mp_move_guard tests/test_local_mp_move_guard.c local_mp_move_guard.c)
target_include_directories(test_local_mp_move_guard PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_move_guard PRIVATE -Wall -Wextra -Werror)
endif()

# R84 Guerilla regression: visible ranged enemies stay under fire while
# approaching/backpedaling; original melee hit range remains enforced.
add_executable(test_local_mp_guerilla_fire_r84 tests/test_local_mp_guerilla_fire_r84.c)
target_link_libraries(test_local_mp_guerilla_fire_r84 PRIVATE avp_local_multiplayer m)
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_guerilla_fire_r84 PRIVATE -Wall -Wextra -Werror -UNDEBUG)
endif()

# RE37 R122 research-only experiment: remove original retail padding from
# temporary in-memory COPIES; original ROM and decoded source stay untouched.
if(UNIX AND NOT APPLE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_re37_border_removal
    tests/test_re37_border_removal.c
    ${PROJECT_SOURCE_DIR}/new/jaguar/avp_resources/retail_resources.c
    ${PROJECT_SOURCE_DIR}/src/game/collision.c
    ${PROJECT_SOURCE_DIR}/src/game/doors.c
    ${PROJECT_SOURCE_DIR}/src/game/levels.c)
  target_include_directories(test_re37_border_removal PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(test_re37_border_removal PRIVATE avp_local_multiplayer ZLIB::ZLIB)
  target_compile_options(test_re37_border_removal PRIVATE -ffunction-sections -fdata-sections -Wall -Wextra -Werror -UNDEBUG)
  target_link_options(test_re37_border_removal PRIVATE -Wl,--gc-sections)
endif()

# R204: ensure P1..P36 scoreboard rows never disappear offscreen.
add_executable(test_local_mp_scoreboard_layout_r204
  tests/test_local_mp_scoreboard_layout_r204.c)
target_include_directories(test_local_mp_scoreboard_layout_r204 PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_local_mp_scoreboard_layout_r204 PRIVATE
    -Wall -Wextra -Werror -UNDEBUG)
endif()
add_test(NAME local_mp_scoreboard_layout_r204
  COMMAND test_local_mp_scoreboard_layout_r204)

# RE44 R288: 3,952 multi-tick acid corridor / co-op rescue route trials.
# Uses a command-to-position proxy; native collision/damage are not replaced.
add_executable(test_r288_acid_crossing tests/test_r288_acid_crossing.c)
target_link_libraries(test_r288_acid_crossing PRIVATE avp_local_multiplayer)
target_include_directories(test_r288_acid_crossing PRIVATE ${PROJECT_SOURCE_DIR}/include)
if(NOT WIN32)
  target_link_libraries(test_r288_acid_crossing PRIVATE m)
endif()
if(AVP_STRICT AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_r288_acid_crossing PRIVATE
    -Wall -Wextra -Werror -UNDEBUG)
endif()

# R481: include the recent focused bot fixtures in the normal CTest sweep.
if(UNIX AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  foreach(bot_test IN ITEMS r478_peer_precision r479_progress_duct r480_travel_detour r484_objective_idle r487_acid_objective r488_acid_destination r489_objective_loop r492_peer_melee r497_tactical_travel r500_tactical_acid r501_tactical_progress r502_predator_cloak)
    add_executable(test_${bot_test} tests/test_${bot_test}.c local_mp_bot.c)
    target_include_directories(test_${bot_test} PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/pc_host/include ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_options(test_${bot_test} PRIVATE -UNDEBUG -Wall -Wextra -Werror -ffunction-sections -fdata-sections)
    target_link_options(test_${bot_test} PRIVATE -Wl,--gc-sections)
    target_link_libraries(test_${bot_test} PRIVATE m)
    add_test(NAME ${bot_test} COMMAND test_${bot_test})
  endforeach()
  add_executable(test_r494_peer_unblock tests/test_r494_peer_unblock.c)
  target_include_directories(test_r494_peer_unblock PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/pc_host/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_options(test_r494_peer_unblock PRIVATE -UNDEBUG -Wall -Wextra -Werror -ffunction-sections -fdata-sections)
  target_link_options(test_r494_peer_unblock PRIVATE -Wl,--gc-sections)
  target_link_libraries(test_r494_peer_unblock PRIVATE m)
  add_test(NAME r494_peer_unblock COMMAND test_r494_peer_unblock)
  add_executable(test_r478_peer_clearance tests/test_r478_peer_clearance.c)
  target_include_directories(test_r478_peer_clearance PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/pc_host/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_options(test_r478_peer_clearance PRIVATE -UNDEBUG -Wall -Wextra -Werror -ffunction-sections -fdata-sections)
  target_link_options(test_r478_peer_clearance PRIVATE -Wl,--gc-sections)
  target_link_libraries(test_r478_peer_clearance PRIVATE m)
  add_test(NAME r478_peer_clearance COMMAND test_r478_peer_clearance)
  foreach(host_test IN ITEMS r479_dm_airlock r480_supply_arrival r482_healing r493_corpse_supply r495_supply_commit r499_door_occupancy r650_high_slot_transfer)
    add_executable(test_${host_test} tests/test_${host_test}.c)
    target_include_directories(test_${host_test} PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/pc_host/include ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(test_${host_test} PRIVATE AVP_LOCAL_MULTIPLAYER=1 AVP_LOCAL_MULTIPLAYER_AUDIO_BRIDGE=1 AVP_LOCAL_MULTIPLAYER_DOOR_BRIDGE=1)
    target_compile_options(test_${host_test} PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
    target_link_options(test_${host_test} PRIVATE -Wl,--gc-sections)
    target_link_libraries(test_${host_test} PRIVATE avp_local_multiplayer m)
    add_test(NAME ${host_test} COMMAND test_${host_test})
  endforeach()
  # Keep the include-host fixture isolated from unrelated optimized host callbacks.
  target_compile_options(test_r650_high_slot_transfer PRIVATE -O0)
  target_sources(test_r480_supply_arrival PRIVATE ${PROJECT_SOURCE_DIR}/src/game/collectables.c)
  target_sources(test_r493_corpse_supply PRIVATE ${PROJECT_SOURCE_DIR}/src/game/collectables.c)
  target_sources(test_r495_supply_commit PRIVATE ${PROJECT_SOURCE_DIR}/src/game/collectables.c)
endif()

# R638: direct clustered-acid geometry and actual projected MovePlayer
# feedback. The latter uses the isolated SafePos fixture, not a live ROM.
if(UNIX AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_executable(test_r638_acid_cluster tests/test_r638_acid_cluster.c)
  target_include_directories(test_r638_acid_cluster PRIVATE ${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_options(test_r638_acid_cluster PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  target_link_libraries(test_r638_acid_cluster PRIVATE avp_local_multiplayer m)
  add_test(NAME r638_acid_cluster COMMAND test_r638_acid_cluster)
  add_executable(test_r638_native_acid_cluster tests/test_r638_native_acid_cluster.c ${PROJECT_SOURCE_DIR}/src/game/player.c)
  target_include_directories(test_r638_native_acid_cluster PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/pc_host/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_definitions(test_r638_native_acid_cluster PRIVATE AVP_PC_HOST=1 AVP_LOCAL_MULTIPLAYER_PLAYER_BRIDGE=1)
  target_compile_options(test_r638_native_acid_cluster PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
  target_link_options(test_r638_native_acid_cluster PRIVATE -Wl,--gc-sections)
  target_link_libraries(test_r638_native_acid_cluster PRIVATE avp_local_multiplayer m)
  add_test(NAME r638_native_acid_cluster COMMAND test_r638_native_acid_cluster)
  add_executable(test_r639_acid_peer_geometry tests/test_r639_acid_peer_geometry.c)
  target_include_directories(test_r639_acid_peer_geometry PRIVATE ${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_options(test_r639_acid_peer_geometry PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  target_link_libraries(test_r639_acid_peer_geometry PRIVATE avp_local_multiplayer m)
  add_test(NAME r639_acid_peer_geometry COMMAND test_r639_acid_peer_geometry)
  add_executable(test_r639_native_acid_peers tests/test_r639_native_acid_peers.c ${PROJECT_SOURCE_DIR}/src/game/player.c)
  target_include_directories(test_r639_native_acid_peers PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/pc_host/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_definitions(test_r639_native_acid_peers PRIVATE AVP_PC_HOST=1 AVP_LOCAL_MULTIPLAYER_PLAYER_BRIDGE=1)
  target_compile_options(test_r639_native_acid_peers PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
  target_link_options(test_r639_native_acid_peers PRIVATE -Wl,--gc-sections)
  target_link_libraries(test_r639_native_acid_peers PRIVATE avp_local_multiplayer m)
  add_test(NAME r639_native_acid_peers COMMAND test_r639_native_acid_peers)
  add_executable(test_r640_acid_recovery tests/test_r640_acid_recovery.c)
  target_include_directories(test_r640_acid_recovery PRIVATE ${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_options(test_r640_acid_recovery PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  target_link_libraries(test_r640_acid_recovery PRIVATE avp_local_multiplayer m)
  add_test(NAME r640_acid_recovery COMMAND test_r640_acid_recovery)
  add_executable(test_r641_acid_capacity tests/test_r641_acid_capacity.c)
  target_include_directories(test_r641_acid_capacity PRIVATE ${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_options(test_r641_acid_capacity PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  target_link_libraries(test_r641_acid_capacity PRIVATE avp_local_multiplayer m)
  add_test(NAME r641_acid_capacity COMMAND test_r641_acid_capacity)
  add_executable(test_r642_acid_dynamic tests/test_r642_acid_dynamic.c)
  target_include_directories(test_r642_acid_dynamic PRIVATE ${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_options(test_r642_acid_dynamic PRIVATE -UNDEBUG -Wall -Wextra -Werror)
  target_link_libraries(test_r642_acid_dynamic PRIVATE avp_local_multiplayer m)
  add_test(NAME r642_acid_dynamic COMMAND test_r642_acid_dynamic)
  foreach(t test_r640_native_acid_arrival test_r640_native_acid_crowd test_r641_native_acid_crowd test_r641_native_acid_stress test_r642_native_acid_spawn test_r642_native_acid_dense_stress test_r649_native_corridor test_r671_native_follow test_r672_native_patrol test_r502_native_predator_cloak)
    add_executable(${t} tests/${t}.c ${PROJECT_SOURCE_DIR}/src/game/player.c)
    target_include_directories(${t} PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/pc_host/include ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(${t} PRIVATE AVP_PC_HOST=1 AVP_LOCAL_MULTIPLAYER_PLAYER_BRIDGE=1)
    target_compile_options(${t} PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
    target_link_options(${t} PRIVATE -Wl,--gc-sections)
    target_link_libraries(${t} PRIVATE avp_local_multiplayer m)
    add_test(NAME ${t} COMMAND ${t})
  endforeach()
  add_executable(test_r689_native_melee_scripts tests/test_r689_native_melee_scripts.c
    ${PROJECT_SOURCE_DIR}/src/game/player.c ${PROJECT_SOURCE_DIR}/src/game/mazescrn.c
    ${PROJECT_SOURCE_DIR}/src/game/weapons.c)
  target_include_directories(test_r689_native_melee_scripts PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/pc_host/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_definitions(test_r689_native_melee_scripts PRIVATE AVP_PC_HOST=1 AVP_LOCAL_MULTIPLAYER_PLAYER_BRIDGE=1 AVP_LOCAL_MULTIPLAYER_WEAPON_BRIDGE=1)
  target_compile_options(test_r689_native_melee_scripts PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
  target_link_options(test_r689_native_melee_scripts PRIVATE -Wl,--gc-sections)
  target_link_libraries(test_r689_native_melee_scripts PRIVATE avp_local_multiplayer m)
  add_test(NAME test_r689_native_melee_scripts COMMAND test_r689_native_melee_scripts)
  add_executable(test_r684_native_door_pursuit tests/test_r684_native_door_pursuit.c
    ${PROJECT_SOURCE_DIR}/src/game/player.c ${PROJECT_SOURCE_DIR}/src/game/collision.c)
  target_include_directories(test_r684_native_door_pursuit PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/new/pc_host/include ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_definitions(test_r684_native_door_pursuit PRIVATE AVP_PC_HOST=1 AVP_LOCAL_MULTIPLAYER_PLAYER_BRIDGE=1)
  target_compile_options(test_r684_native_door_pursuit PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
  target_link_options(test_r684_native_door_pursuit PRIVATE -Wl,--gc-sections)
  target_link_libraries(test_r684_native_door_pursuit PRIVATE avp_local_multiplayer m)
  add_test(NAME test_r684_native_door_pursuit COMMAND test_r684_native_door_pursuit)
  add_test(NAME r670_native_acid_damage COMMAND test_r642_native_acid_dense_stress --damage-regression)
  add_test(NAME r670_native_acid_damage_large COMMAND test_r642_native_acid_dense_stress --damage-large-regression)

endif()
