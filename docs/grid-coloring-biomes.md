# Grid Coloring & Biomes via L-systems

Functional pipeline for going beyond a plain chequerboard. Combine multiple
L-system-derived fields into distinct biomes on the Sentinel-style heightmap.

## Pipeline

```
[Axiom & Rules] ──( Iterative Rewriting )──> [Symbol String]
                                                    │
                                           ( Turtle Interpreter )
                                                    ▼
[Grid Color / State] <──( Coordinate Mapping )── [Path / Coordinates]
```

### Stage A – Grammar Expansion
Axiom + production rules, parallel substitution each generation. Complexity
grows exponentially without hard-coded coordinates.

### Stage B – Turtle Interpretation
State: position (x, z) on the discrete grid, heading θ (usually 90° steps),
stack for `[` `]`.  
`F` steps and marks a cell; `+`/`-` turn; `[`/`]` branch.

### Stage C – Grid State Mapping
From the sequence of visited cells assign:
- **Sequence order** (`path_t` ∈ [0,1]) – gradient or repeating palette along the path
- **Recursion / branch depth** – hierarchical colour tiers
- **Branch identity** – which arm of the maze touched the cell first → region id
- **Exclusion mask** (Sierpiński-style) – void / background cells

## Pattern profiles

| Pattern | Function | Colour use |
|---------|----------|------------|
| **Sierpiński carpet** | Recursive 3×3 exclusion (center empty) | Binary or depth-of-exclusion tiers |
| **Hilbert curve** | Space-filling 1D→2D bijection on 2ⁿ grids | Smooth gradient / rainbow along visit order |
| **Orthogonal branching maze** | Stack-based multi-path exploration | Region clusters (crystal / tissue / biome) |

## Combining into biomes

Final cell colour is a blend of several fields, for example:

```
biome_id   = region_id  (from maze first-touch)
path_mod   = path_t     (from visit order or Hilbert index)
height_mod = height / max_height
mask       = sierpinski_excluded ? darken : identity

palette[biome_id] → base RGB
modulate by path_mod (subtle shift) and height_mod (lighter on peaks)
apply mask
optional residual chequer at very low weight for structure
```

Typical classic-CGI palettes (muted, neon-adjacent):
- 0 Teal / cyan (default “grid sea”)
- 1 Violet / magenta
- 2 Amber / gold
- 3 Soft green / phosphor
- 4 Deep blue / void edge

Height remains geometric (truncated pyramids); colour is the biome layer on top.

## Implementation notes (Axioth)

- `BiomeGrid` holds per-cell: `region`, `path_t`, `depth`, `excluded`
- Generators: `fill_branching_maze`, `fill_sierpinski_mask`, optional Hilbert on power-of-two pads
- `HeightmapMesh::build` reads `BiomeGrid` + height to pick vertex colours
- Seeds keep everything deterministic and tweakable later via ImGui
