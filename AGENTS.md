# Contributing to OpenGrass

OpenGrass is free MIT software for Unreal Engine 5.9. Changes from people and AI agents are welcome. Preserve licenses and use public APIs and original or redistributable assets.

- Keep the runtime independent of editor modules. Keep the scatter model portable. Use centimetres for distances, horizontal field of view in degrees and pixels for projected sizes. Test invalid input, boundaries, determinism and transitions.
- Inspect both the blade and impostor paths at the same camera. Compare against identical roots. Include scene, backend, resolution, frame times and limitations with performance claims. Count triangles separately from timing. Do not commit raw logs, hardware identifiers, personal paths, credentials or build outputs.
- Follow the tests and asset regeneration steps in README.md. Update the relevant guides and agent skill. Check editor tool schemas in Unreal MCP. Keep reads separate from world edits.
- For each change, including internal work, check the OpenLevelKit/Showcase integration. Pin the tested public revision in Dependencies.json, verify a fresh assembly and run its native and browser regressions. Keep unreleased pins local.
- Include the integration in a single companion documentation PR targeting OpenLevelKit/OpenLevelKit on main. Follow the separate website checkout's AGENTS.md and README.md. Review all assets, tests and public text for privacy. Report the PR link and coverage. Only publish, merge or deploy when authorized.
