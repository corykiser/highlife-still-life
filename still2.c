// still2.c - in-place, multithreaded version of still.c, with optional witness recovery.
//
// Maximum live cells of a still life in an n x n box (dead exterior), rule B<digits>/S23.
//
//   ./still2 <n> <birth digits> [threads]                    -> prints the optimum
//   ./still2 <n> <birth digits> <threads> <ckptdir> <out.rle> -> also writes a witness
//
// Same frontier DP as still.c, but the frontier of L = 2n+2 cells is stored as a
// circular buffer in the bits of the state index: the cell placed at step t lives
// at bit (t mod L), where it replaces the cell placed L steps earlier. A step then
// only mixes the two states that differ in that one bit, so the table is updated
// in place (one array of 2^(2n+2) bytes instead of two) and pairs can be processed
// independently by several threads.
//
// Witness recovery: the table is written to <ckptdir> at the start of every row.
// Backtracking walks the steps in reverse; for each step the table before that
// step is rebuilt from the row checkpoint, and a predecessor state consistent with
// the stored optimum is chosen.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

static int n, L, nthreads;
static unsigned B;
static uint64_t S;
static uint8_t *a;

// masks over k = "placed k steps ago" (k = 0 is the new cell, k = L the cell being replaced),
// exactly as in still.c
static uint64_t m1k[64], m2k, v3k;

typedef struct {
  int j, p, maxbit;
  uint64_t M1, M2, V3; // masks rotated to bit positions, k in 1..L-1
  int m1_0, m1_L;      // does m1 include the new cell / the replaced cell
  int posA1, posA2;    // bit positions of the cells whose rule is checked
} step_t;

static uint64_t rot(uint64_t mk, int t) {
  uint64_t r = 0;
  for (int k = 1; k < L; k++)
    if ((mk >> k) & 1) r |= 1ULL << ((((t - k) % L) + L) % L);
  return r;
}

static step_t mkstep(int t) {
  step_t st;
  int i = t / n, j = t % n;
  st.j = j; st.p = t % L; st.maxbit = (i < n) ? 1 : 0;
  st.M1 = rot(m1k[j], t); st.M2 = rot(m2k, t); st.V3 = rot(v3k, t);
  st.m1_0 = m1k[j] & 1; st.m1_L = (m1k[j] >> L) & 1;
  st.posA1 = (((t - (n + 1)) % L) + L) % L;
  st.posA2 = (((t - n) % L) + L) % L;
  return st;
}

// is the transition (state with bit p cleared = base, replaced cell h, new cell bit) allowed?
static inline int valid(const step_t *st, uint64_t base, int h, int bit) {
  int j = st->j;
  if ((j == 0 || j == n - 1) && bit && (base & st->V3) == st->V3) return 0;
  if (j >= 1) {
    int c = __builtin_popcountll(base & st->M1) + (st->m1_0 ? bit : 0) + (st->m1_L ? h : 0);
    if ((base >> st->posA1) & 1) { if (c != 2 && c != 3) return 0; }
    else if ((B >> c) & 1) return 0;
  }
  if (j == n - 1) {
    int c = __builtin_popcountll(base & st->M2) + bit; // m2 contains k=0, never k=L
    if ((base >> st->posA2) & 1) { if (c != 2 && c != 3) return 0; }
    else if ((B >> c) & 1) return 0;
  }
  return 1;
}

typedef struct { step_t st; uint64_t lo, hi; } job_t;

static void *worker(void *arg) {
  job_t *jb = arg;
  const step_t st = jb->st;
  int p = st.p;
  uint64_t lowmask = (1ULL << p) - 1, pb = 1ULL << p;
  for (uint64_t u = jb->lo; u < jb->hi; u++) {
    uint64_t base = ((u >> p) << (p + 1)) | (u & lowmask);
    uint8_t o0 = a[base], o1 = a[base | pb];
    if (!(o0 | o1)) continue;
    uint8_t r0 = 0, r1 = 0;
    if (o0) {
      if (valid(&st, base, 0, 0)) r0 = o0;
      if (st.maxbit && valid(&st, base, 0, 1)) r1 = o0 + 1;
    }
    if (o1) {
      if (valid(&st, base, 1, 0) && o1 > r0) r0 = o1;
      if (st.maxbit && valid(&st, base, 1, 1) && o1 + 1 > r1) r1 = o1 + 1;
    }
    a[base] = r0; a[base | pb] = r1;
  }
  return NULL;
}

static void do_step(int t) {
  step_t st = mkstep(t);
  uint64_t half = S / 2;
  int nt = nthreads;
  if (half < 4096) nt = 1;
  pthread_t th[256]; job_t jb[256];
  for (int k = 0; k < nt; k++) {
    jb[k].st = st; jb[k].lo = half * k / nt; jb[k].hi = half * (k + 1) / nt;
    if (nt == 1) worker(&jb[k]); else pthread_create(&th[k], NULL, worker, &jb[k]);
  }
  if (nt > 1) for (int k = 0; k < nt; k++) pthread_join(th[k], NULL);
}

static void ckname(char *buf, size_t sz, const char *dir, int row) {
  snprintf(buf, sz, "%s/still2_n%d_row%02d.bin", dir, n, row);
}
static void save(const char *dir, int row) {
  char fn[1024]; ckname(fn, sizeof fn, dir, row);
  FILE *f = fopen(fn, "wb"); if (!f) { perror(fn); exit(1); }
  if (fwrite(a, 1, S, f) != S) { perror("fwrite"); exit(1); }
  fclose(f);
}
static void load(const char *dir, int row) {
  char fn[1024]; ckname(fn, sizeof fn, dir, row);
  FILE *f = fopen(fn, "rb"); if (!f) { perror(fn); exit(1); }
  if (fread(a, 1, S, f) != S) { perror("fread"); exit(1); }
  fclose(f);
}

static double now(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec + ts.tv_nsec * 1e-9; }

int main(int argc, char **argv) {
  if (argc < 3) { fprintf(stderr, "usage: %s n birthdigits [threads [ckptdir out.rle]]\n", argv[0]); return 2; }
  n = atoi(argv[1]); B = 0; for (char *p = argv[2]; *p; p++) B |= 1u << (*p - '0');
  nthreads = argc > 3 ? atoi(argv[3]) : (int)sysconf(_SC_NPROCESSORS_ONLN);
  if (nthreads < 1) nthreads = 1; if (nthreads > 256) nthreads = 256;
  const char *dir = argc > 5 ? argv[4] : NULL, *out = argc > 5 ? argv[5] : NULL;
  if (n < 2 || n > 30) { fprintf(stderr, "n out of range\n"); return 2; }
  L = 2 * n + 2; S = 1ULL << L;
  a = calloc(S, 1); if (!a) { fprintf(stderr, "out of memory\n"); return 1; }
  a[0] = 1; // values are stored as count+1; 0 means unreachable

  for (int j = 0; j < n; j++) {
    uint64_t m = 0;
    if (j >= 1) { m = (1ULL << (2*n+1)) | (1ULL << (2*n)) | (1ULL << n) | 2 | 1;
      if (j >= 2) m |= (1ULL << (2*n+2)) | (1ULL << (n+2)) | 4; }
    m1k[j] = m;
  }
  m2k = (1ULL << (2*n+1)) | (1ULL << (2*n)) | (1ULL << (n+1)) | 2 | 1;
  v3k = 1ULL | (1ULL << n) | (1ULL << (2*n));

  double t0 = now();
  int T = (n + 2) * n;
  for (int t = 0; t < T; t++) {
    if (dir && t % n == 0) save(dir, t / n);
    do_step(t);
    if (t % n == n - 1) { fprintf(stderr, "row %d/%d done, %.1fs\n", t / n + 1, n + 2, now() - t0); }
  }
  int best = 0; uint64_t bs = 0;
  for (uint64_t s = 0; s < S; s++) if (a[s] > best) { best = a[s]; bs = s; }
  printf("n=%d B%s/S23 max=%d\n", n, argv[2], best - 1);
  fflush(stdout);
  fprintf(stderr, "forward pass %.1fs, %d threads, table %.2f GiB\n", now() - t0, nthreads, S / 1073741824.0);
  if (!dir) return 0;

  // ---- backtracking ----
  uint8_t *cell = calloc(T, 1);
  uint64_t s = bs; int v = best;
  for (int t = T - 1; t >= 0; t--) {
    int row = t / n;
    load(dir, row);
    for (int u = row * n; u < t; u++) do_step(u); // table as it was before step t
    step_t st = mkstep(t);
    uint64_t pb = 1ULL << st.p, base = s & ~pb;
    int bit = (s >> st.p) & 1, found = 0;
    if (bit > st.maxbit) { fprintf(stderr, "backtrack: impossible bit at step %d\n", t); return 1; }
    for (int h = 0; h < 2 && !found; h++) {
      uint64_t prev = base | (h ? pb : 0);
      if (a[prev] && a[prev] + bit == v && valid(&st, base, h, bit)) { s = prev; v = a[prev]; found = 1; }
    }
    if (!found) { fprintf(stderr, "backtrack failed at step %d\n", t); return 1; }
    cell[t] = bit;
    if (t % n == 0) fprintf(stderr, "backtracked row %d, %.1fs\n", row, now() - t0);
  }
  if (s != 0 || v != 1) { fprintf(stderr, "backtrack did not end at the empty start state\n"); return 1; }

  FILE *f = fopen(out, "w"); if (!f) { perror(out); return 1; }
  fprintf(f, "#C Still life with %d cells in a %dx%d box, rule B%s/S23\n", best - 1, n, n, argv[2]);
  fprintf(f, "#C Found by still2.c (frontier DP with backtracking)\n");
  fprintf(f, "x = %d, y = %d, rule = B%s/S23\n", n, n, argv[2]);
  for (int i = 0; i < n; i++) {
    int j = 0;
    while (j < n) {
      int c = cell[i * n + j], k = j;
      while (k < n && cell[i * n + k] == c) k++;
      if (!(c == 0 && k == n)) { // drop trailing dead cells
        if (k - j > 1) fprintf(f, "%d", k - j);
        fputc(c ? 'o' : 'b', f);
      }
      j = k;
    }
    fputs(i == n - 1 ? "!\n" : "$\n", f);
  }
  fclose(f);
  fprintf(stderr, "wrote %s, total %.1fs\n", out, now() - t0);
  return 0;
}
