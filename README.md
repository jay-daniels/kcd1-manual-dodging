# Manual Dodging — Kingdom Come: Deliverance

Deliberate directional dodging and free backsteps with equipment-dependent behavior.

## Features

- Hold a direction and press Jump to dodge at the native reactive timing.
- Back + Jump attempts a timed dodge first; outside that window it performs a free animated backstep with normal collision and no added invulnerability.
- Equipment-specific dodge windows, backstep distances and playback speed.
- Mutually exclusive blocking and dodging; full free-backstep playback before repeating.
- Improved rear-dodge alignment and synchronization; updated Dodger perk description in all 14 game languages.

## Requirements and installation

Supports the verified Windows x64 Steam KCD1 1.9.8 build. Both Main and Native downloads are required; the Native installer offers the optional Ultimate ASI Loader and can reuse an existing compatible loader. See [installation](source/INSTALLATION.txt) and the [delivery contract](docs/DELIVERY.md).

Manual Dodging is independent of Faster Combat. Gameplay was tested alongside Faster Combat; other mods overriding the same native hooks, rear dodge data or perk text may conflict. A full standalone installation/runtime retest is pending for the 1.0.0 candidate.

## Development

[Contributing](CONTRIBUTING.md) · [Development plan](docs/MASTER.md) · [Technical reference](docs/TECHNICAL.md) · [Delivery](docs/DELIVERY.md)

## Credits

[Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) by ThirteenAG. Its [official MIT license](source/third_party/Ultimate_ASI_Loader_LICENSE.txt) is included in the optional loader package.
