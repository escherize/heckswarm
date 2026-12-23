# HECKSWARM

A fast-paced DOOM-aesthetic Vampire Survivors-like built in **[Blood](https://github.com/anomalyco/blood)** (`v0.0.20`) with **100x swarming enemies (up to 16,000+ simultaneous demons)**, **rocket launcher explosive knockback with domino bowling physics**, procedural pixel art, and procedural synth audio.

- **Play in Browser (Blood -> WebAssembly + WebGL2):** https://escherize.github.io/heckswarm/
- **Native macOS Apple Silicon (Blood + Raylib 6.2):** https://pubshare.escherize.workers.dev/heckswarm/

## Features

- **16,000-demon spatial-hash swarm engine** in pure Blood (`core/`): zero per-frame allocations, O(N) 128×128 uniform grid (~3.6 ms/frame for 10,000 active demons in native Blood).
- **5 demon archetypes with distinct swarm behaviors:**
  - **Imps:** Boids flocking (separation + alignment) with dual-spiral pincer encirclement; enter frenzy near Barons.
  - **Pinkies:** Glow-telegraph then launch high-speed pack stampedes.
  - **Cacodemons:** Hold an orbital strafing ring and launch toxic plasma fireballs.
  - **Lost Souls:** Flaming skulls weaving in sinusoidal kamikaze flocks.
  - **Barons of Hell:** Armored horde commanders that frenzy nearby Imps and drop mega-XP + Medkits.
- **Explosive Rocket Knockback & Domino Bowling:** Rockets blast radial craters through the horde, sending demons tumbling backward (`STATE_LAUNCHED`) and slamming into demons behind them to transfer momentum and deal chain crush damage.
- **Level-up Arsenal:** Heckfire Salvos, Mega Warheads, Cluster Bombs, Super Shotgun cone knockback, Chainsaw Orbitals, BFG-9000 piercing plasma orbs with lightning tendrils, Praetor Boots, and Argent Magnet.
- **Zero External Assets:** 256×256 DOOM pixel-art sprite atlas and 9 crunchy 16-bit PCM synth SFX generated directly in Blood at startup.

## Controls

| Key | Action |
|---|---|
| `WASD` / Arrows | Move |
| Mouse | Aim Rocket Launcher |
| `TAB` | Toggle Auto-Cluster Aim |
| `SPACE` / `SHIFT` | Shockwave Dash (brief i-frames + radial shove) |
| `H` | Unleash **+1,500 Demon Surge** on demand (up to 16,000!) |
| `1` / `2` / `3` or Click | Pick Level-Up Upgrade |
| `P` / `ESC` | Pause / Resume |
| `M` | Mute / Unmute SFX |

## Workspace Layout

- `core/` (`heckswarm_core`): 100% pure portable Blood simulation, spatial grid, procedural DOOM atlas, and PCM synth SFX.
- `raylib/` (`raylib`): macOS Raylib 6.2 FFI bindings + batched `rlgl` renderer (inspired by [`spinualexandru/raylib-blood`](https://github.com/spinualexandru/raylib-blood)).
- `game/` (`heckswarm`): Native macOS desktop binary.
- `web/` (`heckswarm_web`): Freestanding `wasm32-unknown-unknown` `--emit cdylib` exports (118 KB `.wasm`, zero host imports, zero `std.Unsafe`, using `std.hot` handle storage).
- `docs/`: GitHub Pages static bundle (`index.html` WebGL2 instanced renderer + `heckswarm.wasm`).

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
