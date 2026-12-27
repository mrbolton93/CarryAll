# CarryAll development guidelines

- Preserve working gameplay behavior, original weapon identity, and VISE ABI 1.1 compatibility.
- Obtain approval before changing established architecture or expanding the agreed scope. Prefer small, targeted patches.
- Do not edit the game, launcher or SDK. Build versioned ASIs locally; user deploys manually.
- Keep native calls on the registered gameplay callback; validate signatures, handle identity, return status and effects. Do not assume mock behavior proves live behavior.
- Keep test doubles confined to tests/mock. Update the default INI comments and README for approved configuration changes.
- Keep SDK, game files, external references, personal logs, inventory snapshots, builds, backups and generated releases out of Git.
- Update the changelog, roadmap and API verification notes with actual test outcomes.
