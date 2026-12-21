# TODO / Handoff

## Current tip
Armored tank patrols among the ridges of a wrapping world. Run with
`nix run`. Hold Shift or gamepad RB to fly faster.

**Base commit for this work line:** 3eceb58

## This step
- Blended distant terrain into the twilight haze at high altitudes.
  Compared fixed-time renders at all four corners of the map with
  Mesa llvmpipe. Normalized RMS differences stayed below 0.001.

## Tank patrols
- Cyan and amber tanks share beveled hull and turret meshes. They have
  running lights, animated treads and short-range contact shadows.
- The turrets scan independently as the tanks follow circular routes.
  The hulls tilt with the ground under the two tracks. Route selection
  samples the grade around each loop to avoid steep banks.
- Verified tank meshes and checked the patrol near the starting portal
  in Xvfb. CTest covers slopes, cliff rejection and complete laps across
  both seams in both directions.

## Previous work
- The 192 × 192 tile map wraps on both horizontal axes. Terrain reaches
  108 units above the canyon floors. Hold Shift or gamepad RB to fly at
  four times the usual speed.
- Render nearby terrain chunks and scenery in the closest copy of the
  world. Ground sampling and planting rays use the same triangles.
- CTest checks periodic heights, triangle interpolation and ray hits
  across both edges. Flew over the ridges and checked the opening view.
- Fly through the ring just left of the starting view to reach the
  elevated tunnel. Fly back through the exit to return. The rings work
  from either side and preserve the camera offset and relative heading.
- Rebuilt tunnels with open arches and light strips. The original map had
  24 elevated sections and 23 on flat, connected stretches of canyon floor.
- The Nix release build runs CTest for crossings, reverse travel, misses,
  and exact landings. Verified the installed binary by flying through the
  entrance in Xvfb with Mesa llvmpipe.
- Five schools of sky koi orbit above the terrain. Q, right mouse, or
  gamepad Y calls five visitors to circle ahead for 16 seconds. Up to
  four visiting schools can coexist.
- GLM handles mesh and flight geometry. Three shared meshes use a vertex
  shader to carry a wave from nose to tail.
- Checked all three meshes for invalid positions, normals, indices and
  collapsed triangles. Tested Q, right mouse and tree planting in Xvfb.
- Turned terrain faces upward for sunlight, traced the tile edges in the
  shader, and faded the far ridges into the horizon.
- Framed the world against a procedural ringed planet and stars.
- Gave the floating cluster a reflective finish.
- Verified the scene with Mesa llvmpipe on a private Xvfb display.
- Restored marching-cubes cases 64–191 and added a compile-time check
  for all 256 cases. Shared edges now interpolate in the same direction.
  Across 101 poses of the five-ball scene, every triangle edge had a
  matching neighbor and none had zero length.
- **Canyon tunnels**: tunnel segments placed on heightmap floor cells (h==0 channels)
- Fixed the patrol build by keeping `MovingTank` in `axioth`, forward-declaring
  `Heightmap`, and computing `world_size` before patrol setup. The Nix release
  build compiles, links, and installs successfully.

## Next
- ImGui, more interaction

Update after every meaningful step.
