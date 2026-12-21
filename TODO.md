# TODO / Handoff

## Current tip
Patrolling Tron tanks, canyon-floor tunnels, and corrected metaball meshes.

**Base commit for this work line:** 3eceb58

## This step
- Restored marching-cubes cases 64–191 and added a compile-time check
  for all 256 cases. Shared edges now interpolate in the same direction.
  Across 101 poses of the five-ball scene, every triangle edge had a
  matching neighbor and none had zero length.

## Previous step
- **MovingTank**: rectangular patrol loop, follows heightmap floor, rebuilds mesh on pose change
- Three patrol tanks at different speeds/scales
- **Canyon tunnels**: tunnel segments placed on heightmap floor cells (h==0 channels)
- Fixed the patrol build by keeping `MovingTank` in `axioth`, forward-declaring
  `Heightmap`, and computing `world_size` before patrol setup. The Nix release
  build compiles, links, and installs successfully.

## Next
- ImGui, more interaction

Update after every meaningful step.
