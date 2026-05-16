# Parallel Pattern Matching on 16-bit Grayscale Images (OpenMP)

A three-way comparison of pattern matching on 16-bit grayscale images: a sequential C baseline and two OpenMP-parallelized variants (static row-wise scheduling vs configurable dynamic scheduling). The project demonstrates how thread-local result storage avoids lock contention and how scheduling choice affects performance under uniform workloads.

![C](https://img.shields.io/badge/C-C99-A8B9CC?logo=c&logoColor=white)
![OpenMP](https://img.shields.io/badge/OpenMP-parallel-FF6F00)
![GCC](https://img.shields.io/badge/Compiler-GCC%2015-4EAA25?logo=gnu&logoColor=white)
![Apple Silicon](https://img.shields.io/badge/Hardware-Apple%20Silicon%208--core-000000?logo=apple&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-green)

---

## Problem

Find every occurrence of two fixed 5×5 patterns (Pattern A — cross-shaped, Pattern B — diagonal) inside a 16-bit grayscale image of arbitrary size. The naive algorithm slides each pattern across every valid position and compares all 25 pixels, recording matches. Because every window check is independent, the workload maps cleanly onto SPMD parallelism.

A small generator (`generate_image.c`) creates synthetic test images and embeds the patterns at known coordinates so correctness can be verified without ambiguity:

- Pattern A at (50, 50), (200, 150), (400, 300)
- Pattern B at (100, 100), (300, 250)

A correct run on the default 512×512 image must report exactly **5 matches**.

## Three Implementations

| Variant | Source | Scheduling | Storage strategy |
|---------|--------|-----------|------------------|
| Sequential | `src/sequential_matcher.c` | — | Single resizable array |
| Parallel — Static | `src/parallel_static.c` | `schedule(static) nowait` | One private array per thread, merged at the end |
| Parallel — Dynamic | `src/parallel_dynamic.c` | `schedule(dynamic, chunk)` (chunk via CLI arg) | Same as static |

The key design choice in the parallel versions is **per-thread private result arrays**. The first naive version used a shared array protected by a lock, but the lock destroyed scaling. Each thread now writes only to its own slot — no atomics, no critical sections — and the small merge step runs once after the parallel region.

## Test Configuration

| Parameter | Values |
|-----------|--------|
| Image sizes | 512×512, 1024×1024, 2048×2048, 4096×4096 |
| Thread counts | 2, 4, 8 |
| Dynamic chunk sizes | 5, 10, 20, 50 rows |
| Hardware | Apple M (8 cores), macOS, GCC 15.0.0 |

Sequential timing uses `clock()` (CPU time); parallel timing uses `omp_get_wtime()` (wall-clock).

## Results

Full numbers and discussion are in [`docs/CMP_641_Final_Report.pdf`](docs/CMP_641_Final_Report.pdf). Headline findings:

- **Per-thread storage > shared storage with locks.** Removing the lock was the single biggest performance win — it eliminated contention entirely and made the code simpler to reason about.
- **All three implementations report identical match sets.** Order differs between parallel variants (expected — non-deterministic thread interleaving), but coordinates are the same.
- **Static scheduling beats dynamic on uniform workloads** in this study. Lower bookkeeping overhead, better cache locality (consecutive rows per thread).
- **Dynamic scheduling pays off when image rows have uneven work** (not the case here, but the comparison is the point of the project). Chunk sizes of 10–20 rows hit the best balance of load-balancing vs scheduling overhead.
- **Parallelization only matters above 512×512.** At that size the per-pixel work doesn't dominate thread-creation and merge overhead; on 2048×2048+ the parallel speedup becomes obvious.

## Build

The project ships with a Makefile. Default compiler is `gcc-15` (Homebrew GCC on macOS) — change `CC=` if you have a different toolchain.

```bash
make all              # Build everything (sequential + both parallel + image generator)

# Or compile individually:
make sequential_matcher
make parallel_static
make parallel_dynamic
make generate_image
```

Manual compile (if you prefer):

```bash
gcc-15 -Wall -O3 -o bin/sequential_matcher src/sequential_matcher.c
gcc-15 -Wall -O3 -fopenmp -o bin/parallel_static  src/parallel_static.c
gcc-15 -Wall -O3 -fopenmp -o bin/parallel_dynamic src/parallel_dynamic.c
```

## Usage

```bash
# 1. Generate a default 512×512 test image with embedded patterns
cd bin
./generate_image

# 2. Sequential baseline (correctness check)
./sequential_matcher

# 3. Static parallel — sweep thread counts
export OMP_NUM_THREADS=2 && ./parallel_static
export OMP_NUM_THREADS=4 && ./parallel_static
export OMP_NUM_THREADS=8 && ./parallel_static

# 4. Dynamic parallel — sweep chunk sizes (default OMP_NUM_THREADS=4)
./parallel_dynamic 5
./parallel_dynamic 10
./parallel_dynamic 20
./parallel_dynamic 50

# 5. Full benchmark suite
cd bin
chmod +x ../src/benchmark.sh
../src/benchmark.sh           # Results in ../results/benchmark_results.txt
```

Makefile shortcuts:

```bash
make test        # Generate image + run sequential
make compare     # Run all three implementations
make clean       # Remove build artifacts and test images
```

## Project structure

```
Parallel-Pattern-Matching-OpenMP/
├── src/
│   ├── generate_image.c              # Synthetic image + pattern generator
│   ├── sequential_matcher.c          # Sequential baseline (correctness reference)
│   ├── parallel_static.c             # OpenMP static-scheduling variant
│   ├── parallel_dynamic.c            # OpenMP dynamic-scheduling variant (chunk size via CLI)
│   ├── generate_test_images.sh       # Generates multi-size image set
│   └── benchmark.sh                  # Sweeps sizes × threads × chunk sizes
├── Makefile                          # Build automation (gcc-15 + -fopenmp)
├── docs/
│   └── CMP_641_Final_Report.pdf
├── LICENSE
└── README.md
```

## Verification

Because every test image has exactly 5 patterns at known coordinates, the test loop verifies correctness by comparing the union of reported coordinates across implementations. Match sets are bit-for-bit identical; only ordering differs (expected for the parallel variants).

## Citation

```
Subasi, M. (2025). Parallel Pattern Matching on 16-bit Grayscale Images Using OpenMP.
CMP641 Software Development for Parallel Computers, Hacettepe University.
```

## Author

**Muhammet Subasi** — Hacettepe University, Department of Computer Engineering
