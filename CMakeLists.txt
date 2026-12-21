# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>

cmake_minimum_required(VERSION 3.20)
project(axioth VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -Werror=return-type)
endif()

find_package(SDL3 REQUIRED)
find_package(glm CONFIG REQUIRED)

add_executable(axioth
  src/main.cpp
  src/app/window.cpp
  src/app/window.hpp
  src/render/camera.cpp
  src/render/camera.hpp
  src/render/environment.cpp
  src/render/environment.hpp
  src/render/gl_loader.hpp
  src/render/heightmap_mesh.cpp
  src/world/layout.hpp
  src/world/wrap.hpp
  src/render/shader.cpp
  src/render/shader.hpp
  src/world/heightmap.cpp
  src/world/heightmap.hpp
  src/world/biome_grid.cpp
  src/world/biome_grid.hpp
  src/world/ray_heightmap.cpp
  src/world/ray_heightmap.hpp
  src/world/portals.cpp
  src/world/portals.hpp
  src/world/tunnels.cpp
  src/world/tunnels.hpp
  src/world/sky_koi.cpp
  src/world/sky_koi.hpp
  src/world/tank_patrol.cpp
  src/world/tank_patrol.hpp
  src/world/tanks.cpp
  src/world/tanks.hpp
  src/procedural/tank.cpp
  src/procedural/tank.hpp
  src/procedural/koi.cpp
  src/procedural/koi.hpp
  src/procedural/lsystem.cpp
  src/procedural/lsystem.hpp
  src/procedural/metaballs.cpp
  src/procedural/metaballs.hpp
  src/procedural/primitives.cpp
  src/procedural/primitives.hpp
)

target_include_directories(axioth PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(axioth PRIVATE
  SDL3::SDL3
  glm::glm
)

install(TARGETS axioth RUNTIME DESTINATION bin)

include(CTest)
if(BUILD_TESTING)
  add_executable(portal_test
    tests/portal_test.cpp
    src/render/camera.cpp
    src/world/portals.cpp
  )
  target_include_directories(portal_test PRIVATE src)
  target_link_libraries(portal_test PRIVATE SDL3::SDL3 glm::glm)
  add_test(NAME portal_crossings COMMAND portal_test)
  add_executable(terrain_test tests/terrain_test.cpp src/world/heightmap.cpp src/world/ray_heightmap.cpp)
  target_include_directories(terrain_test PRIVATE src)
  target_link_libraries(terrain_test PRIVATE glm::glm)
  add_test(NAME periodic_terrain COMMAND terrain_test)
  add_executable(tank_test tests/tank_test.cpp src/world/heightmap.cpp src/world/tank_patrol.cpp)
  target_include_directories(tank_test PRIVATE src)
  target_link_libraries(tank_test PRIVATE glm::glm)
  add_test(NAME tank_patrols COMMAND tank_test)
endif()
