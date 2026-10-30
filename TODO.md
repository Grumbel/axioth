# TODO / Handoff

## Current tip
Lit landscape (normals + Lambert/wrap) + first L-system trees planted on the heightmap.

**Base commit for this work line:** 3eceb58

## Decisions
- Name: Axioth
- Landscape: truncated-pyramid tiles, chequer, now with per-face normals + soft wrap lighting
- Trees: classic 3D L-system turtle → segment list → faceted cylinders
- Look input: degrees this frame (mouse = px×sens, stick = deg/s×dt)

## High-level Plan

### Phase 0 – Skeleton
- [x] Repo, window, camera, clear, rename

### Phase 1 – Core Rendering & Aesthetic Foundations
- [x] GameController FPS controls (dt-scaled stick look)
- [x] Truncated-pyramid Sentinel/Populous tiles
- [x] Per-face normals + ambient / directional wrap lighting
- [x] Simple shader pipeline (pos + normal + color)
- [ ] Optional ImGui for params
- [ ] glm later

### Phase 2 – Procedural Trees (started)
- [x] Turtle interpreter → segment list
- [x] Faceted cylinder mesh from segments
- [x] Plant trees on high heightmap cells
- [ ] Growth animation
- [ ] Interaction (raycast → shake / grow)
- [ ] Multiple species / live rule editing
- [ ] Better branching rule set (pitch/roll in the string)

### Phase 3+ – Robots, tanks, tunnels, sky objects, VR…

## Controls
Keyboard + mouse + gamepad (FPS). See previous notes.
Sensitivities on Window: `mouse_look_deg_per_pixel`, `stick_look_deg_per_sec`.

## Next
1. User tests lighting + trees
2. Richer L-system rules (include & ^ \ / in the productions)
3. Growth animation / interaction
4. Neon edge pass or emissive accents

Update after every meaningful step.
