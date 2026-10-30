# TODO / Handoff

## Current tip
Project renamed to **Axioth**. Phase 0 skeleton in place (window + context + free-fly camera + clear).
Name candidates preserved in `docs/name-candidates.md`.

**Base commit for this work line:** (recorded after first commit of the Axioth stack)

> Note: Previous “cgi-world” bundles used base a9fa806. The intermediate first bundle was deleted; this is a clean restart of the stack under the final name while preserving all content and decisions.

## Decisions
- **Name**: Axioth (chosen 2026-10-30)
- **OpenGL target**: 3.3 core primary, keep a GLES 2.0-compatible subset in mind.
- **Dear ImGui**: Yes, for debugging / live parameter tweaking.
- **Trees**: L-systems preferred for flexibility (see docs/procedural-ideas.md).

## High-level Plan (iterative)

### Phase 0 – Skeleton
- [x] Repo init, AGENTS.md, TODO.md, LICENSE
- [x] flake.nix (SDL3 + cmake + gcc)
- [x] CMakeLists.txt
- [x] SDL3 window + OpenGL 3.3 core context
- [x] Minimal GL loader (clear / viewport / enable / getString)
- [x] Free-fly camera (WASD + mouse, TAB to capture)
- [x] Clear to dark blue void
- [x] Project rename to Axioth + name candidates archived
- [ ] Confirm it builds & runs on NixOS (user side)

### Phase 1 – Core Rendering & Aesthetic Foundations (next)
- Expand GL loader as needed (or switch to glad)
- Simple shader pipeline (vertex + fragment)
- Primitive mesh generators (box, cylinder, …)
- Classic infinite grid floor (shader or geometry)
- Camera matrices (look-at + perspective) – introduce glm
- Basic lighting (directional + neon point lights)
- Optional early ImGui for debug overlay

### Phase 2 – Procedural Trees (L-system)
- Turtle interpreter → segment list
- Mesh from segments (tapered cylinders / boxes)
- Growth animation
- Raycast + shake / grow interaction
- ImGui rule editor

### Phase 3 – Geometric Robots & Tron-style Tanks
…

### Phase 4 – World Scale & Structure
…

### Phase 5 – Interaction & Dynamism
…

### Phase 6 – Polish & VR path
…

## Controls (current)
- WASD / Space / Ctrl – move
- TAB – toggle mouse capture
- Mouse – look (when captured)
- ESC – quit

## Next concrete steps
1. User tests the skeleton on NixOS
2. Add glm + proper perspective / look-at matrix path
3. Draw a simple ground grid
4. Then move to L-system trees

Update this file after every meaningful step.
