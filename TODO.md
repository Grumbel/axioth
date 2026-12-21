# TODO / Handoff

## Current tip
Flying koi over a twilight grid. Next, open up the canyon arches.

**Base commit for this work line:** 3eceb58

## This step
- Five schools of sky koi orbit above the terrain. Q, right mouse, or
  gamepad Y calls five visitors to circle ahead for 16 seconds. Up to
  four visiting schools can coexist.
- GLM handles mesh and flight geometry. Three shared meshes use a vertex
  shader to carry a wave from nose to tail.
- Checked all three meshes for invalid positions, normals, indices and
  collapsed triangles. Tested Q, right mouse and tree planting in Xvfb.

## Previous work
- Turn the terrain faces upward so they receive sunlight, trace the tile
  edges in the shader, and fade the far ridges into the horizon.
- Frame the world against a procedural ringed planet and stars.
- Give the floating cluster a reflective finish.
- Verified the scene with Mesa llvmpipe on a private Xvfb display.
- Restored marching-cubes cases 64–191 and added a compile-time check
  for all 256 cases. Shared edges now interpolate in the same direction.
  Across 101 poses of the five-ball scene, every triangle edge had a
  matching neighbor and none had zero length.
- **MovingTank**: rectangular patrol loop, follows heightmap floor, rebuilds mesh on pose change
- Three patrol tanks at different speeds/scales
- **Canyon tunnels**: tunnel segments placed on heightmap floor cells (h==0 channels)
- Fixed the patrol build by keeping `MovingTank` in `axioth`, forward-declaring
  `Heightmap`, and computing `world_size` before patrol setup. The Nix release
  build compiles, links, and installs successfully.

## Next
- ImGui, more interaction

Update after every meaningful step.
