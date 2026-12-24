# Manual Dodging - Technical reference

The x64 ASI verifies the exact retail WHGame.dll SHA-256 before hooking the local combat input listener, native dodge-window getters, skeleton animation start and living physics movement. Native addresses/ABI are documented in the source and [technical verification](evidence/EV-001-source-import.md). No game binary is supplied or modified on disk. Native pointer identity is resolved on each relevant input or motion event.

Free Back+Jump first dispatches the native timed dodge; only if not admitted, an original stance/weapon-matched clip plays in the FullBody overlay with native fade-out over the intact guard. An accepted free animation receives a player-only smooth horizontal velocity envelope; collision and true hit/stagger remain native. The repeat gate uses authored clip duration/playback speed on input edges, not polling. Block input is mutually exclusive with both native and free dodge; suppressed press/hold/release are paired and no late block is queued.

Equipment groups: one-handed without shield 1.8 m / 1.25x / 0.80 timing modifier, longsword 1.5 m / 1.38x / 0.72, shield or polearm 1.2 m / 1.50x / 0.65. Actual displacement can be lower due to collision or native interruption. Native reactive dodge playback is unchanged.

The data PAK changes precisely 42 stock rear-dodge type25 rows; the 14 localization PAKs change one existing perk description each, no new perk or persistent buff. No Savegame metadata is deliberately created. Faster Combat 1.3.0 modifies only type14/55 in its perfect-block PTF variants, no overlap with this mod. Other mods changing type25 rows, native hooks, or the same perk description may conflict.

Diagnostics are compile-time opt-in (`MANUAL_DODGING_DIAGNOSTICS`) and excluded from normal release builds. Only startup status is output to the debugger in release. The one startup timer is removed once initialization succeeds or times out; no recurring gameplay polling.
