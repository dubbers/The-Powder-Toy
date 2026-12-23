# Benchmark results

Frame time in milliseconds, lower is better. Measured on 2026-12-23.

- **master**: `b3e723a7`
- **before**: `daa4fb72`, the first round of optimisations
- **after**: `eae00984`, this round

| Scene | master | before | after | after vs before | after vs master |
|---|--:|--:|--:|--:|--:|
| empty | 0.86 | 0.88 | **0.68** | −23% | **−21%** |
| powder | 13.22 | 10.85 | **9.73** | −10% | **−26%** |
| water | 19.58 | 17.27 | **15.03** | −13% | **−23%** |
| gas | 9.14 | 8.57 | **5.39** | −37% | **−41%** |
| solid_heat | 16.90 | 11.71 | **10.26** | −12% | **−39%** |
| fire | 11.83 | 9.63 | **8.50** | −12% | **−28%** |
| photons | 4.94 | 4.10 | **3.47** | −15% | **−30%** |
| newtonian | 6.39 | 5.64 | **5.10** | −10% | **−20%** |
| ambient_heat | 12.81 | 11.49 | **10.00** | −13% | **−22%** |
| all_elements | 44.53 | 40.46 | **40.88** | +1% | **−8%** |
| reactions | 47.43 | 45.18 | **44.34** | −2% | **−7%** |
| legacy | 13.36 | 13.12 | **12.18** | −7% | **−9%** |
| newton_aheat | 13.96 | 12.55 | **11.74** | −6% | **−16%** |
| grav_radial | 18.89 | 16.52 | **15.55** | −6% | **−18%** |
| grav_custom | 12.52 | 11.09 | **10.18** | −8% | **−19%** |
| grav_off | 8.24 | 7.07 | **6.45** | −9% | **−22%** |
| water_equal | 12.94 | 11.70 | **10.16** | −13% | **−21%** |
| mixed | 12.08 | 10.87 | **9.46** | −13% | **−22%** |

**Simulation results are identical** in all 18 scenes: the state hash after 150 frames is the same for all three versions.

`all_elements` and `reactions` barely change from this round. They are stress tests that pack in as many different
reactions as possible, so there is little idle work to skip. Differences of 1-2% are within noise.

## What each step contributed

Change in frame time relative to the step before it. Each column is a separate timing run, so they don't add up
exactly to the table above. A dash means not measured.

| Step | empty | powder | water | gas | solid_heat | fire | mixed |
|---|--:|--:|--:|--:|--:|--:|--:|
| 1. Vorticity once per cell; O2 looks for fire first | −23% | – | −1% | −35% | – | −3% | −3% |
| 2. Same idea for H2, CO2, WTRV, WATR, FIRE, PLSM, LAVA | 0% | – | −4% | −2% | – | −1% | −4% |
| 3. Fewer heat and transition checks per particle | – | −4% | −7% | −1% | −6% | −4% | −4% |
| 4. Air on another thread during the pmap rebuild | 0% | −5% | −2% | – | −6% | −5% | −2% |

## Tried and rejected

| Idea | Outcome |
|---|---|
| Prefetching the neighbours of upcoming particles | 11-16% slower in scenes with particles |
| Compact table of heat properties | no clear gain |
| Link-time optimisation (`-Dlto=true`) | no gain, and **changes simulation results** in 12 of 15 scenes |

The last one is because the game is built with `-ffast-math`, which lets the compiler reorder float arithmetic. The
static release builds made by CI do use LTO, so they may not behave exactly like the builds measured here.

## Method

- AMD EPYC 7763 virtual machine (4 threads), Linux, GCC 13.3, release build without LTO
- 22 frames per scene after 10 warm-up frames, 4 rounds with the order of versions alternating; each frame counts with
  its fastest time over all rounds
- Simulation only, no rendering
- ThreadSanitizer found no data races in the 8 scenes it was run on
- Not covered: Lua scripts, real saves, other compilers and platforms

See [README.md](README.md) for how to run this yourself.
