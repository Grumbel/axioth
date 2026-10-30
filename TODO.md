# TODO / Handoff

## Current tip
Phase 1 progress: GameController FPS controls + Sentinel-style height-varying grid landscape.

**Base commit for this work line:** 3eceb58

## Decisions
- **Name**: Axioth
- **OpenGL**: 3.3 core primary, GLES2-friendly subset
- **ImGui**: later for debugging
- **Trees**: L-systems preferred
- **Landscape**: Sentinel-style discrete heightmap (stepped cells, chequer colours) – not Minecraft voxels

## High-level Plan

### Phase 0 – Skeleton
- [x] Repo, docs, LICENSE, flake, CMake
- [x] SDL3 window + 3.3 core context
- [x] Minimal GL loader
- [x] Free-fly camera
- [x] Project rename to Axioth

### Phase 1 – Core Rendering & Aesthetic Foundations (in progress)
- [x] GameController support (standard FPS layout)
- [x] Unified InputState (keyboard + mouse + gamepad)
- [x] Basic view / perspective matrices (hand-rolled, no glm yet)
- [x] Simple shader pipeline
- [x] Sentinel-style heightmap landscape (discrete heights, stepped sides, chequer)
- [ ] Optional: early ImGui
- [ ] Better lighting / neon accents
- [ ] glm dependency (cleaner matrices)

### Phase 2 – Procedural Trees (L-system)
- Turtle interpreter → segment list
- Mesh from segments
- Growth + interaction

### Phase 3+ – Robots, tanks, tunnels, sky objects, VR…

## Controls (current)
**Keyboard + Mouse**
- WASD / arrows – move
- Space – up, Ctrl / C – down
- TAB – toggle mouse capture, mouse – look
- ESC – quit

**GameController (FPS style)**
- Left stick – move
- Right stick – look
- A / Cross or Right Trigger – up
- B / Circle or Left Trigger – down
- Start – quit

## Next concrete steps
1. User tests on NixOS (controller + landscape)
2. Add simple directional lighting / emissive accents for more 80s feel
3. L-system trees that sit on the heightmap
4. Optional: ImGui for heightmap seed / size tweaking

## Notes
- Heightmap generation is deterministic from a seed; change seed for different landscapes.
- Mesh includes top quads + vertical faces where a cell is higher than its neighbour (classic stepped Sentinel look).
- No external math library yet; matrices are hand-written. glm is the planned next dependency.

Update this file after every meaningful step.
