#include "hash.h"
#include <stdio.h>
#include <inttypes.h>

// mode == 0 --> Ascon-Hash256 (SP 800-232)
// mode > 0  --> SHA-3 (FIPS 202), digest length from mdlen

/*
    =====================================================================================
    B-13: one-round-per-cycle core (LOG-017)
    =====================================================================================

    [WAS] b04 (commit 8f23e86, LOG-013..LOG-016)
          - keccakf_asconp12(): rolled round loop, every step (theta, rho_pi, chi, iota,
            diffusion) a rolled loop on the state, INLINE off + one instance
          - sponge = hash_init() -> hash_absorb() -> hash_squeeze(), each with its own loops
          - state in a 2-port memory (no partitioning) -> SHA3-256: 3290 cycles per block,
            Ascon: 449 (cosim, LOG-016); the gap to the reference RTL cores (24 / 13) was in
            the cycles per block, not in the frequency

    [OPT] B-13 = the structure of the high-speed RTL cores (Keccak team, ascon-verilog):
          ONE combinational round + state register + rate buffer, written in plain HLS C++:
          - round_keccak_ascon(): one round of Keccak-f[1600] OR of Ascon-p, the chi layer
            is ONE instance shared by both (Ascon = row 0 of the Keccak chi)
          - hash_sponge(): the whole sponge is ONE loop with PIPELINE II=1 -> one iteration
            = one clock cycle; each iteration runs one phase of a finite-state machine:
                P_LOAD  wait for the message beats of a block          (was: hash_absorb)
                P_XOR   XOR the block (+ padding) into the state        (was: hash_absorb)
                P_PERM  ONE round of the permutation                    (was: keccakf_asconp12)
                P_SQZ   one digest word per cycle                       (was: hash_squeeze)
                P_STAT  status beat (ib version)                        (was: hash_top)
          - state st[25] and rate buffer buf[18]: fully partitioned = registers
          - at most one read of `in` and one write of `out` per cycle (one access site each)
          - the read is non-blocking (read_nb): a blocking read() would stall the whole
            loop when the DMA has no data, rounds included

    Why it is one datapath by construction: round_keccak_ascon() has a single call site,
    inside the pipelined loop, so HLS builds its logic once. [WAS] b04 needed INLINE off +
    one instance for that; [OPT] no ALLOCATION / INLINE off pragma is needed any more.

    Optimization steps (B13_STEP, hash.h): 1 = this structure, 2 = + overlap of load and
    permutation, 3 = + precomputed Ascon initial state, 4 = + absorb XOR fused into round 0.
    Every step-dependent line is marked [OPT] S<n>.
*/

// ----- Helpers -----

// [OPT] B-13: rotation that is also defined for n = 0 (lane 0 of rho): ROTL64(x, 0) would
//       shift by 64, undefined in C. n is always a constant here, so in hardware it is wiring.
static inline uint64_t rotl64(uint64_t x, int n) {

    #pragma HLS INLINE

    return (n == 0) ? x : ((x << n) | (x >> (64 - n)));
}

// ----- Ascon round, split in its three layers (row of 5 lanes x0..x4) -----
// [WAS] B-13: written inline in round_keccak_ascon(), once (row 0)
// [OPT] B-15: helpers on plain 5-lane arrays (copies are wiring, no pointer into the
//       partitioned arrays), so that ASCON_RPC = 2 can chain two rounds on rows 0 and 1 of the chi

// round constant + linear layer before the S-box (input of the chi)
static inline void ascon_pre(const uint64_t x[5], uint64_t z[5], uint8_t rc) {

    #pragma HLS INLINE

    uint64_t x0 = x[0], x1 = x[1], x3 = x[3], x4 = x[4];
    uint64_t x2 = x[2] ^ (uint64_t) rc;

    x0 ^= x4;  x4 ^= x3;  x2 ^= x1;

    z[0] = x0;  z[1] = x1;  z[2] = x2;  z[3] = x3;  z[4] = x4;
}

// linear layer after the S-box + linear diffusion layer (output of the round)
static inline void ascon_post(const uint64_t y[5], uint64_t x[5]) {

    #pragma HLS INLINE

    uint64_t t0 = y[0], t1 = y[1], t2 = y[2], t3 = y[3], t4 = y[4];

    t1 ^= t0;  t0 ^= t4;  t3 ^= t2;  t2 = ~t2;

    x[0] = t0 ^ ROTR64(t0, 19) ^ ROTR64(t0, 28);
    x[1] = t1 ^ ROTR64(t1, 61) ^ ROTR64(t1, 39);
    x[2] = t2 ^ ROTR64(t2,  1) ^ ROTR64(t2,  6);
    x[3] = t3 ^ ROTR64(t3, 10) ^ ROTR64(t3, 17);
    x[4] = t4 ^ ROTR64(t4,  7) ^ ROTR64(t4, 41);
}

// ----- One round of Keccak-f[1600] or Ascon-p (combinational) -----

// [WAS] B-13: ..., bool sha, int r)   [OPT] B-15: ap_uint<5> r (see hash.h)
void round_keccak_ascon(const uint64_t a[25], uint64_t y[25], bool sha, ap_uint<5> r) {

    /*
        [WAS] keccakf_asconp12(st, mode): the WHOLE permutation (12 / 24 rounds) in a rolled
              loop; theta / rho_pi / chi / iota / diffusion read and wrote the shared state
              memory one word at a time (2 accesses per cycle)
        [OPT] B-13: ONE round, from the state a[] to the next state y[]: no memory, no loop
              left in hardware. Called once per cycle by the FSM (phase P_PERM).

        Lanes: a[x + 5y] = A[x, y] (FIPS 202). Ascon uses lanes 0..4 = row y = 0 of the
        Keccak state: x0..x4 of SP 800-232.

        Data flow (one round):
                 a ──► theta ─► rho ─► pi ──┐
                 │                          ├─ mux (row 0 only) ─► chi (5 rows) ─┬─► iota            (SHA-3)
                 └─► Ascon: const + linear ─┘                                    └─► linear + diff.  (Ascon)
        The chi of row 0 is the shared nonlinear layer: Ascon's S-box is linearly equivalent
        to Keccak's chi (pre / post linear layers below), the argument of the thesis.

        [OPT] B-15, ASCON_RPC = 2: a second Ascon round on row 1 of the same chi, fed by the
        output of the first one (rounds 2r and 2r+1 in one cycle):
                 Ascon: const + linear ─► chi row 0 ─► linear + diff. ─► const + linear ─► chi row 1 ─► linear + diff.
        SHA-3 still uses rows 0 and 1 in parallel (one Keccak round): the mode costs a 2:1 mux
        on the 5 lanes of row 1 too, no extra chi. The cost is the path: two Ascon rounds in
        series against one Keccak round, to be measured on the Fmax.
    */

    // inlined into the FSM loop: its loops are then unrolled by the PIPELINE of that loop

    #pragma HLS INLINE

    // rho + pi in "destination" form: lane i of the theta output goes to lane PI_DST[i],
    // rotated left by RHO_ROT[i]. Derived from tiny_sha3's keccakf_piln / keccakf_rotc
    // and checked against FIPS 202 (B[y, 2x+3y] = ROT(A[x,y], r[x,y])).
    // [WAS] rho_pi(): sequential loop with the carried temporary t (B-02, never applied)
    // [OPT] B-13: static form, every lane independent -> constant rotations = wiring
    const int PI_DST[25]  = { 0, 10, 20,  5, 15, 16,  1, 11, 21,  6,  7, 17,  2,
                             12, 22, 23,  8, 18,  3, 13, 14, 24,  9, 19,  4 };
    const int RHO_ROT[25] = { 0,  1, 62, 28, 27, 36, 44,  6, 55, 20,  3, 10, 43,
                             25, 39, 41, 45, 15, 21,  8, 18,  2, 61, 56, 14 };

    // 24 Keccak round constants (iota, lane 0)
    const uint64_t KECCAK_RC[24] = {
        0x0000000000000001, 0x0000000000008082, 0x800000000000808a,
        0x8000000080008000, 0x000000000000808b, 0x0000000080000001,
        0x8000000080008081, 0x8000000000008009, 0x000000000000008a,
        0x0000000000000088, 0x0000000080008009, 0x000000008000000a,
        0x000000008000808b, 0x800000000000008b, 0x8000000000008089,
        0x8000000000008003, 0x8000000000008002, 0x8000000000000080,
        0x000000000000800a, 0x800000008000000a, 0x8000000080008081,
        0x8000000000008080, 0x0000000080000001, 0x8000000080008008
    };

    // 12 Ascon round constants of p12 (added to x2)
    const uint8_t ASCON_RC[12] = { 0xf0, 0xe1, 0xd2, 0xc3, 0xb4, 0xa5, 0x96, 0x87, 0x78, 0x69, 0x5a, 0x4b };

    // constant tables -> constants / small LUT multiplexers, as in b04
    #pragma HLS ARRAY_PARTITION variable=PI_DST    type=complete dim=1
    #pragma HLS ARRAY_PARTITION variable=RHO_ROT   type=complete dim=1
    #pragma HLS ARRAY_PARTITION variable=KECCAK_RC type=complete dim=1
    #pragma HLS ARRAY_PARTITION variable=ASCON_RC  type=complete dim=1

    uint64_t c[5], d[5], b[25];     // column parities, theta effect, chi input

    #pragma HLS ARRAY_PARTITION variable=c type=complete dim=1
    #pragma HLS ARRAY_PARTITION variable=d type=complete dim=1
    #pragma HLS ARRAY_PARTITION variable=b type=complete dim=1

    int x, yy, i;

    // ----- Keccak: theta -----

    theta_c: for (x = 0; x < 5; x++)
        c[x] = a[x] ^ a[x + 5] ^ a[x + 10] ^ a[x + 15] ^ a[x + 20];

    theta_d: for (x = 0; x < 5; x++)
        d[x] = c[(x + 4) % 5] ^ rotl64(c[(x + 1) % 5], 1);

    // ----- Keccak: rho + pi (theta applied on the fly) -----

    rho_pi: for (i = 0; i < 25; i++)
        b[PI_DST[i]] = rotl64(a[i] ^ d[i % 5], RHO_ROT[i]);

    // ----- Ascon: round constant + linear layer before the S-box (row 0) -----
    // [WAS] mode branch of keccakf_asconp12 (same operations, same order)
    // [OPT] B-13: computed in parallel with theta; it replaces row 0 of the chi input only,
    //       so the mode costs one 2:1 mux on 5 lanes in front of chi
    // [OPT] B-15: table index ASCON_RPC * r (first round of the cycle), r < 12 / ASCON_RPC
    //       in Ascon mode; the guard keeps the table index in range in SHA-3 mode

    const ap_uint<6> ia = (ap_uint<6>) r * ASCON_RPC;          // first Ascon round of this cycle

    uint64_t xa[5], za[5];

    #pragma HLS ARRAY_PARTITION variable=xa type=complete dim=1
    #pragma HLS ARRAY_PARTITION variable=za type=complete dim=1

    asc_in: for (i = 0; i < 5; i++) xa[i] = a[i];

    ascon_pre(xa, za, ASCON_RC[ia < 12 ? (int) ia : 0]);

    if (!sha) { asc_row0: for (i = 0; i < 5; i++) b[i] = za[i]; }

    // ----- chi: ONE instance on the 5 rows, row 0 shared by SHA-3 and Ascon -----
    // [WAS] B-13: chi_rows loop on the 5 rows together
    // [OPT] B-15: row 0 first (ASCON_RPC = 2 needs its output for the input of row 1), then
    //       rows 1..4; the logic is the same 25-lane chi, row by row

    chi_row0: for (x = 0; x < 5; x++)
        y[x] = b[x] ^ ((~b[(x + 1) % 5]) & b[(x + 2) % 5]);

#if ASCON_RPC == 2

    // ----- Ascon, second round of the cycle on row 1 (rows 1..4 are free in Ascon mode) -----

    uint64_t y0[5], xb[5], zb[5];

    #pragma HLS ARRAY_PARTITION variable=y0 type=complete dim=1
    #pragma HLS ARRAY_PARTITION variable=xb type=complete dim=1
    #pragma HLS ARRAY_PARTITION variable=zb type=complete dim=1

    asc_mid: for (i = 0; i < 5; i++) y0[i] = y[i];

    ascon_post(y0, xb);                                         // output of round ia
    ascon_pre(xb, zb, ASCON_RC[ia + 1 < 12 ? (int) ia + 1 : 0]);   // input of round ia + 1

    if (!sha) { asc_row1: for (i = 0; i < 5; i++) b[5 + i] = zb[i]; }

#endif

    chi_rows: for (yy = 5; yy < 25; yy += 5)
        chi_lanes: for (x = 0; x < 5; x++)
            y[yy + x] = b[yy + x] ^ ((~b[yy + (x + 1) % 5]) & b[yy + (x + 2) % 5]);

    // ----- output layer -----

    if (sha) {

        // iota
        y[0] ^= KECCAK_RC[r];

    } else {

        // Ascon: linear layer after the S-box, then the linear diffusion layer, into row 0
        // (the Ascon state). Lanes 5..24 keep the (unused) Keccak chi output: no mux on them
        // in Ascon mode, they are cleared by the next SHA-3 init.
        // [OPT] B-15: ASCON_RPC = 2 -> from the chi of row 1 (second round of the cycle)

        uint64_t yo[5], xo[5];

        #pragma HLS ARRAY_PARTITION variable=yo type=complete dim=1
        #pragma HLS ARRAY_PARTITION variable=xo type=complete dim=1

        asc_last: for (i = 0; i < 5; i++) yo[i] = y[5 * (ASCON_RPC - 1) + i];

        ascon_post(yo, xo);

        asc_out: for (i = 0; i < 5; i++) y[i] = xo[i];
    }
}

// ----- The sponge: one FSM in one pipelined loop -----

// FSM phases
// [WAS] B-13: enum phase_t (HLS kept it as a 32-bit register, compared on 32 bits)
// [OPT] B-15: 3-bit codes in an ap_uint<3>; + P_FLUSH (output register emptied before the end)
typedef ap_uint<3> phase_t;

static const int P_LOAD  = 0;   // wait for the message words of a block
static const int P_XOR   = 1;   // XOR the block (+ padding) into the state (S1-S3)
static const int P_PERM  = 2;   // one cycle of the permutation
static const int P_SQZ   = 3;   // digest words
static const int P_STAT  = 4;   // status beat (ib)
static const int P_FLUSH = 5;   // [OPT] B-15: wait until the last output beat has left
static const int P_DONE  = 6;

int hash_sponge(hls::stream<axis64_t> &in, hls::stream<axis64_t> &out,
                int inlen, int mdlen, uint8_t mode, bool ended) {

    /*
        [OPT] B-15 (LOG-020): same datapath as B-13 (state, buffer, round, phases), new control.
        In the RTL of b13-s2 every FSM register was 32 bits (int), the buffer bookkeeping was
        18 signed 32-bit comparators per cycle (k < w, k == pw), the end of the message a
        32-bit comparison on the beat counter, and the output a blocking write: 100 CARRY8 and
        the critical paths of S2 (output register, buffer reset) and of S4 (lane comparators).
          1. exact widths: ap_uint<3> phase, ap_uint<5> r and rw, ap_uint<4> o, ap_uint<30> left
          2. buffer bookkeeping as bit masks (one bit per lane), updated by shifts:
               wpos   one-hot, lane of the next message word   -> write enables, no decoder
               wmask  thermometer, lanes already loaded         -> data mask, no comparator
               pmask  one-hot, lane of the padding byte         -> padding, no comparator
               full   flag, set when lane rw-1 is written
          3. beat counter counting down + flags computed one beat ahead (last_beat, msg_end) and
             sticky error flags (early, late) instead of the 32-bit beat counters b / bt
          4. output from a register (ob, ov) written with write_nb(): the loop never stalls on
             the output (no stall/enable network over the ~3600 registers) and the next beat is
             prepared while the previous one waits for TREADY

        [OPT] B-15b (B15_BUF_IDX = 1): point 2 goes back to indices, on 5 bits: w (words in the
        buffer) and pw (padding lane). Points 1, 3, 4 unchanged. Measured (LOG-020): -156 LUT
        vs the masks at the same Fmax; the extra LUT of B-15 vs B-13 are elsewhere (hash.h).
    */

    // inlined into hash_top: the top is then just this FSM

    #pragma HLS INLINE

    // =================================================================================
    // Parameters and initial state (was: hash_init)
    // =================================================================================

    const bool sha = (mode != 0);

    // rate in 64-bit words
    // [WAS] c->rsiz = (200 - 2 * mdlen) * (!!mode) + 8 * (!mode)   (any mdlen)
    // [OPT] B-13: the four FIPS 202 digests only (the buffer holds at most 18 words);
    //       another mdlen -> HASH_ST_PARAM in the status, rate 9 to stay in range
    // [OPT] B-15: ap_uint<5> (was int)
    ap_uint<5> rw;
    bool par_ok = true;

    if (!sha)              rw = 1;      // Ascon-Hash256: 64-bit rate
    else if (mdlen == 28)  rw = 18;     // SHA3-224: 1152 bit
    else if (mdlen == 32)  rw = 17;     // SHA3-256: 1088 bit
    else if (mdlen == 48)  rw = 13;     // SHA3-384:  832 bit
    else if (mdlen == 64)  rw = 9;      // SHA3-512:  576 bit
    else { rw = 9; par_ok = false; }

    // [OPT] B-15: lane masks of the block, fixed for the whole message (19 bits: lanes 0..18,
    //       lane 18 = "after the last lane" when rw = 18)
    const ap_uint<19> LANE0   = 1;
    const ap_uint<19> last_oh = LANE0 << (int) (rw - 1);  // last lane of the block (SHA-3 pad bit 63, full)
#if B15_BUF_IDX
    const ap_uint<5>  rwm1    = rw - 1;                 // [OPT] B-15b: index of the last lane (full)
#else
    const ap_uint<19> out_oh  = LANE0 << (int) rw;      // first lane after the block
#endif

    // cycles per permutation - 1: SHA-3 24 rounds; Ascon 12 rounds, ASCON_RPC per cycle
    // [WAS] B-13: nr = sha ? 24 : 12 (int), compared with r == nr - 1
    // [OPT] B-15: 5 bits, Ascon 12 / ASCON_RPC cycles
    const ap_uint<5> rlast = sha ? (ap_uint<5>) 23 : (ap_uint<5>) (12 / ASCON_RPC - 1);

    // digest beats (Ascon: 4 x 64 bit), at most HASH_MAX_OUT
    // [WAS] int nout, int orem   [OPT] B-15: 4 and 3 bits
    int nout_i = sha ? ((mdlen + 7) >> 3) : 4;
    if (nout_i > HASH_MAX_OUT) nout_i = HASH_MAX_OUT;
    if (nout_i < 0)            nout_i = 0;
    const ap_uint<4> nout = nout_i;
    const ap_uint<3> orem = sha ? (mdlen & 7) : 0;      // valid bytes of a partial last digest word

    // message beats: ceil(inlen / 8) on 30 bits (inlen = 32-bit unsigned length from the header)
    // [WAS] const int nbeats = (inlen + 7) >> 3   [OPT] B-15: unsigned, 30 bits
    const uint32_t   inlen_u = (uint32_t) inlen;
    const ap_uint<30> nbeats = (ap_uint<30>) (((uint64_t) inlen_u + 7) >> 3);
    const ap_uint<3>  rem    = inlen_u & 7;              // valid bytes in the last beat (0 = full)

    // [WAS] hash_ctx_t H: state in a 2-port memory, shared with the counters
    // [OPT] B-13: state and rate buffer as plain local arrays, one register per word:
    //       a round reads and writes all 25 words in the same cycle

    uint64_t st[25];                // state (Ascon: st[0..4])
    uint64_t buf[HASH_BUF_W];       // rate buffer: message words of the next block

    #pragma HLS ARRAY_PARTITION variable=st  type=complete dim=1
    #pragma HLS ARRAY_PARTITION variable=buf type=complete dim=1

    // [OPT] S3: Ascon-Hash256 initial state = p12(IV || 0^256), a constant
    //       (gen: work/gen_tables.py; checked by the KAT). [WAS] S1-S2: IV, then p12 at runtime
    const uint64_t ASCON_INIT[5] = {
        0x9b1e5494e934d681ULL, 0x4bc3a01e333751d2ULL, 0xae65396c6b34b81aULL,
        0x3c7fd4a4d56a4db3ULL, 0x1a5c464906c5976dULL
    };
    const uint64_t ASCON_HASH_IV = 0x0000080100cc0002ULL;

    #pragma HLS ARRAY_PARTITION variable=ASCON_INIT type=complete dim=1

    // outside the pipelined loop: the UNROLL makes the init one parallel register load

    init_loop: for (int k = 0; k < 25; k++) {

        #pragma HLS UNROLL

        uint64_t v = 0;                                         // SHA-3: all-zero state
        if (!sha && k < 5) v = B13_ASCON_IV ? ASCON_INIT[k]     // [OPT] S3
                                            : (k == 0 ? ASCON_HASH_IV : 0);
        st[k] = v;
    }

    // =================================================================================
    // FSM registers
    // [WAS] B-13: int r, w, pt, b, bt, o (32 bits each), compared on 32 bits every cycle
    // [OPT] B-15: exact widths, bit masks and flags (see the header of this function)
    // =================================================================================

    phase_t     phase;
    ap_uint<5>  r     = 0;          // cycle of the running permutation (0 .. rlast)
#if B15_BUF_IDX
    // [WAS] B-15: wpos / wmask / pmask lane masks   [OPT] B-15b: 5-bit indices (see hash.h)
    ap_uint<5>  w     = 0;          // words in buf[] (block being loaded)          [WAS] B-13: int w
    ap_uint<5>  pw    = 0;          // lane of the padding byte                     [WAS] B-13: pt >> 3
#else
    ap_uint<19> wpos  = LANE0;      // one-hot: lane of the next message word       [WAS] int w
    ap_uint<19> wmask = 0;          // thermometer: lanes already loaded            [WAS] k < w
    ap_uint<19> pmask = LANE0;      // one-hot: lane of the padding byte            [WAS] pt >> 3
#endif
    ap_uint<3>  pb    = 0;          // byte of the padding inside that lane         [WAS] pt & 7
    bool        full  = false;      // the buffer holds rw words                    [WAS] w == rw
    ap_uint<30> left  = nbeats;     // message beats still to come                  [WAS] int b
    bool last_beat = (nbeats == 1);             // the next message beat is the last one
    bool msg_end   = (nbeats == 0) || ended;    // no more message word will arrive
    bool early     = ended && (nbeats != 0);    // TLAST before the end of the message   [WAS] int bt
    bool late      = false;                     // beats after the end of the message (drained)
    bool in_done   = ended;                     // TLAST seen: nothing more to read
    ap_uint<4>  o  = 0;             // digest beats prepared
    bool sqz_perm  = false;         // the running permutation belongs to the squeeze (Ascon)
    bool fin_blk   = false;         // the running permutation absorbs the last block (padding)

    // [OPT] B-15: output register (one beat) and its valid flag
    axis64_t ob;
    bool     ov = false;

    ob.data = 0;  ob.keep = 0xFF;  ob.strb = 0xFF;  ob.last = 0;

    // [WAS] S1-S2, Ascon: hash_init ran p12 on the IV before the first block
    // [OPT] S3: initial state precomputed, the FSM starts by loading the first block
    phase = (!sha && !B13_ASCON_IV) ? P_PERM : P_LOAD;

    fsm_loop: while (phase != P_DONE) {

        // one iteration = one clock cycle: everything below is the combinational logic
        // between the FSM registers; inner loops are unrolled by this PIPELINE

        #pragma HLS PIPELINE II=1

        // report only (latency estimate): 1 .. 33 blocks of a 256-byte message
        #pragma HLS LOOP_TRIPCOUNT min=13 max=512

        // ------------------------------------------------------------------------
        // (0) output: the registered beat leaves when the DMA accepts it
        // [WAS] B-13: out.write(ob) at the end of the cycle, blocking: a full FIFO stalled the
        //       whole loop, rounds included
        // [OPT] B-15: write_nb() of the register; ofree = the register can take a new beat
        // ------------------------------------------------------------------------

        bool sent = false;

        if (ov) sent = out.write_nb(ob);

        bool ofree = !ov || sent;

        if (sent) ov = false;

        // ------------------------------------------------------------------------
        // (1) input: at most one beat per cycle, non-blocking
        // ------------------------------------------------------------------------

        // S4: round 0 of an absorb permutation consumes buf[] -> no write into it that cycle
        bool fuse_now = B13_FUSED_XOR && (phase == P_PERM) && !sqz_perm && (r == 0);

        // phases that accept a beat:
        //   P_LOAD  message words of the current block
        //   P_SQZ   beats after inlen, drained up to TLAST before the status (as b04)
        //   P_PERM  [OPT] S2: the next block is loaded while the rounds run (buffer free)
        bool rd_phase = (phase == P_LOAD) || (phase == P_SQZ) ||
                        (B13_OVERLAP && phase == P_PERM && !fuse_now);

        // [WAS] B-13: need = (b < nbeats) && (w < rw); drain = (b >= nbeats)
        // [OPT] B-15: the same from two flags: a message word needs room, a drained beat does not
        bool rd_en = !in_done && rd_phase && (msg_end || !full);

        axis64_t beat;
        bool got = false;

        if (rd_en) got = in.read_nb(beat);

        if (got) {

            in_done = beat.last;

            if (!msg_end) {

                uint64_t dw = (uint64_t) beat.data;

                if (last_beat && rem != 0) {

                    // last, partial beat: only the first rem bytes belong to the message,
                    // the padding goes right after them, in this lane
                    dw &= (((uint64_t) 1) << (8 * (int) rem)) - 1;
#if B15_BUF_IDX
                    pw    = w;
#else
                    pmask = wpos;
#endif
                    pb    = rem;

                } else {

                    // padding at the start of the next lane (possibly after the block)
#if B15_BUF_IDX
                    pw    = w + 1;
#else
                    pmask = wpos << 1;
#endif
                    pb    = 0;
                }

#if B15_BUF_IDX
                // [WAS] B-15: if (wpos[k]) buf[k] = dw -> 64-bit mux in front of every word
                // [OPT] B-15b: indexed write, decoded into one write enable per word
                //       (w < rw <= 18 here: a message word is read only when the buffer is not full)
                buf[(int) w] = dw;

                full = (w == rwm1);                     // this word fills lane rw-1
                w++;
#else
                // [WAS] B-13: buf[w] = dw   (5-bit index -> 18-way decoder)
                // [OPT] B-15: one-hot write enables, one bit per lane
                buf_write: for (int k = 0; k < HASH_BUF_W; k++)
                    if (wpos[k]) buf[k] = dw;

                full  = ((wpos & last_oh) != 0);       // this word fills lane rw-1
                wmask = wmask | wpos;
                wpos  = wpos << 1;
#endif

                // [WAS] B-13: b++, bt++ and 32-bit comparisons b == nbeats - 1, b < nbeats
                // [OPT] B-15: count down; the flags for the NEXT beat are computed now
                if (beat.last && !last_beat) early = true;     // TLAST before the end
                msg_end   = last_beat || beat.last;
                last_beat = (left == 2);
                left--;

            } else {

                late = true;                // beat beyond inlen: read and discarded
            }
        }

        // [WAS] B-13: blk_ready = (w == rw) || msg_done
        bool blk_ready = full || msg_end;           // buf[] holds a full or the last block

        // ------------------------------------------------------------------------
        // Block to absorb (used by P_XOR, or by round 0 in S4)
        //   the last block = message done and the padding byte falls inside this block;
        //   a block full of message bytes is not the last one: the padding then goes into a
        //   block of its own, as in b04 (a partial last word may still fill the buffer)
        // [WAS] hash_squeeze: st_xor_byte(c->pt, 0x06) / (c->rsiz - 1, 0x80): byte index
        //       -> decoder on 200 bytes of the state
        // [OPT] B-13: word-level padding: lane pw gets the pad byte shifted by 8 * (pt & 7),
        //       lane rw - 1 gets bit 63 (SHA-3); every lane compares its own constant index
        // [OPT] B-15: no comparison at all: every lane reads its own bit of wmask / pmask /
        //       last_oh; fin = message done and the padding lane is not after the block
        //       ([WAS] B-13: pt < 8 * rw)
        // ------------------------------------------------------------------------

        // [OPT] B-15b: padding lane inside the block = 5-bit comparison pw < rw
#if B15_BUF_IDX
        bool     fin  = msg_end && (pw < rw);
#else
        bool     fin  = msg_end && ((pmask & out_oh) == 0);
#endif
        uint64_t padw = ((uint64_t) (sha ? 0x06 : 0x01)) << (8 * (int) pb);

        uint64_t blk[25];

        #pragma HLS ARRAY_PARTITION variable=blk type=complete dim=1

        blk_lanes: for (int k = 0; k < 25; k++) {

            uint64_t v = 0;

            if (k < HASH_BUF_W) {
#if B15_BUF_IDX
                // [OPT] B-15b: k is a constant per lane -> 5-bit comparisons with a constant
                if (k < (int) w)                   v  = buf[k];
                if (fin && k == (int) pw)          v ^= padw;
#else
                if (wmask[k])                      v  = buf[k];
                if (fin && pmask[k])               v ^= padw;
#endif
                if (fin && sha && last_oh[k])      v ^= 0x8000000000000000ULL;
            }

            blk[k] = v;
        }

        // [OPT] B-15: consuming the buffer resets its masks to "empty, padding at lane 0"
        //       (S1-S3 in P_XOR, S4 in round 0); B-15b: its indices w = pw = 0

        // ------------------------------------------------------------------------
        // (2) one FSM phase per cycle
        // ------------------------------------------------------------------------

        switch ((int) phase) {

        case P_LOAD:

            // wait for the block; [OPT] S4: no XOR cycle, round 0 absorbs it
            if (blk_ready) phase = B13_FUSED_XOR ? P_PERM : P_XOR;
            break;

        case P_XOR:

            // S1-S3: absorb = one cycle, then the permutation
            xor_lanes: for (int k = 0; k < 25; k++) st[k] ^= blk[k];

            fin_blk  = fin;
            sqz_perm = false;
            r = 0;
#if B15_BUF_IDX
            w = 0;  pw = 0;  pb = 0;  full = false;       // [OPT] B-15b
#else
            wpos = LANE0;  wmask = 0;  pmask = LANE0;  pb = 0;  full = false;
#endif
            phase = P_PERM;
            break;

        case P_PERM: {

            // ONE cycle of the permutation (one round; Ascon: ASCON_RPC rounds)
            // [OPT] S4: round 0 of an absorb also XORs the block in
            uint64_t a[25], y[25];

            #pragma HLS ARRAY_PARTITION variable=a type=complete dim=1
            #pragma HLS ARRAY_PARTITION variable=y type=complete dim=1

            perm_in: for (int k = 0; k < 25; k++) a[k] = fuse_now ? (st[k] ^ blk[k]) : st[k];

            round_keccak_ascon(a, y, sha, r);

            perm_out: for (int k = 0; k < 25; k++) st[k] = y[k];

            if (fuse_now) {
                fin_blk = fin;
#if B15_BUF_IDX
                w = 0;  pw = 0;  pb = 0;  full = false;       // [OPT] B-15b
#else
                wpos = LANE0;  wmask = 0;  pmask = LANE0;  pb = 0;  full = false;
#endif
            }

            // [WAS] B-13: r == nr - 1 on 32 bits   [OPT] B-15: 5 bits
            if (r == rlast) {

                // end of the permutation
                r = 0;

                if (sqz_perm || fin_blk) {
                    phase = P_SQZ;                                  // digest
                } else if (blk_ready) {
                    phase = B13_FUSED_XOR ? P_PERM : P_XOR;         // [OPT] S2: next block already loaded
                    sqz_perm = false;
                } else {
                    phase = P_LOAD;                                 // S1: always here
                }

            } else {

                r++;
            }
            break;
        }

        case P_SQZ:

            // digest beats only after TLAST (beats beyond inlen are drained first, as b04)
            // [OPT] B-15: a new beat only when the output register is free
            if (in_done && ofree) {

                phase_t end_phase = HASH_DIGEST_TLAST ? P_FLUSH : P_STAT;   // ib: status next

                if (sha) {

                    // [WAS] output_loop over st[0 .. nout-1]
                    // [OPT] B-13: one word per FSM cycle; o < 8 -> st[o & 7] = 8:1 mux
                    // [OPT] B-15: into the output register; 4-bit comparison
                    if (nout == 0) {
                        phase = end_phase;
                    } else {
                        bool lastw = (o == nout - 1);
                        ob.data = st[(int) (o & 7)];
                        ob.keep = (lastw && orem != 0) ? (ap_uint<8>) ((1 << (int) orem) - 1) : (ap_uint<8>) 0xFF;
                        ob.strb = ob.keep;
                        ob.last = HASH_DIGEST_TLAST && lastw;
                        ov = true;
                        o++;
                        if (lastw) phase = end_phase;
                    }

                } else {

                    // Ascon: 4 rate words, p12 between them (squeeze 1..4 of b04)
                    // [OPT] B-15: the word leaves from the register while the next p12 runs
                    bool lastw = (o == 3);
                    ob.data = st[0];
                    ob.keep = 0xFF;
                    ob.strb = 0xFF;
                    ob.last = HASH_DIGEST_TLAST && lastw;
                    ov = true;
                    o++;
                    if (lastw) {
                        phase = end_phase;
                    } else {
                        phase = P_PERM;  sqz_perm = true;  r = 0;
                    }
                }
            }
            break;

        case P_STAT:

            // [OPT] B-04 (ib): status beat with TLAST closes the S2MM transfer
            // [WAS] B-13: bt != nbeats   [OPT] B-15: sticky flags early / late
            if (ofree) {
                ob.data = (uint64_t) (((early || late) ? HASH_ST_LEN : 0) | (par_ok ? 0 : HASH_ST_PARAM));
                ob.keep = 0xFF;
                ob.strb = 0xFF;
                ob.last = 1;
                ov = true;
                phase = P_FLUSH;
            }
            break;

        case P_FLUSH:

            // [OPT] B-15: end only when the last beat has left the output register
            if (ofree) phase = P_DONE;
            break;

        default:
            break;
        }
    }

    // [WAS] return (b == nbeats) ? 0 : 1;   (hash_absorb)
    // [OPT] B-13: + HASH_ST_PARAM   [OPT] B-15: from the sticky flags
    return ((early || late) ? HASH_ST_LEN : 0) | (par_ok ? 0 : HASH_ST_PARAM);
}

#ifdef HASH_INBAND

void hash_top(hls::stream<axis64_t> &in, hls::stream<axis64_t> &out) {

    /*
        [OPT] B-04: in-band version of the IP (CTRL=ib), no AXI4-Lite.

        Suggested by the supervisors: the uniss_dma driver (mdc-suite) only drives the AXI DMA,
        so the IP must be configured and started through the data streams alone, like VPA_IP.
          - ap_ctrl_none: free-running, the IP restarts by itself and waits on the header beat
            (no ap_start / ap_done; in the block design only ap_clk, ap_rst_n and the 2 streams)
          - header = first beat of `in`: inlen | mdlen | mode (layout in hash.h, HDR_* macros)
          - status = one extra beat after the digest, with TLAST (0 = OK, bits in hash.h);
            the S2MM transfer is therefore digest bytes + 8
        Software sequence: MM2S buffer = header (8 bytes) + message -> start S2MM (digest + 8)
        and MM2S (8 + inlen bytes) -> wait S2MM idle -> status = last 8 bytes.
        Co-simulation: allowed for ap_ctrl_none because all ports are hls::stream (UG1399).

        [WAS] B-04: hash_init + hash_absorb + hash_squeeze + status beat written here
        [OPT] B-13: header read here, everything else in the FSM (hash_sponge, inlined);
              interface, header and status beat unchanged
    */

    #pragma HLS INTERFACE mode=axis         port=in
    #pragma HLS INTERFACE mode=axis         port=out
    #pragma HLS INTERFACE mode=ap_ctrl_none port=return

    // header beat: parameters of the message that follows (blocking: nothing else to do)
    axis64_t hdr = in.read();
    uint64_t h   = (uint64_t) hdr.data;

    // TLAST on the header: no message beat follows
    hash_sponge(in, out, HDR_INLEN(h), HDR_MDLEN(h), HDR_MODE(h), hdr.last);
}

#else   // lite (b03 interface)

int hash_top(hls::stream<axis64_t> &in, hls::stream<axis64_t> &out, int inlen, int mdlen, uint8_t mode) {

    /*
        This is the top-level interface (the IP), lite version.
        Data on AXI4-Stream (connected to an AXI DMA: MM2S -> in, out -> S2MM),
        scalars and block control (ap_start/ap_done/ap_return) on AXI4-Lite.

        Software sequence: write inlen, mdlen, mode -> ap_start -> DMA S2MM (digest) and
        MM2S (message, ceil(inlen/8) beats) -> wait ap_done -> ap_return: 0 = OK, bits in hash.h.

        [WAS] B-04: hash_init + hash_absorb + hash_squeeze called here
        [OPT] B-13: the FSM (hash_sponge, inlined); interface unchanged
    */

    #pragma HLS INTERFACE mode=axis      port=in
    #pragma HLS INTERFACE mode=axis      port=out
    #pragma HLS INTERFACE mode=s_axilite port=inlen
    #pragma HLS INTERFACE mode=s_axilite port=mdlen
    #pragma HLS INTERFACE mode=s_axilite port=mode
    #pragma HLS INTERFACE mode=s_axilite port=return

    // [WAS] b04: //#pragma HLS ARRAY_PARTITION variable=H.st ... (candidate, left disabled)
    // [OPT] B-13: done inside hash_sponge (st, buf: complete)

    // empty message: no DMA transfer, nothing to read (ended = true, as b04)
    return hash_sponge(in, out, inlen, mdlen, mode, ((inlen + 7) >> 3) == 0);
}

#endif  // HASH_INBAND
