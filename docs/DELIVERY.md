# Manual Dodging — Delivery contract

## Supported build and dependencies

Windows x64 Steam KCD1 1.9.8. The native plugin checks WHGame.dll SHA-256 `CF9F6DC384EDCF35C20647A912745DDB8ADB5BA65953E329C24E89DD9C4381AA` before enabling. Original game assets are read locally from the game installation; none are included in this repository. Python 3 and MSVC 2022 x64 are required for local builds. The optional bundled loader is Ultimate ASI Loader v10.1.4, x64, with its official MIT license in `source/third_party/`.

## Build

Download the corresponding x64 ZIP from [Ultimate ASI Loader v10.1.4](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v10.1.4). The packager pins the actual `dinput8.dll` SHA-256 and exact license bytes. It does not depend on another mod's checkout.

Run from the repository root in PowerShell, substituting your actual paths:

```powershell
.\tools\Build-Release.ps1 -GameRoot '<game directory>' -LoaderArchive '<x64 loader zip>'
```

If needed, supply `-VcVars '<path to vcvars64.bat>'`. A development-only build uses `-Diagnostics` and does not create distributable ZIPs. The script runs the C++ policy tests, builds the fingerprint-guarded ASI, derives the 42-row directional PTF and 14 one-key localization PAKs, checks package integrity and installer choices, and writes both archives under `output/production/release/`. No built output belongs in Git.

## Package contract

| Archive | Install target | Required contents |
|---|---|---|
| `Manual_Dodging_1.0.0.zip` | Normal KCD1 Mods folder | `mod.manifest`, `Data/manualdodging.pak`, 14 `Localization/*_xml.pak`, installation and changelog |
| `Manual_Dodging_1.0.0_Native.zip` | Game-root Engine Injector | `00 Core/Bin/Win64/manual_dodging.asi`, optional `10 Loader/Bin/Win64/dinput8.dll` and MIT license, FOMOD metadata and Vortex root-deployment marker |

Both archives are required. The split preserves KCD1 Vortex routing between ordinary mods and game-root injectors. Installer pages detect possible loader proxies by 17 common x64 names, recommend installation when none is detected or reuse when one may exist. Proxy filenames are not proof of actual compatibility; users can override the recommendation and must never overwrite a shared or unrelated proxy DLL.

See the exact [installation instructions](../source/INSTALLATION.txt). Diagnostic tooling remains in the source repository and is never part of packages. Do not remove a shared loader another mod needs. No new savegame metadata is deliberately created; full save safety should not be inferred solely from static checks.

## Release verification

Compile with MSVC warnings as errors; run the input/animation/motion policy tests and the template checks. Verify exact package members, manifests, PTF/locale identities, license, XML schema and installer alternatives. Compare output to the previous candidate; note any compiler or ZIP metadata effects separately. Vortex deployment and live gameplay of the final standalone archives require confirmation before marking a public release ready.
