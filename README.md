# atom-sim

Interactive hydrogen orbital visualizer written in C++17 and OpenGL.

The program samples points from hydrogen wavefunction probability densities and renders them as a 3D point cloud. It supports single orbitals, weighted superpositions, phase coloring, time evolution, and ASCII PLY export.

## Features

- Hydrogen orbitals for `n = 1..7`
- One to four simultaneous states with configurable weight and phase
- Density and phase color modes
- Time-evolving interference for superpositions
- Interactive camera and keyboard controls
- ASCII PLY point-cloud export
- Command-line and interactive configuration

## Build

Requirements:

- CMake
- A C++17 compiler
- OpenGL
- GLFW
- GLEW
- GLM

On macOS with Homebrew:

```bash
brew install cmake glfw glew glm
./build.sh
```

The build script prefers the arm64 Homebrew CMake when present.

## Run

Interactive prompt:

```bash
./build/atom_sim
```

Command-line examples:

```bash
./build/atom_sim --n 3 --l 2 --m 1 --samples 100000
./build/atom_sim --state 2,1,0,1,0 --state 3,2,1,0.8,1.2 --palette ice --phase-view
./build/atom_sim --state 4,3,2 --samples 50000 --export cloud.ply --no-grid
```

## Controls

- Left drag: orbit camera
- Right drag / Shift + drag: pan
- Scroll: zoom
- `w/s`: increase/decrease `n` (state 1)
- `e/d`: increase/decrease `l` (state 1)
- `r/f`: increase/decrease `m` (state 1)
- `t/g`: increase/decrease sample count
- `c`: cycle palette
- `v`: toggle density/phase view
- `p`: pause/play time evolution
- `h`: toggle grid
- `space`: toggle auto-rotation
- `1-4`: presets
- `5`: 2p + 3d superposition demo
- `q` / `Esc`: quit

## Documentation

See [docs/atom_sim_manual.pdf](docs/atom_sim_manual.pdf) for a detailed explanation of the physics, sampling pipeline, rendering path, and code structure.

## Credits

This project was inspired by Kavan's project, "Simulating Atoms in C++" (Atoms):
https://github.com/kavan010/Atoms

The implementation, structure, and feature set in this repository were developed independently. Credit is given to Kavan's original work for the inspiration and for demonstrating the core idea of visualizing atomic orbitals in C++.
