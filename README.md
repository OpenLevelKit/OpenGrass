# OpenGrass

OpenGrass is a free MIT grass renderer for Unreal Engine 5.9. Place grass clumps on a grid with reproducible jitter and switch distant patches to view-dependent impostors. Personal and commercial projects are welcome. Sponsorship is optional.

## Geometry

Each clump has 64 curved blades. The authoring tool projects the same 192 triangles onto 64 upper hemisphere views with [OpenImpostor](https://github.com/OpenLevelKit/OpenImpostor). Each two-triangle billboard can sample one cell of that atlas. The source geometry, scatter and bake are original C++ code. No external grass textures are required.

## Tests

Run `./Tools/test.ps1` with PowerShell and MSVC x64 tools to check deterministic placement, partial tiles, invalid inputs, camera projection, hysteresis and geometry. Use `./Tools/bake.ps1 -OpenImpostor ../OpenImpostor` to reproduce the atlas with the public headers from OpenImpostor revision `a22b784e3c9ea42aa1e3d1b27ce76d9c8eda6b0d`. The tool checks every view and its padding before writing raw pixels to the private build folder.

See [contribution guidance](AGENTS.md) and the [MIT license](LICENSE).
