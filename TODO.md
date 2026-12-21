# TODO / Handoff

## Current tip
Patrolling Tron tanks + canyon-floor tunnels. Metaballs fixed.

**Base commit for this work line:** 3eceb58

## This step
- **MovingTank**: rectangular patrol loop, follows heightmap floor, rebuilds mesh on pose change
- Three patrol tanks at different speeds/scales
- **Canyon tunnels**: tunnel segments placed on heightmap floor cells (h==0 channels)
- Fixed the patrol build by keeping `MovingTank` in `axioth`, forward-declaring
  `Heightmap`, and computing `world_size` before patrol setup. The Nix release
  build compiles, links, and installs successfully.

## Next
- ImGui, more interaction

Update after every meaningful step.
