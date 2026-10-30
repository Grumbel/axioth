# Axioth – 1980s/90s Procedural CGI Aesthetic in Real-Time OpenGL

## Vision
Recreate the look and feel of early CGI (Tron, early Pixar, digital effects of the 80s/90s) in a real-time, interactive, explorable OpenGL world (with VR support later).

Key aesthetic goals:
- Geometric primitives, wireframes, flat or simple shaded surfaces
- Procedural generation of trees, robots, tanks, structures
- Grid worlds, neon lines, low-poly but elegant forms
- Large scale: tunnels, caves, flying objects in the sky
- Dynamic & interactive: touch a tree → it shakes / grows new branches
- Not Minecraft-like (no voxel blocks as primary aesthetic)
- Not a game with goals – an explorable art/tech demo world

## Tech Stack
- Language: C++20 / C++23
- Build: CMake + Nix flake (NixOS friendly)
- Window / input / GL context: SDL3
- Graphics: OpenGL 3.3 core (primary) with a GLES 2.0-compatible subset in mind
- Debug UI: Dear ImGui
- Math: glm (planned)
- Later: VR (OpenXR or similar)

## Project Structure (planned)
```
axioth/
├── flake.nix
├── CMakeLists.txt
├── AGENTS.md          # this file – standing rules & overview
├── TODO.md            # current tip, open work, handoff notes
├── LICENSE            # GPLv3+
├── src/
│   ├── main.cpp
│   ├── app/           # SDL window, event loop, GL context
│   ├── render/        # shaders, camera, basic drawing
│   ├── procedural/    # trees (L-systems), robots, tanks, grids…
│   ├── world/         # scene graph / spatial structure, tunnels, sky
│   └── interact/      # raycasts, touch responses
├── assets/            # shaders, maybe simple models later
└── docs/              # deeper design notes + name candidates
```

## Standing Rules
- GPLv3+, REUSE compliant, short SPDX headers on every source file.
- Author: Ingo Ruhnke <grumbel@gmail.com>
- Every commit: `Co-authored-by: Grok <grok@x.ai>`
- Prefer correct design over quick hacks.
- Document plans and outcomes in TODO.md as we go.
- Handover via cumulative git bundles only (see user instructions).
- No parallel histories; each new bundle contains the full stack from the original base.
