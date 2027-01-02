cmake_minimum_required(VERSION 3.10)
project(Alcubierre LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Threads REQUIRED)

# Raylib paths
if (WIN32)
    set(RAYLIB_DIR "${CMAKE_SOURCE_DIR}/build/raylib-5.5_win64_mingw-w64")
elseif (LINUX)
    set(RAYLIB_DIR "${CMAKE_SOURCE_DIR}/build/raylib-5.5_linux_amd64")
elseif (APPLE)
    set(RAYLIB_DIR "${CMAKE_SOURCE_DIR}/build/raylib-5.5_macos")
endif()
set(RAYLIB_INCLUDE_DIR "${RAYLIB_DIR}/include")
set(RAYLIB_LIB_DIR "${RAYLIB_DIR}/lib")

# Include directories
include_directories(${RAYLIB_INCLUDE_DIR} ${CMAKE_SOURCE_DIR}/include)

# Source files
set(SOURCES
    lib/game.cpp
    lib/scenes/game_scene.cpp
    lib/scenes/grid_scene.cpp
    lib/scenes/grid_defs.cpp
    lib/scenes/site_state.cpp
    lib/scenes/system_layout.cpp
    lib/scenes/scene_rebase.cpp
    lib/scenes/station_interior_scene.cpp
    lib/object/laser_beam.cpp
    lib/object/projectile.cpp
    lib/object/effect_visuals.cpp
    lib/object/star.cpp
    lib/object/black_hole.cpp
    lib/object/planet.cpp
    lib/object/ship_object.cpp
    lib/object/model_object.cpp
    lib/object/wreck.cpp
    lib/object/relic_container.cpp
    lib/object/drone.cpp
    lib/drone/drone.cpp
    lib/combat/loot.cpp
    lib/exploration/scan.cpp
    lib/exploration/anomaly.cpp
    lib/exploration/probe.cpp
    lib/save/save.cpp
    lib/skills/skill.cpp
    lib/missions/mission.cpp
    lib/object/station_object.cpp
    lib/object/gate_object.cpp
    lib/object/asteroid_field.cpp
    lib/combat/weapon_def.cpp
    lib/combat/combat_feed.cpp
    lib/combat/weapon_mount.cpp
    lib/combat/target_lock.cpp
    lib/combat/warp_driver.cpp
    lib/combat/warp_timing.cpp
    lib/economy/economy.cpp
    lib/economy/market.cpp
    lib/economy/contracts.cpp
    lib/reputation/reputation.cpp
    lib/clone/clone.cpp
    lib/ai/ship_ai.cpp
    lib/ship/ship.cpp
    lib/ship/shield_bubble.cpp
    lib/ship/explosion_burst.cpp
    lib/ship/ship_class.cpp
    lib/ship/ore_def.cpp
    lib/ship/player_fleet.cpp
    lib/ship/station_storage.cpp
    lib/ship/station_repair.cpp
    lib/ship/warp_in_ship.cpp
    lib/ui/widget/button.cpp
    lib/ui/widget/checkbox.cpp
    lib/ui/widget/int_selector.cpp
    lib/ui/widget/selector.cpp
    lib/ui/widget/slider.cpp
    lib/ui/widget/textbox.cpp
    lib/ui/ui_window.cpp
    lib/ui/close_button.cpp
    lib/ui/mission_window.cpp
    lib/ui/scanner_window.cpp
    lib/ui/skills_tree.cpp
    lib/ui/player_info_window.cpp
    lib/ui/clone_window.cpp
    lib/ui/repair_window.cpp
    lib/ui/drone_window.cpp
    lib/ui/death_dialog.cpp
    lib/ui/ui_theme.cpp
    lib/ui/ui_metrics.cpp
    lib/ui/modal_stack.cpp
    lib/ui/debug_window.cpp
    lib/ui/dev_panel.cpp
    lib/ui/side_bar.cpp
    lib/ui/location_tag.cpp
    lib/ui/combat_broadcast.cpp
    lib/ui/lock_badge.cpp
    lib/ui/mouse_cursor.cpp
    lib/ui/ship_brackets.cpp
    lib/ui/ship_status.cpp
    lib/ui/start_screen.cpp
    lib/ui/save_slot_screen.cpp
    lib/ui/star_map.cpp
    lib/ui/anchor_menu.cpp
    lib/ui/ship_menu.cpp
    lib/ui/station_menu.cpp
    lib/ui/station_panel.cpp
    lib/ui/hangar_window.cpp
    lib/ui/market_window.cpp
    lib/ui/cargo_window.cpp
    lib/ui/dock_status.cpp
    lib/ui/target_marker.cpp
    lib/ui/target_status.cpp
    lib/ui/target_locks.cpp
    lib/ui/target_list.cpp
    lib/ui/weapon_rack.cpp
    lib/ui/weapon_glyph.cpp
    lib/ui/sdf_shape.cpp
    lib/ui/sdf_stroke.cpp
    lib/ui/warp_status.cpp
    lib/ui/warp_anchor.cpp
    lib/ui/durability_style.cpp
    lib/ui/relation_style.cpp
    lib/ui/ship_glyph.cpp
    lib/ui/asteroid_glyph.cpp
    lib/ui/text_wrap.cpp
    lib/ui/menu.cpp
    lib/rendering/bloom.cpp
    lib/rendering/downsample.cpp
    lib/rendering/grid.cpp
    lib/rendering/frame_graph.cpp
    lib/rendering/warp.cpp
    lib/rendering/fxaa.cpp
    lib/rendering/transition.cpp
    lib/rendering/render_pass.cpp
    lib/rendering/render_target.cpp
    lib/rendering/texture_handle.cpp
    lib/utils/draw_texture.cpp
    lib/utils/game_config.cpp
    lib/utils/screen_projection.cpp
    lib/utils/input_manager.cpp
    lib/utils/log.cpp
    lib/utils/material_manager.cpp
    lib/utils/shader_manager.cpp
    lib/scenes/scene.cpp
    lib/window.cpp
    lib/camera.cpp
    lib/light_base.cpp
    lib/lighting_system.cpp
    lib/rendering/skybox.cpp
    lib/rendering/warp_tunnel.cpp
    lib/main.cpp
)

# Create executable
if (WIN32)
    add_executable(${PROJECT_NAME} ${SOURCES} ${CMAKE_SOURCE_DIR}/assets/logo/icon.rc)
    # enable if want GUI app
    # set_target_properties(${PROJECT_NAME} PROPERTIES
    #    WIN32_EXECUTABLE TRUE
    # )
else()
    add_executable(${PROJECT_NAME} ${SOURCES})
endif()

# Link raylib and required system libraries
target_link_directories(${PROJECT_NAME} PRIVATE ${RAYLIB_LIB_DIR})
target_link_libraries(${PROJECT_NAME} Threads::Threads)
if (WIN32)
    target_link_libraries(${PROJECT_NAME}
        raylib
        winmm
    )
elseif (LINUX)
    target_link_libraries(${PROJECT_NAME}
        raylib
    )
elseif (APPLE)
    target_link_libraries(${PROJECT_NAME}
        raylib
    )
endif()

# Simulation checks run in a hidden window; build them explicitly with
# `cmake --build <dir> --target alcubierre_tests` and run from the build dir.
set(TEST_SOURCES ${SOURCES})
list(REMOVE_ITEM TEST_SOURCES lib/main.cpp)
add_library(alcubierre_test_support STATIC EXCLUDE_FROM_ALL test/test_check.cpp)
add_executable(alcubierre_tests EXCLUDE_FROM_ALL
    test/sim_tests.cpp
    test/scene_tests.cpp
    test/warp_tests.cpp
    test/combat_tests.cpp
    test/ui_tests.cpp
    test/core_tests.cpp
    ${TEST_SOURCES}
)
target_link_libraries(alcubierre_tests alcubierre_test_support Threads::Threads)
target_link_directories(alcubierre_tests PRIVATE ${RAYLIB_LIB_DIR})
if (WIN32)
    target_link_libraries(alcubierre_tests raylib winmm)
elseif (LINUX)
    target_link_libraries(alcubierre_tests raylib)
elseif (APPLE)
    target_link_libraries(alcubierre_tests raylib)
endif()

enable_testing()
add_test(NAME simulation COMMAND alcubierre_tests)
set_tests_properties(simulation PROPERTIES
    ENVIRONMENT "ALCUBIERRE_SAVE_DIR=${CMAKE_BINARY_DIR}/test_saves")

# Copy shaders to build directory
file(COPY ${CMAKE_SOURCE_DIR}/shaders DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/assets DESTINATION ${CMAKE_BINARY_DIR})
