# Metaballs (planned)

Soft implicit surfaces – classic early-CGI / demoscene form. Good fit for
Axioth floating “organisms”, energy nodes, or cave blobs.

## Definition

For points \(p\) and balls with centres \(c_i\), radii \(r_i\):

\[
f(p) = \sum_i \frac{r_i^2}{\|p - c_i\|^2}
\]

(or a polynomial falloff). The surface is the isosurface \(f(p) = T\).

## Implementation options

1. **CPU marching cubes** on a coarse grid around a cluster of balls  
   → triangle mesh, same shader path as trees/landscape. Good for a few
   static or slowly moving blobs.

2. **Raymarched fragment shader**  
   → perfect soft look, no mesh, harder to light consistently with the
   rest of the scene at first.

3. **Hybrid**: low-res MC for collision / shadow proxies, raymarch for
   the visible surface later.

## Suggested first step

- `MetaballField` with a small list of centres + radii
- CPU marching cubes (32³ or so) → `TreeMesh`-like VAO
- Place 2–3 floating clusters in the sky / over the landscape
- Animate centres slowly (sin/cos orbits) for life

Keep the aesthetic geometric and luminous, not organic photorealism.
