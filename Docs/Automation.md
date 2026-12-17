# Unreal Engine 5.9 automation

OpenGrass is a free MIT plugin with an editor-only Unreal MCP toolset. Enable the engine's local MCP server in an editor with OpenGrass enabled. Inspect the live schema for `OpenGrassEditor.OpenGrassToolset` in the current session before sending arguments. Keep endpoints and credentials private. See [discovery metadata](mcp-tools.json).

| Tool | Purpose |
| --- | --- |
| ListMeadows | Read component IDs, root counts, tile counts and draw representations in the active editor or Play world. |
| PlanMeadow | Count roots and estimate full blade triangles for a flat plot without loading meshes or changing a world. |
| PreviewMeadow | Create or replace a single transient flat patch outside Play and return its ID and counts. |
| DiscardMeadow | Remove the tool's current preview by matching ID outside Play. Stale IDs leave it intact. |

Start with the first two read-only tools. Use world centimetres and a horizontal camera FOV in degrees. A 23 by 17 grid at full density has 391 roots and a budget of 75,072 blade triangles. A view far enough away uses 782 card triangles for that patch. Estimates assume the supplied meshes and count submitted geometry before visibility tests. Terrain filtering in the host may reduce the actual population.

With permission, call PreviewMeadow with that plot, a 1920 pixel width, an 80 degree horizontal FOV and an eye 450 metres above the centre. Compare the result with an eye 1.8 metres above it. The eye selects the detail level. Move the editor viewport separately to inspect the scene. Replacing a preview changes its ID. Check the returned error field and call DiscardMeadow with the latest ID. No tool saves a level or overwrites a user's grass actor.

Run `./Tools/test_mcp.ps1` after `./Tools/test_engine.ps1`. The smoke test launches a dedicated editor, verifies its loopback session, tries invalid input, compares blade and card counts, rejects a stale ID and discards only its own preview. Keep the private logs local.
