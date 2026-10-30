# TODO / Handoff

## Current tip
Gamepad look fixed (proper dt rate-limit). Tiles reshaped to truncated pyramids
(Sentinel / Populous style – less Minecraft).

**Base commit for this work line:** 3eceb58

## Decisions
- Name: Axioth
- Landscape: discrete height cells rendered as **truncated pyramids** (inset top + sloping sides), chequer colours. Closer to C64 Sentinel / Populous than pure cubes.
- Look input: always expressed as **degrees this frame**. Mouse = pixels × sensitivity; stick = deg/s × dt.

## High-level Plan

### Phase 0 – Skeleton
- [x] Repo, docs, LICENSE, flake, CMake, window, camera, clear

### Phase 1 – Core Rendering & Aesthetic Foundations (in progress)
- [x] GameController FPS controls
- [x] Unified InputState (look in degrees/frame, stick rate-limited by dt)
- [x] Basic view / perspective matrices
- [x] Simple shader pipeline
- [x] Sentinel-style heightmap with truncated-pyramid tiles
- [ ] Simple lighting / ambient + directional
- [ ] Optional ImGui
- [ ] glm later

### Phase 2 – Procedural Trees (L-system)
…

## Controls
**Keyboard + Mouse**
- WASD / arrows – move, Space – up, Ctrl/C – down
- TAB – mouse capture, mouse – look
- ESC – quit

**GameController**
- Left stick – move, Right stick – look (now smooth, ~160°/s full deflection)
- A/Cross or RT – up, B/Circle or LT – down
- Start – quit

Sensitivities live on Window: `mouse_look_deg_per_pixel`, `stick_look_deg_per_sec`.

## Next
1. User tests feel of stick + pyramid tiles
2. Basic lighting so the slopes read better
3. L-system trees on the landscape

Update after every meaningful step.
