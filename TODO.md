# TODO / Handoff

## Current tip
Biome grid colouring via L-system-style fields (branching maze + Sierpiński mask)
combined with height. Trees still present.

**Base commit for this work line:** 3eceb58

## Decisions
- Grid colour is no longer pure chequer. Multiple procedural fields are combined:
  - **Orthogonal branching maze** → region id, path_t, depth
  - **Sierpiński carpet mask** → excluded (void) cells
  - **Height** → lightens peaks
  - Tiny residual chequer for structure
- Palette: muted classic-CGI biomes (teal, violet, amber, phosphor, deep blue, …)
- Geometry still truncated-pyramid tiles
- Docs: `docs/grid-coloring-biomes.md` (full functional pipeline + Hilbert notes)

## High-level Plan

### Phase 1 – Core Rendering
- [x] Controls, pyramid tiles, lighting, trees
- [x] BiomeGrid (maze regions + Sierpiński + height blend)
- [ ] Optional Hilbert path colouring on power-of-two pads
- [ ] ImGui for seed / biome weights

### Phase 2 – Trees
- [x] Basic L-system trees on high cells
- [ ] Richer 3D rules, growth, interaction

### Phase 3+ …
…

## Next
1. User feedback on biome look
2. Optional Hilbert layer / more palette control
3. Richer tree rules + growth

Update after every meaningful step.
