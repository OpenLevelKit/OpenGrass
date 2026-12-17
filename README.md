# OpenGrass

OpenGrass is a free MIT grass renderer for Unreal Engine 5.9. Place grass clumps on a grid with reproducible jitter and switch distant patches to view-dependent impostors. Personal and commercial projects are welcome. Sponsorship is optional.

[Play the Pinewater meadow](https://openlevelkit.dev/play/pinewater/?scene=meadow) · [Unreal MCP tools](Docs/Automation.md) · [Agent skill](.agents/skills/opengrass/SKILL.md) · [License](LICENSE)

![GrassLab showing nearby blades and distant patches on a rolling hillside](Docs/Images/GrassLab.webp)

## Try GrassLab

Use Unreal Engine 5.9, a compatible C++ toolchain and PowerShell 7 on Windows. Set `UE_59_ROOT` to the directory containing `Engine` if needed.

```powershell
git clone https://github.com/OpenLevelKit/OpenGrass.git
cd OpenGrass
$UE = & ./Tools/engine.ps1
$Game = (Resolve-Path ./GrassLab.uproject).Path
& "$UE/Engine/Build/BatchFiles/Build.bat" GrassLabEditor Win64 Development "-Project=$Game" -WaitMutex
& "$UE/Engine/Binaries/Win64/UnrealEditor.exe" $Game -game
```

The [sample](Source/GrassLab/GrassLabMode.cpp) grows 39,936 clumps on a rolling surface when play starts. The entry map is empty until then. Press **Space** to glide, **W** to hold the wind still and **H** to hide the controls. **1**, **2** and **3** select Adaptive, Blades or Cards. Press **I** to see which clumps use cards. The counter includes clumps behind the camera.

## Use the plugin

1. Copy [Plugins/OpenGrass](Plugins/OpenGrass) into your C++ project's `Plugins` folder. Enable OpenGrass and rebuild the editor target. For packaged builds, include `/OpenGrass/Meadow` under **Additional Asset Directories to Cook**. The plugin ships with its own meshes, atlas and materials. The other OpenLevelKit plugins are optional.
2. Add an **Open Grass** component to a stationary actor. On Begin Play call **Plant Flat** with an **Open Grass Plot** centered in world coordinates. Start with 64 × 64 cells spaced 72 cm apart. For a height field, use **Plant Heights** with one world Z value per candidate, indexed by `y * columns + x`. Check each return value.
3. Call **Update View** immediately after planting, then when the camera moves, its horizontal FOV in degrees changes, the viewport width changes or you choose another detail mode. The component has no tick. Placement and the first update happen on the game thread. Call **Get Grass Counts** to check the result and **Clear Meadow** to remove it.
4. In C++, add `OpenGrass` to your module dependencies and include [OpenGrassComponent.h](Plugins/OpenGrass/Source/OpenGrass/Public/OpenGrassComponent.h). Use `PlantOnSurface` to sample at the jittered XY, change world Z and scale, or reject sites such as water. A plot accepts up to 2,048 cells per side and 262,144 candidates total before filtering.

### Add a living trail

[Pinewater Valley](https://github.com/OpenLevelKit/Showcase/blob/main/Source/Pinewater/ValleyGrass.cpp) combines OpenGrass with OpenWater, OpenImpostor and OpenFootpaths. It samples the bank triangles, excludes the river and rock and uses `UpdateWithPolicy` with `OpenImpostor::UseImpostor`. Press **5** there and send walkers with **N**. Press **L** to force cards while the path heals.

Bind the ground and both dynamic grass materials to the same [OpenFootpaths](https://github.com/OpenLevelKit/OpenFootpaths) field after every successful planting. For example, with a configured field and planted component use the following in your setup code.

```cpp
const bool bReady = Field->BindMaterial(Ground)
    && Field->BindMaterial(Grass->GetGrassMaterial(false))
    && Field->BindMaterial(Grass->GetGrassMaterial(true));
if (!bReady) return false;
```

Both grass materials read `FootpathBounds` and `FootpathMask` at the root. Record grounded segments and advance recovery on the field. The field updates the texture while the instances keep their original positions. Set the scalar `Wind` on both materials or `Highlight` on the card material to inspect detail changes.

## Geometry

Each clump has 64 curved blades. The authoring tool projects the same 192 triangles onto 64 upper hemisphere views with [OpenImpostor](https://github.com/OpenLevelKit/OpenImpostor). Each two-triangle billboard can sample one cell of that atlas. The source geometry, scatter and bake are original C++ code. No external grass textures are required.

The two instanced mesh batches switch in tiles of up to 8 × 8 cells. The default thresholds enter cards at 32 projected pixels or less and return to blades at 40 or more. Between them the last choice wins. Stable per-cell seeds keep adjacent plants in place when one is excluded. Only switching tiles move between batches.

This experimental version targets a fixed world and one active perspective view. It uses ordinary instanced meshes. It does not provide collision, landscape streaming, per-eye LOD or a grass shadow pass. The nearest-view atlas and abrupt tile switches can show differences at grazing angles. Wind and mask response are visual. A smaller triangle count can still cost more time with masked overdraw. Use the [paired valley benchmark](https://github.com/OpenLevelKit/Showcase#measuring-grass) on your own target.

## Tests

Run `./Tools/test.ps1` with PowerShell and MSVC x64 tools to check deterministic placement, partial tiles, invalid inputs, camera projection, hysteresis and geometry. Use `./Tools/bake.ps1 -OpenImpostor ../OpenImpostor` to reproduce the atlas with the public headers from OpenImpostor revision `a22b784e3c9ea42aa1e3d1b27ce76d9c8eda6b0d`. The tool checks every view and its padding before writing raw pixels to the private build folder.

With a Windows editor, D3D12 and Python 3.10+ run the following from the repository root.

```powershell
python -m pip install pillow
python Tools/tool_index.py
./Tools/test_engine.ps1
./Tools/capture.ps1
./Tools/test_mcp.ps1
```

The capture test compares six full-HD frames. With wind held still, it uses the blue highlight to isolate distant pixels and compares adaptive grass against full blades. In one Windows D3D12 run, 18,816 clumps kept blades and 21,120 used cards. The mean absolute RGB difference at highlighted pixels was 3.18 out of 255. This is a fixed camera image check. It does not measure motion artifacts or timing.

### Rebuild the original assets

Use a disposable project copy with the editor target built. Run the bake script above first. Run each commandlet in a separate process and stop on any error. The first writes the atlas and both meshes, the second rebuilds the two grass materials and the last is only for the sample ground. Review asset metadata and rerun the image tests before copying changes back.

```powershell
$Editor = "$UE/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
$Script = (Resolve-Path ./Tools/build_materials.py).Path
& $Editor $Game -run=OpenGrassBake -unattended -NullRHI
& $Editor $Game -run=pythonscript "-script=$Script" -unattended -AllowCommandletRendering
& $Editor $Game -run=pythonscript "-script=$Script" -GrassLabSoil -unattended -AllowCommandletRendering
```

See [contribution guidance](AGENTS.md) and the [MIT license](LICENSE).
