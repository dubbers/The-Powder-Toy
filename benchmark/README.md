# Simulation benchmark

Runs the simulation without a window over a set of fixed scenes, and compares two versions of the code for
speed and for identical results. Linux only. Needs the game's build dependencies and FFTW; `profile.sh` also needs
`perf` and sudo; `ccache` is used if present.

    ./build.sh                                build the current source as ./bench
    ./bench.sh                                run every scene once
    ./bench.sh --save /abs/path/file.cps      run a real save

Latest results: [RESULTS.md](RESULTS.md)

## Comparing against another version

    git worktree add --detach /tmp/tpt-base master
    SRC=/tmp/tpt-base BUILD=build-base OUT=bench.baseline ./build.sh
    ./build.sh
    ./compare.py                              one to two minutes
    ./compare.py --only water --rounds 15     closer look at one scene

`STATE DIFFERS` means the simulation no longer behaves exactly as before. `BASE=` and `NEW=` pick other binaries in
this folder.

Close the game and other busy programs while timing. Timings from different machines are not comparable.

## Profiling

    ./profile.sh water
