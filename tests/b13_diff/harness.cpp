// B-13 differential test (cloud, functional): every (mode, mdlen, len 0..700, 2 messages) of
// ref.txt through hash_top; protocol checks; back-to-back messages; random input bubbles;
// cycles per message = iterations of fsm_loop (g_cyc, counted in an instrumented copy).
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include "hash.h"
double g_stall_p = 0.0;
double g_bp_p = 0.0;     // [B-15] output back-pressure (write_nb fails)
long   g_cyc = 0;
static void mk(std::vector<uint8_t> &m, int n, int seed) { m.resize(n); for (int i = 0; i < n; i++) m[i] = (uint8_t)(i * 167 + 13 + 31 * seed); }
static void send(hls::stream<axis64_t> &in, const std::vector<uint8_t> &m, int mdlen, int mode) {
    int n = m.size(), nb = (n + 7) / 8;
#ifdef HASH_INBAND
    axis64_t h; h.data = (uint64_t)(uint32_t)n | ((uint64_t)mdlen << 32) | ((uint64_t)mode << 48); h.keep = 0xFF; h.strb = 0xFF; h.last = (nb == 0); in.write(h);
#endif
    for (int k = 0; k < nb; k++) { axis64_t b; uint64_t d = 0; int c = 0;
        for (int j = 0; j < 8; j++) if (8 * k + j < n) { d |= (uint64_t)m[8 * k + j] << (8 * j); c++; }
        b.data = d; b.keep = (c == 8) ? 0xFF : ((1 << c) - 1); b.strb = b.keep; b.last = (k == nb - 1); in.write(b); }
}
// returns protocol errors; digest into md, status into *st
static int recv(hls::stream<axis64_t> &out, uint8_t *md, int mdlen, int *st) {
    int e = 0, nout = (mdlen + 7) / 8; if (nout > 8) nout = 8;
    for (int k = 0; k < nout; k++) { if (out.empty()) return e + 100;
        axis64_t b = out.read(); uint64_t d = b.data; int nb = (k == nout - 1 && (mdlen & 7)) ? (mdlen & 7) : 8;
        for (int j = 0; j < nb; j++) md[8 * k + j] = (uint8_t)(d >> (8 * j));
        if ((int)b.last != (HASH_DIGEST_TLAST && k == nout - 1)) e++;
        if ((int)b.keep != (nb == 8 ? 0xFF : (1 << nb) - 1)) e++; }
#ifdef HASH_INBAND
    if (out.empty()) return e + 100; axis64_t s = out.read(); *st = (int)(uint64_t)s.data; if (!s.last) e++;
#endif
    return e;
}
static int run(const std::vector<uint8_t> &m, int mdlen, int mode, uint8_t *md, int *st, long *cyc) {
    hls::stream<axis64_t> in, out; send(in, m, mdlen, mode); long c0 = g_cyc;
#ifdef HASH_INBAND
    hash_top(in, out); int e = recv(out, md, mode ? mdlen : 32, st);
#else
    *st = hash_top(in, out, m.size(), mdlen, mode); int e = recv(out, md, mode ? mdlen : 32, st);
#endif
    *cyc = g_cyc - c0; if (!in.empty()) e++; if (!out.empty()) e++; return e;
}
static std::string hex(const uint8_t *d, int n) { std::string s; char b[3]; for (int i = 0; i < n; i++) { snprintf(b, 3, "%02x", d[i]); s += b; } return s; }
int main(int argc, char **argv) {
    g_stall_p = argc > 2 ? atof(argv[2]) : 0.0; g_bp_p = argc > 3 ? atof(argv[3]) : 0.0; srand(1);
    FILE *f = fopen(argv[1], "r"); if (!f) return 2;
    int mode, mdlen, seed, n, fails = 0, cases = 0; char ref[200];
    long cyc_tab[2][5][701] = {};   // [seed][algo][len]
    while (fscanf(f, "%d %d %d %d %199s", &mode, &mdlen, &seed, &n, ref) == 5) {
        std::vector<uint8_t> m; mk(m, n, seed); uint8_t md[64] = {0}; int st = -1; long cyc;
        int e = run(m, mdlen, mode, md, &st, &cyc); int dl = mode ? mdlen : 32; cases++;
        if (e || st != 0 || hex(md, dl) != ref) { if (fails < 10) printf("FAIL mode=%d mdlen=%d seed=%d len=%d e=%d st=%d\n", mode, mdlen, seed, n, e, st); fails++; }
        int a = mode ? (mdlen == 28 ? 0 : mdlen == 32 ? 1 : mdlen == 48 ? 2 : 3) : 4; cyc_tab[seed][a][n] = cyc;
    }
    fclose(f);
    printf("differential: %d cases, %d failures (input stall p = %.2f, output back-pressure p = %.2f)\n", cases, fails, g_stall_p, g_bp_p);
    // back-to-back: two messages in the same input stream (ib: the next header already queued)
    { hls::stream<axis64_t> in, out; std::vector<uint8_t> a, b; mk(a, 137, 0); mk(b, 23, 1);
      send(in, a, 32, 1); send(in, b, 32, 0); uint8_t m1[64], m2[64]; int s1 = -1, s2 = -1, e = 0;
#ifdef HASH_INBAND
      hash_top(in, out); e += recv(out, m1, 32, &s1); hash_top(in, out); e += recv(out, m2, 32, &s2);
#else
      s1 = hash_top(in, out, 137, 32, 1); e += recv(out, m1, 32, &s1); s2 = hash_top(in, out, 23, 32, 0); e += recv(out, m2, 32, &s2);
#endif
      printf("back-to-back: %s\n", (e == 0 && s1 == 0 && s2 == 0 && in.empty()) ? "OK" : "FAIL"); if (e || s1 || s2) fails++; }
    // unsupported mdlen in SHA-3 mode: protocol kept, status bit 1
    { std::vector<uint8_t> m; mk(m, 50, 0); uint8_t md[64]; int st = -1; long c;
      int e = run(m, 20, 1, md, &st, &c);
      printf("mdlen=20 (unsupported): status=%d protocol errors=%d -> %s\n", st, e, (e == 0 && st == HASH_ST_PARAM) ? "OK" : "FAIL"); if (e || st != HASH_ST_PARAM) fails++; }
    if (g_stall_p == 0 && g_bp_p == 0) {
        // cycles: per-block slope and short-message latency (fsm_loop iterations; header excluded)
        const char *nm[5] = {"sha3-224", "sha3-256", "sha3-384", "sha3-512", "ascon"}; int rate[5] = {144, 136, 104, 72, 8};
        for (int a = 0; a < 5; a++) { int r = rate[a], k = 600 / r;
            int ks = (700 - r) / r;
            printf("cycles %-8s: from len 0: C=%.2f | steady (len %d -> %d): C_blk=%.2f | L(64)=%ld\n", nm[a],
                   (cyc_tab[0][a][k * r] - cyc_tab[0][a][0]) / (double)k, r, r + ks * r,
                   (cyc_tab[0][a][r + ks * r] - cyc_tab[0][a][r]) / (double)ks, cyc_tab[0][a][64]); }
    }
    return fails != 0;
}
