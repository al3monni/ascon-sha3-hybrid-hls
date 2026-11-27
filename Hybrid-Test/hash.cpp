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

// ----- One round of Keccak-f[1600] or Ascon-p (combinational) -----

void round_keccak_ascon(const uint64_t a[25], uint64_t y[25], bool sha, int r) {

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

    if (!sha) {

        uint64_t x0 = a[0], x1 = a[1], x3 = a[3], x4 = a[4];
        uint64_t x2 = a[2] ^ (uint64_t) ASCON_RC[r < 12 ? r : 0];   // r < 12 in Ascon mode

        x0 ^= x4;  x4 ^= x3;  x2 ^= x1;

        b[0] = x0;  b[1] = x1;  b[2] = x2;  b[3] = x3;  b[4] = x4;
    }

    // ----- chi: ONE instance on the 5 rows, row 0 shared by SHA-3 and Ascon -----

    chi_rows: for (yy = 0; yy < 25; yy += 5)
        chi_lanes: for (x = 0; x < 5; x++)
            y[yy + x] = b[yy + x] ^ ((~b[yy + (x + 1) % 5]) & b[yy + (x + 2) % 5]);

    // ----- output layer -----

    if (sha) {

        // iota
        y[0] ^= KECCAK_RC[r];

    } else {

        // Ascon: linear layer after the S-box, then the linear diffusion layer (row 0).
        // Lanes 5..24 keep the (unused) Keccak chi output: no mux on them in Ascon mode,
        // they are cleared by the next SHA-3 init.

        uint64_t t0 = y[0], t1 = y[1], t2 = y[2], t3 = y[3], t4 = y[4];

        t1 ^= t0;  t0 ^= t4;  t3 ^= t2;  t2 = ~t2;

        y[0] = t0 ^ ROTR64(t0, 19) ^ ROTR64(t0, 28);
        y[1] = t1 ^ ROTR64(t1, 61) ^ ROTR64(t1, 39);
        y[2] = t2 ^ ROTR64(t2,  1) ^ ROTR64(t2,  6);
        y[3] = t3 ^ ROTR64(t3, 10) ^ ROTR64(t3, 17);
        y[4] = t4 ^ ROTR64(t4,  7) ^ ROTR64(t4, 41);
    }
}

// ----- The sponge: one FSM in one pipelined loop -----

enum phase_t { P_LOAD, P_XOR, P_PERM, P_SQZ, P_STAT, P_DONE };

int hash_sponge(hls::stream<axis64_t> &in, hls::stream<axis64_t> &out,
                int inlen, int mdlen, uint8_t mode, bool ended) {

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
    int  rw;
    bool par_ok = true;

    if (!sha)              rw = 1;      // Ascon-Hash256: 64-bit rate
    else if (mdlen == 28)  rw = 18;     // SHA3-224: 1152 bit
    else if (mdlen == 32)  rw = 17;     // SHA3-256: 1088 bit
    else if (mdlen == 48)  rw = 13;     // SHA3-384:  832 bit
    else if (mdlen == 64)  rw = 9;      // SHA3-512:  576 bit
    else { rw = 9; par_ok = false; }

    const int nr     = sha ? 24 : 12;           // rounds per permutation
    int       nout   = sha ? ((mdlen + 7) >> 3) : 4;    // digest beats (Ascon: 4 x 64 bit)
    if (nout > HASH_MAX_OUT) nout = HASH_MAX_OUT;
    const int orem   = sha ? (mdlen & 7) : 0;   // valid bytes of a partial last digest word
    const int nbeats = (inlen + 7) >> 3;        // beats carrying the message: ceil(inlen / 8)
    const int rem    = inlen & 7;               // valid bytes in the last beat (0 = full)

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
    // =================================================================================

    phase_t phase;
    int  r   = 0;           // round counter of the running permutation
    int  w   = 0;           // words in buf[] (block being loaded)
    int  pt  = 0;           // byte position of the padding inside that block
    int  b   = 0;           // message beats received (<= nbeats)
    int  bt  = 0;           // all beats received (message + drained), for the length check
    int  o   = 0;           // digest beats sent
    bool sqz_perm = false;  // the running permutation belongs to the squeeze (Ascon)
    bool fin_blk  = false;  // the running permutation absorbs the last block (padding)
    bool in_done  = ended;  // TLAST seen: nothing more to read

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

        bool need  = (b < nbeats) && (w < rw);      // room for one more message word
        bool drain = (b >= nbeats);                 // beat beyond inlen: read and discard
        bool rd_en = !in_done && rd_phase && (need || drain);

        axis64_t beat;
        bool got = false;

        if (rd_en) got = in.read_nb(beat);

        if (got) {

            bt++;
            in_done = beat.last;

            if (b < nbeats) {

                uint64_t dw = (uint64_t) beat.data;

                if (b == nbeats - 1 && rem != 0) {

                    // last, partial beat: only the first rem bytes belong to the message
                    dw &= (((uint64_t) 1) << (8 * rem)) - 1;
                    pt = 8 * w + rem;           // padding right after the message

                } else {

                    pt = 8 * (w + 1);           // padding at the start of the next word
                }

                // [WAS] c->st[w] ^= d: XOR straight into the state (no buffer)
                // [OPT] B-13: into the buffer: the state may be busy with the rounds (S2)
                buf[w] = dw;
                w++;
                b++;
            }
        }

        bool msg_done  = (b == nbeats) || in_done;  // no more message word will arrive
        bool blk_ready = (w == rw) || msg_done;     // buf[] holds a full or the last block

        // ------------------------------------------------------------------------
        // Block to absorb (used by P_XOR, or by round 0 in S4)
        //   the last block = message done and the padding byte falls inside this block
        //   (pt < rate in bytes); a block full of message bytes is not the last one: the
        //   padding then goes into a block of its own, as in b04
        //   (a partial last word may still fill the buffer: w == rw does not mean "full")
        // [WAS] hash_squeeze: st_xor_byte(c->pt, 0x06) / (c->rsiz - 1, 0x80): byte index
        //       -> decoder on 200 bytes of the state
        // [OPT] B-13: word-level padding: lane pw gets the pad byte shifted by 8 * (pt & 7),
        //       lane rw - 1 gets bit 63 (SHA-3); every lane compares its own constant index
        // ------------------------------------------------------------------------

        bool     fin  = msg_done && (pt < 8 * rw);
        int      pw   = pt >> 3;
        uint64_t padw = ((uint64_t) (sha ? 0x06 : 0x01)) << (8 * (pt & 7));

        uint64_t blk[25];

        #pragma HLS ARRAY_PARTITION variable=blk type=complete dim=1

        blk_lanes: for (int k = 0; k < 25; k++) {

            uint64_t v = 0;

            if (k < HASH_BUF_W) {
                if (k < w)                         v  = buf[k];
                if (fin && k == pw)                v ^= padw;
                if (fin && sha && k == rw - 1)     v ^= 0x8000000000000000ULL;
            }

            blk[k] = v;
        }

        // ------------------------------------------------------------------------
        // (2) one FSM phase per cycle
        // ------------------------------------------------------------------------

        bool     emit = false;      // one digest / status beat this cycle
        axis64_t ob;

        ob.data = 0;  ob.keep = 0xFF;  ob.strb = 0xFF;  ob.last = 0;

        switch (phase) {

        case P_LOAD:

            // wait for the block; [OPT] S4: no XOR cycle, round 0 absorbs it
            if (blk_ready) phase = B13_FUSED_XOR ? P_PERM : P_XOR;
            break;

        case P_XOR:

            // S1-S3: absorb = one cycle, then the permutation
            xor_lanes: for (int k = 0; k < 25; k++) st[k] ^= blk[k];

            fin_blk  = fin;
            sqz_perm = false;
            w = 0;  pt = 0;  r = 0;
            phase = P_PERM;
            break;

        case P_PERM: {

            // ONE round per cycle; [OPT] S4: round 0 of an absorb also XORs the block in
            uint64_t a[25], y[25];

            #pragma HLS ARRAY_PARTITION variable=a type=complete dim=1
            #pragma HLS ARRAY_PARTITION variable=y type=complete dim=1

            perm_in: for (int k = 0; k < 25; k++) a[k] = fuse_now ? (st[k] ^ blk[k]) : st[k];

            round_keccak_ascon(a, y, sha, r);

            perm_out: for (int k = 0; k < 25; k++) st[k] = y[k];

            if (fuse_now) { fin_blk = fin;  w = 0;  pt = 0; }

            if (r == nr - 1) {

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
            if (in_done) {

                phase_t end_phase = HASH_DIGEST_TLAST ? P_DONE : P_STAT;    // ib: status next

                if (sha) {

                    // [WAS] output_loop over st[0 .. nout-1]
                    // [OPT] B-13: one word per FSM cycle; o < 8 -> st[o & 7] = 8:1 mux
                    if (o < nout) {
                        emit = true;
                        ob.data = st[o & 7];
                        ob.keep = (o == nout - 1 && orem != 0) ? (ap_uint<8>) ((1 << orem) - 1) : (ap_uint<8>) 0xFF;
                        ob.strb = ob.keep;
                        ob.last = HASH_DIGEST_TLAST && (o == nout - 1);
                    }
                    o++;
                    if (o >= nout) phase = end_phase;

                } else {

                    // Ascon: 4 rate words, p12 between them (squeeze 1..4 of b04)
                    emit = true;
                    ob.data = st[0];
                    ob.last = HASH_DIGEST_TLAST && (o == 3);
                    o++;
                    if (o == 4) {
                        phase = end_phase;
                    } else {
                        phase = P_PERM;  sqz_perm = true;  r = 0;
                    }
                }
            }
            break;

        case P_STAT:

            // [OPT] B-04 (ib): status beat with TLAST closes the S2MM transfer
            emit = true;
            ob.data = (uint64_t) ((bt != nbeats ? HASH_ST_LEN : 0) | (par_ok ? 0 : HASH_ST_PARAM));
            ob.last = 1;
            phase = P_DONE;
            break;

        default:
            break;
        }

        // ------------------------------------------------------------------------
        // (3) output: at most one beat per cycle (single write site)
        // ------------------------------------------------------------------------

        if (emit) out.write(ob);
    }

    // [WAS] return (b == nbeats) ? 0 : 1;   (hash_absorb)
    // [OPT] B-13: + HASH_ST_PARAM
    return (bt != nbeats ? HASH_ST_LEN : 0) | (par_ok ? 0 : HASH_ST_PARAM);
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
