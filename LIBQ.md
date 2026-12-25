# Chocolate Doom's fixed point on libq

The branch `libq` of this fork can compute Doom's 16.16 fixed point and the
geometry of its collisions with [libq](https://github.com/PeterNeiss/libq), a
C++26 library for numbers whose range and step size are part of the type. It is
an experiment and not connected with the Chocolate Doom project. Like Chocolate
Doom, it is under the GPL, version 2 or later.

| File | Replaces |
|---|---|
| [`src/m_fixed_libq.cpp`](src/m_fixed_libq.cpp) | `FixedMul` and `FixedDiv`, which the whole game uses |
| [`src/doom/p_maputl_libq.cpp`](src/doom/p_maputl_libq.cpp) | `P_AproxDistance`, `P_PointOnLineSide`, `P_PointOnDivlineSide`, `P_InterceptVector` |

The types say what the shifts of the C code mean. `FixedMul (dy>>8, dx>>8)`
compares areas in whole square map units, of lengths cut to 1/256:

```cpp
using length = id<"[-32768..32768) 1/65536 [mu] wrap|round_floor">;
using coarse = id<"[-32768..32768) 1/256 [mu] clamp|round_floor">;
using area   = id<"[-2147483648..2147483647] [mu^2] wrap|round_floor">;

const area left = mul<area>(coarse{on.dy}, coarse{dx});
```

## Results

- **Demos.** The three demos of the shareware `DOOM1.WAD` run alike in all 10 996
  tics: a hash of every map object's place, movement and health and of the random
  index agrees with the C build's in each one.
- **Random values.** 100 million of them give the same results as the C code, the
  overflows and `abs (INT_MIN)` included. `FixedDiv (INT_MIN, 0)` divides by zero
  in the C code; here it is the smallest number.
- **Speed.** On random values `FixedMul` takes 0.7 ns and `FixedDiv` 2.2 ns, as in C,
  `P_PointOnLineSide` 1.6 ns (C: 2.9), `P_PointOnDivlineSide` 1.4 ns (3.0) and
  `P_InterceptVector` 3.4 ns (3.8).

## Build and compare

It needs a libq newer than 0.15.0; `CMakeLists.txt` names the commit.

GCC 16, CMake and SDL2:

```bash
cmake -B build -DCMAKE_C_COMPILER=gcc-16 -DCMAKE_CXX_COMPILER=g++-16 \
      -DCMAKE_BUILD_TYPE=Release -DENABLE_LIBQ=ON -DSTATE_TRACE=ON
cmake --build build --target chocolate-doom
STATE_TRACE=libq.txt build/src/chocolate-doom -iwad doom1.wad -timedemo demo1 -nosound
```

A build without `ENABLE_LIBQ` writes the trace of the C code. The first four
columns of both are the same. The fifth is a hash of the picture, which differs
in two or three tics per demo from one run to the next: the melt between two
screens depends on the clock.
