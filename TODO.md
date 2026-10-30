# TODO / Handoff

## Current tip
Plant trees at look point (E / F / LMB / gamepad X); they wave-grow by depth.

**Base commit for this work line:** 3eceb58

## Features
- Continuous heightmap + biomes
- Multi-species L-system trees
- **Place tree**: raycast from camera onto heightmap; press E, F, left mouse, or gamepad West (X)
- **Wave growth**: branches appear by depth and lengthen (smoothstep per depth band); mesh rebuilds in buckets while growing

## Controls
- WASD / mouse / gamepad FPS
- **E / F / LMB / Gamepad X** – plant tree where you look
- TAB – mouse capture, ESC – quit

## Next
- Metaball mesh
- Shake on touch / richer interaction
- ImGui

Update after every meaningful step.
