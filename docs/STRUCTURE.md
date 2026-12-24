# Repository structure

One repository owns one independently released mod. A different mod, even for the same game, has its own repository; use repository topics and a portfolio index to group related work.

```text
README.md                 Overview
CONTRIBUTING.md           Development convention and review workflow
docs/
  MASTER.md               Current plan and completed evidence links
  TECHNICAL.md            Verified design and compatibility
  DELIVERY.md             Build, package and release contract
  evidence/               One record per change branch
  templates/EVIDENCE.md  Evidence skeleton
source/                   Actual game data/code/installer source
tools/                    Reproducible build/validation tools
tests/                    Relevant automated tests
publishing/
  text/                   Editable, approved publication text
  images/                 Selected owned publication assets
output/                   Ignored, generated only
```

Game-specific structure belongs under `source/`, not at repository root or under nested project directories. Only create engine-specific modules as needed. Local game references, backups, generated output, and staging data remain outside the versioned project. Publishing content is optional and should never duplicate source or releases.
