# HECKSWARM 10X

A fast-paced DOOM-aesthetic Vampire Survivors-like built in **[Blood](https://github.com/anomalyco/blood)** (`v0.0.20`) supporting **160,000 simultaneous swarming demons**, **rocket launcher explosive knockback with domino bowling physics**, procedural pixel art, and procedural synth audio.

- **Play in Browser (Blood -> WebAssembly + WebGL2):** https://escherize.com/heckswarm/
- **Native macOS Apple Silicon (Multi-core Blood + Raylib 6.2):** https://pubshare.escherize.workers.dev/heckswarm/

## Parallel Architecture (credited to Galdre)

The 160,000-demon engine implements **Galdre's** Hierarchical State Machines + Causal Blast-Radius + Diplomacy simultaneous-intent architecture using Blood's compile-time race-free structured concurrency (`std.tasks.par_for_chunks_mut`):

1. **Conservative Causal Blast-Radius Sectors (Macro HSM):** The `8192×8192` Hell Foundry arena is partitioned into `16×16 = 256` causal sectors (`512×512` each). Every tick, sectors within causal reach of the player, any active rocket blast radius, or any active launched domino wave escalate conservatively to `SECTOR_ACTIVE` (full Micro HSM + fine `256×256` spatial hash). Distant sectors stay in `SECTOR_FLOW` (O(1) macro flow-field steering).
2. **Diplomacy Simultaneous Turns (Lock-Free Parallelism):** Across all Apple Silicon CPU cores (`std.tasks.PoolTasks`), each worker thread receives a compile-time-proven disjoint `mut [EnemyIntent]` chunk and evaluates each demon's 2-level HSM against an immutable snapshot of the world. Demons never mutate neighbors mid-step; instead they write down simultaneous Diplomacy orders (next position/velocity/state plus boundary orders like `BowlingHit { target, vx, vy, dmg }`).
3. **Deterministic Conflict Resolution (Adjudicator):** A fast sequential commit resolves overlapping boundary intents in strict index order—summing and clamping impulses when multiple flying demons slam into the same target in one tick (`diplomacy_conflicts`). Verified bit-for-bit identical between multi-threaded `PoolTasks` and single-threaded `Tasks.Deterministic` in `core/src/sim_tests.blood`.

## Features

- **5 demon archetypes with distinct swarm behaviors:**
  - **Imps:** Boids flocking (separation + alignment) with dual-spiral pincer encirclement; enter frenzy near Barons.
  - **Pinkies:** Glow-telegraph then launch high-speed pack stampedes.
  - **Cacodemons:** Hold an orbital strafing ring and launch toxic plasma fireballs.
  - **Lost Souls:** Flaming skulls weaving in sinusoidal kamikaze flocks.
  - **Barons of Hell:** Armored horde commanders that frenzy nearby Imps and drop mega-XP + Medkits.
- **Explosive Rocket Knockback & Domino Bowling:** Rockets blast radial craters through the horde, sending demons tumbling backward (`STATE_LAUNCHED`) and slamming into demons behind them to transfer momentum and deal chain crush damage.
- **Tactical Zoom (`Scroll` / `Z`):** Zoom smoothly from close-up DOOM action out to a satellite view of tens of thousands of swarming demons parting around rocket shockwaves.
- **Level-up Arsenal:** Heckfire Salvos, Mega Warheads, Cluster Bombs, Super Shotgun cone knockback, Chainsaw Orbitals, BFG-9000 piercing plasma orbs with lightning tendrils, Praetor Boots, and Argent Magnet.
- **Zero External Assets:** 256×256 DOOM pixel-art sprite atlas and 9 crunchy 16-bit PCM synth SFX generated directly in Blood at startup.

## Controls

| Key | Action |
|---|---|
| `WASD` / Arrows | Move |
| Mouse | Aim Rocket Launcher |
| `Scroll` / `Z` | Tactical Zoom (zoom out to admire the 160K swarm!) |
| `TAB` | Toggle Auto-Cluster Aim |
| `SPACE` / `SHIFT` | Shockwave Dash (brief i-frames + radial shove) |
| `H` | Unleash **+15,000 Demon Surge** on demand (up to 160,000!) |
| `G` | Toggle **God Mode** (`IDDQD`, invulnerable + full HP) |
| `1` / `2` / `3` or Click | Pick Level-Up Upgrade |
| `P` / `ESC` | Pause / Resume |
| `M` | Mute / Unmute SFX |

## Credits

- Parallel HSM + Causal Blast-Radius + Diplomacy simultaneous-intent architecture idea: **Galdre**
- Blood FFI pattern inspired by [`spinualexandru/raylib-blood`](https://github.com/spinualexandru/raylib-blood)

## Build from Source (macOS Apple Silicon)

```sh
brew install raylib lld
blood test --engine native
blood build heckswarm.main -o heckswarm
./heckswarm
```

Rebuild the WebAssembly bundle:

```sh
PATH="/opt/homebrew/opt/lld/bin:$PATH" \
  blood build heckswarm_web --emit cdylib --target wasm32-unknown-unknown -o docs/heckswarm.wasm
```
