# Procedural Generation Ideas – Classic CGI Feel

## 1. Trees – L-systems preferred

L-systems give more flexible, declarative control than a pure recursive geometric generator. Different “species” become different axiom + production rule sets; stochastic rules add variation cheaply; growth can be successive derivation steps.

### Turtle commands (3D)
```
F   draw + move forward
f   move forward (no draw)
+ − yaw left/right
& ^ pitch down/up
\ / roll left/right
|   turn 180°
[ ] push / pop state
```

Extra modules can carry length, radius, color, tropism, etc.

### Pipeline
1. Start with axiom string.
2. Apply production rules for N steps (or until a complexity budget).
3. Interpret the final string with a turtle → produce a list (or hierarchy) of segments:
   ```
   struct Segment {
     vec3  origin;
     quat  orientation;
     float length;
     float radius0, radius1;   // for taper
     int   depth;
     int   parent;             // for hierarchy / shake propagation
   };
   ```
4. Turn segments into geometry (tapered cylinder, faceted prism, or simple box).
5. Keep the segment list for raycasting and interaction.

### Growth animation
- Option A: increase derivation depth over time (new branches appear).
- Option B: parametric growth factor 0→1 that scales length/radius; children appear after parent reaches a threshold.
- Option C: both.

### Interaction
Raycast against capsules derived from the segments. On hit:
- Apply a temporary angular / positional spring offset and propagate a damped version up the parent chain → “shake”.
- Optionally trigger an extra derivation step or a local growth pulse.

### Species examples (classic)
- Simple binary tree
- Sympodial / monopodial patterns
- “Fern-like” or “bush” with higher branching factor
- More geometric / crystalline variants by restricting angles to nice multiples (30°, 45°, 60°)

A pure recursive geometric generator remains useful as a fallback or for very constrained shapes.

## 2. Robots from Primitives

Hierarchical scene graph of unit primitives (box, cylinder, sphere, cone) + transforms.
Simple procedural joint animation (sin/cos or tiny keyframe tables).
Neon edges via second pass or emissive line geometry.
Touch → identify part → react that joint chain + pulse color.

## 3. Tron-style Tanks / Vehicles

Boxy chassis + rotatable turret + barrel (cylinder) + repeated tread segments.
Strong neon edge treatment.
Optional light-trail ribbons.

## 4. Grid World & Environment

- Shader-based infinite grid floor (classic Tron).
- Tunnels: extrude square / hex / circular cross-section along a spline.
- Caves: more varied extrusion or approximated Boolean forms.
- Sky: large slowly rotating polyhedra, distant geometric craft, additive light beams / cones.

## 5. Early technical building blocks

1. Primitive mesh generators → VAO/VBO (box, cylinder, sphere, …)
2. Simple transform hierarchy / scene node (even if just for robots first)
3. Free-fly camera
4. Basic Lambert/Phong + emissive
5. Ray vs capsule / AABB for interaction
6. Time source for animation

Keep the GL feature set inside a GLES2-friendly subset where practical (no geometry shaders required for the core look).
