---
name: opengrass
description: Plant and verify free MIT grass for Unreal Engine 5.9, test adaptive meadow impostors, connect a walking mask and inspect results with Unreal MCP.
---

# Work with OpenGrass

OpenGrass is free for personal and commercial projects. Keep the MIT notice. No account or sponsorship is required.

1. Read the [setup guide](../../../README.md) for the current project and engine. Confirm the target renderer, horizontal FOV and viewport width. Plan for one active view and use centimetres.
2. Inspect the [tool index](../../../Docs/mcp-tools.json) and current Unreal MCP schemas for `OpenGrassEditor.OpenGrassToolset`. Call ListMeadows and PlanMeadow before edits. Use the [automation guide](../../../Docs/Automation.md) for a temporary preview. Discard only its current ID.
3. Compare Adaptive and Blades at the same seed, eye, grade and density. Verify counts across a moving camera. Report frame times, screen error and coverage with scene and backend. Triangle savings alone cannot establish an FPS gain.
4. With OpenFootpaths, bind both dynamic materials and the ground to one field after planting. Test a worn fork, recovery and a second walk. Keep actor IDs and raw logs out of published samples.
5. Follow [AGENTS.md](../../../AGENTS.md) for checks, integration and the companion website PR. Propose small, tested improvements. Review assets and documentation for privacy.
