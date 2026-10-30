# TODO / Handoff

## Current tip
Continuous heightmap (not pyramid blocks). Multi-species L-system trees.
Metaballs documented + field stub.

**Base commit for this work line:** 3eceb58

## Recent corrections
- **Terrain**: was truncated-pyramid *blocks* per cell — wrong. Now a true
  continuous heightfield: shared corner vertices, sloping quads between
  cells. Biome colours still applied (averaged at corners).
- **Trees**: five species (Classic, Bushy, TallSpire, Twisted, Fern) with
  different rules, angles, colours, and per-instance variation seeds.
- **Metaballs**: `docs/metaballs.md` + `MetaballField` stub; MC mesh next.

## Plan snapshot
- [x] Continuous heightmap mesh
- [x] Biome colouring (maze + Sierpiński + height)
- [x] Tree species variety
- [ ] Metaball marching-cubes mesh / floating blobs
- [ ] Tree growth + interaction
- [ ] ImGui

Update after every meaningful step.
