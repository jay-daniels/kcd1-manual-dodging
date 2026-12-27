# Manual Dodging — Kingdom Come: Deliverance

Deliberate directional dodging and free backsteps with equipment-dependent behavior.

## Features

- Hold a direction and press Jump to dodge at the native reactive timing.
- Back + Jump attempts a timed dodge first; outside that window it performs a free animated backstep with normal collision and no added invulnerability.
- Equipment-specific dodge windows, backstep distances and playback speed.
- Mutually exclusive blocking and dodging; full free-backstep playback before repeating.
- Optional 12 stamina cost for successful free backsteps (recommended); no additional cost for perfect dodges.
- Improved rear-dodge alignment and synchronization; updated Dodger perk description in all 14 game languages.

## Requirements and installation

Supports the verified Windows x64 Steam KCD1 1.9.8 build. Both Main 1.0.0 and Native 1.0.1 downloads are required; the Native installer offers the optional Ultimate ASI Loader and can reuse an existing compatible loader. Stamina costs are separately selectable in the Native FOMOD. See [installation instructions](source/INSTALLATION.txt).

Manual Dodging is independent of Faster Combat. Gameplay was tested alongside Faster Combat; other mods overriding the same native hooks, rear dodge data or perk text may conflict. A full standalone installation/runtime retest is pending for the 1.0.0 candidate.

## Source and build

The complete native plugin implementation is in [`source/native/`](source/native), with data/localization generation, checks and packaging in [`tools/`](tools). The ASI checks the supported retail WHGame.dll SHA-256 `CF9F6DC384EDCF35C20647A912745DDB8ADB5BA65953E329C24E89DD9C4381AA` before enabling. The native action listener uses the original combat dodge path and the free backstep modifies only scoped animation and player movement requests. Normal collision and actual hit interruption remain engine-owned. No proprietary game files or bundled compiled binaries are stored in the repository.

Requirements for building: Python 3, MSVC 2022 x64 Build Tools, a local supported game installation, and the [Ultimate ASI Loader v10.1.4 x64 ZIP](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v10.1.4). The packager verifies the loader DLL hash before including it. From the repository root in PowerShell, substitute your local paths:

```powershell
.\tools\Build-Release.ps1 -GameRoot '<game directory>' -LoaderArchive '<x64 loader zip>'
```

Use `-VcVars '<path to vcvars64.bat>'` if the default MSVC installation differs. The build runs C++ logic tests, compiles the ASI, derives the directional tuning and all localization patches from the installed game files, and creates the Main and Native archives in `output/production/release/`. A `-Diagnostics` build is available for development and does not create distributable archives.

See [CONTRIBUTING.md](CONTRIBUTING.md) for development and review.

## Credits

[Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) by ThirteenAG. Its [official MIT license](source/third_party/Ultimate_ASI_Loader_LICENSE.txt) is included in the optional loader package.
