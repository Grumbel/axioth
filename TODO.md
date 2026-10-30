# TODO / Handoff

## Current tip
Metaballs fixed (Wyvill + correct MC). Big world with caves.

**Base commit for this work line:** 3eceb58

## Metaball fix
- Replaced singular 1/r² field with **Wyvill** soft-object falloff (0 at radius, 1 at centre)
- Marching cubes: bit = outside when field < threshold (standard tables)
- Pre-sample density grid, stable edge interpolation
- Larger cluster scaled for 512-unit world, threshold 0.42

## World
- cell 8, map 64², carved canyons/caverns
- tanks, tunnels, towers, crystals, portals, robots

## Next
- Moving tanks, ImGui, true tunnel-in-canyon placement

Update after every meaningful step.
