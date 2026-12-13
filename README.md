# Maximum density still lifes in HighLife (B36/S23), boxes 2x2 to 14x14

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

HighLife sequence for n = 2..14: 4, 5, 8, 16, 18, 28, 36, 42, 54, 64, 76, 90, 100.

In this range the extra HighLife birth rule (a dead cell with 6 live
neighbours is born) lowers the maximum at n = 3, 9 and 14 only.

## Status and caveats

- This is a computation, not a proof in closed form, and it has not been
  independently reviewed.
- Novelty is unknown. Two web searches did not turn up a table of finite-box
  values for HighLife. Related prior work: R. Bosch, "Maximum density stable
  patterns in variants of Conway's game of Life", Operations Research Letters
  (2000), which treats infinite patterns in HighLife and may include small
  finite cases. The Life column is OEIS A055397.
- The program records only the optimal count, not a pattern that achieves it.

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

## Verification

- With birth set {3}, the program reproduces the known Life values for every
  n from 2 to 14.
- With birth set {3,6}, it agrees with `brute_force.c`, an independent
  exhaustive search, for n = 2..5.

## Reproduce

```sh
gcc -O3 -march=native -o still still.c
./still 9 36     # n = 9, birth on 3 or 6  -> max=42
./still 9 3      # n = 9, Conway's Life    -> max=43

gcc -O3 -o brute_force brute_force.c
./brute_force 5 36
```

Arguments are the box size and the birth digits; survival is fixed at 2 or 3.
n = 14 needs about 2 GB of memory and a few minutes; n = 15 would need about
8 GB.
