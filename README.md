# Maximum density still lifes in HighLife (B36/S23), boxes 2x2 to 15x15

A small computed table: the largest number of live cells in a pattern that is
stable under the HighLife cellular automaton rule and fits in an n x n box,
with every cell outside the box dead.

## Result

| n  | Conway's Life (B3/S23), known | HighLife (B36/S23), computed here |
|----|-------------------------------|-----------------------------------|
| 2  | 4   | 4   |
| 3  | 6   | **5**   |
| 4  | 8   | 8   |
| 5  | 16  | 16  |
| 6  | 18  | 18  |
| 7  | 28  | 28  |
| 8  | 36  | 36  |
| 9  | 43  | **42**  |
| 10 | 54  | 54  |
| 11 | 64  | 64  |
| 12 | 76  | 76  |
| 13 | 90  | 90  |
| 14 | 104 | **100** |
| 15 | 119 | **116** |

HighLife sequence for n = 2..15: 4, 5, 8, 16, 18, 28, 36, 42, 54, 64, 76, 90, 100, 116.

In this range the extra HighLife birth rule (a dead cell with 6 live
neighbours is born) lowers the maximum at n = 3, 9, 14 and 15 (by 1, 1, 4 and 3 cells). For
n = 2, 4..8 and 10..13 the two rules give the same value.

## Status and caveats

- This is a computation, not a proof in closed form, and it has not been
  independently reviewed.
- Patterns achieving the HighLife optimum are included for n = 3, 9, 14 and 15
  only (see `patterns/`). For the other sizes only the count was computed. Each
  pattern is one optimum chosen by the backtracking; optima are not unique.
- n = 16 and above were not computed: the table alone would need 16 GiB or more.

## Prior work

Earlier computations reported by confocaloid (January 2025) and roee.s (May 2026)
in the [ConwayLife HighLife thread](https://conwaylife.com/forums/viewtopic.php?start=200&t=2332)
address the same finite-square problem. The integer-programming results agree with
our frontier dynamic program for n = 13–15. The published patterns for n = 16
and 17 contain 132 and 148 live cells, respectively; their stability has been
independently verified, but their optimality has not been independently
established here. Our n = 14 and 15 witnesses are distinct from the corresponding
published patterns under translations, rotations, and reflections. This
repository provides an independent computational reproduction using a different
algorithm, rather than claiming discovery of the finite-square maxima.

Related prior work: R. Bosch, [“Maximum density stable patterns in variants of
Conway's game of Life”](https://digitalcommons.oberlin.edu/faculty_schol/2378/),
Operations Research Letters (2000), which treats infinite patterns in HighLife
and may include small finite cases. The Life column is
[OEIS A055397](https://oeis.org/A055397).

## Method

The problem is a constraint optimization on a grid where each constraint
touches a 3x3 neighbourhood. `still.c` sweeps the grid cell by cell and keeps,
for every possible state of the last 2n+2 cells (the frontier), the best count
reachable. This is frontier dynamic programming, also known as bucket
elimination or max-plus tensor network contraction. It covers all 2^(n*n)
fillings exactly, in time about n^2 * 2^(2n+3) and memory 2 * 2^(2n+2) bytes.

Stability conditions checked:

- a live cell has 2 or 3 live neighbours
- a dead cell does not have a neighbour count in the birth set (3 for Life;
  3 or 6 for HighLife), including the dead cells just outside the box

`still2.c` is the same dynamic programme with the frontier stored as a circular
buffer in the bits of the state index, so a step only mixes pairs of states that
differ in one bit. That allows the table to be updated in place (one array of
2^(2n+2) bytes instead of two) and the pairs to be split across threads
(pthreads). It can also recover a pattern: it saves the table at the start of
every row, then walks the steps backwards, rebuilding the table before each step
from the row checkpoint and picking a predecessor consistent with the optimum.

## Patterns

RLE files for one optimal HighLife still life each:

| n  | cells | file |
|----|-------|------|
| 3  | 5   | `patterns/highlife_n3.rle`  |
| 9  | 42  | `patterns/highlife_n9.rle`  |
| 14 | 100 | `patterns/highlife_n14.rle` |
| 15 | 116 | `patterns/highlife_n15.rle` |

`check_pattern.py` is a separate checker that shares no code with the solvers.
It parses the RLE, checks the pattern fits the box and has the stated count, and
applies one generation of the rule in the RLE header on an unbounded grid, so
births outside the box are caught too. All four files pass.

## Verification

- With birth set {3}, the program reproduces the known Life values for every
  n from 2 to 14.
- With birth set {3,6}, it agrees with `brute_force.c`, an independent
  exhaustive search, for n = 2..5.
- `still2.c` prints the same value as `still.c` for every n from 2 to 12 under
  both rules, and reproduces the table rows for n = 13 and 14 (n = 14 Life and
  HighLife, n = 13 both).
- n = 15 was computed with `still2.c` only. Its Life value, 119, matches
  A055397; the HighLife run was started only after that check passed.
- The n = 3, 9, 14 and 15 HighLife counts are each confirmed from below by a
  pattern that passes `check_pattern.py`.

## Runs

Machine: Apple M5, 10 cores (4 performance + 6 efficiency), 16 GB RAM, macOS.
Compiler: Apple clang 21 (invoked as `gcc`), `-O3 -march=native`. Wall times,
`still2` with 10 threads unless noted; logs for the n = 14 witness run and the
n = 15 runs are in `logs/`.

| n  | rule | program | result | wall time | peak memory |
|----|------|---------|--------|-----------|-------------|
| 9  | B3, B36 | `still` (1 thread) | 43, 42 | under 1 s each | 2 MB |
| 12 | B3, B36 | `still` (1 thread) | 76, 76 | 6.6 s each | 128 MB |
| 13 | B3  | `still2` | 90  | 6.5 s  | 0.25 GiB |
| 13 | B36 | `still2` | 90  | 4.8 s  | 0.25 GiB |
| 14 | B3  | `still2` | 104 | 28 s   | 1 GiB |
| 14 | B36 | `still2`, with witness | 100 | 23 s forward, 176 s total | 1 GiB + 16 GiB disk |
| 15 | B3  | `still2` | 119 | 122 s  | 4 GiB |
| 15 | B36 | `still2`, with witness | 116 | 146 s forward, 1423 s total | 4 GiB + 68 GiB disk |

n = 16 needs a 16 GiB table even in place, which is all of this machine's RAM,
so it was not attempted.

## Reproduce

```sh
gcc -O3 -march=native -o still still.c
./still 9 36     # n = 9, birth on 3 or 6  -> max=42
./still 9 3      # n = 9, Conway's Life    -> max=43

gcc -O3 -o brute_force brute_force.c
./brute_force 5 36

gcc -O3 -march=native -o still2 still2.c -lpthread
./still2 15 3            # Life, n = 15      -> max=119
./still2 15 36           # HighLife, n = 15  -> max=116
./still2 15 36 8         # third argument: number of threads (default: all cores)

# optimum plus a witness pattern; /tmp/ckpt gets (n+2) * 2^(2n+2) bytes of checkpoints
mkdir -p /tmp/ckpt
./still2 14 36 10 /tmp/ckpt patterns/highlife_n14.rle
rm /tmp/ckpt/*.bin

python3 check_pattern.py patterns/highlife_n14.rle 14 100   # file, n, expected count
```

Arguments are the box size and the birth digits; survival is fixed at 2 or 3.
With `still`, n = 14 needs about 2 GB of memory and n = 15 about 8 GB. With
`still2`, memory is half that: 1 GiB for n = 14, 4 GiB for n = 15, 16 GiB for
n = 16.
