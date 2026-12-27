# Contributing

## Development

Use the supported game build listed in the README. Keep changes scoped to the issue being fixed and build against the current source, not a copied release. Follow the language's idioms and existing component boundaries. Prefer verified native APIs and clear ownership of input, animation and movement state. Preserve normal game action handling, collision, saves and unrelated mods. Validate engine hooks against their supported build; fail safely on mismatch.

Create a descriptive branch from `main` and open a draft pull request for implementation changes. Keep commits focused and push tested checkpoints. Explain what changed, the actual verification performed, and any known limitations. `main` is the approved integrated source; merge and release only after maintainer review.

## Checks

```sh
python tools/validate_layout.py
python tools/check_tracked_artifacts.py
python -m unittest discover -s tests -p "test_*.py"
```

For native-only revisions, keep the released Main payload separately and validate the actual Native ZIP using Vortex's XML stream preprocessing and the official FOMOD 5.0 schema (download separately from the schema location declared in ModuleConfig.xml):

```powershell
python tools/Package-Release.py --repack-native '<existing native zip>' '<new native zip>' --native-binary '<newly compiled ASI>'
.\tools\Test-Fomod.ps1 -Archive '<new native zip>' -Schema '<ModConfig5.0.xsd>'
```

Run the native build and C++ tests using the README instructions when relevant. Static checks do not establish gameplay or save compatibility: verify the actual game and mod-manager deployment for runtime or installer changes. Keep diagnostics disabled for distributable packages, preserve shared loaders and include their applicable license notices.

Only commit editable source, reproducible build tools, relevant tests and verified public documentation. Local development notes, reference files, publishing drafts, game originals, logs, saves and generated packages belong outside Git. Do not commit credentials or third-party binaries without a reviewed and documented license exception.
