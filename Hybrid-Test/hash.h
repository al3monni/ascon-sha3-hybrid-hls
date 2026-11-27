#ifndef HASH_H
#define HASH_H

#include <stddef.h>
#include <stdint.h>

// [OPT] B-03: AXI4-Stream ports. hls::stream + ap_axiu (TDATA/TKEEP/TSTRB/TLAST) are C++
//       Vitis HLS types: they are the reason the Hybrid sources moved to C++.
#include "hls_stream.h"
#include "ap_axi_sdata.h"

// One AXI4-Stream beat = one 64-bit state word: data (TDATA), keep/strb (byte valid), last (TLAST).
// Byte order (as the AXI DMA packs memory): message byte 8*k + n in TDATA[8n+7 : 8n] of beat k,
// i.e. little-endian, the same lane order as the state words (FIPS 202, SP 800-232).
typedef ap_axiu<64, 0, 0, 0> axis64_t;

// [OPT] B-04: two control versions of the same core, selected at compile time
//       (Tcl flow: CTRL=lite | ib, see scripts/hls/run_point.tcl):
//
//   default (lite)  b03 interface: inlen / mdlen / mode and block control (ap_ctrl_hs) on
//                   AXI4-Lite, ap_return = status (0 = OK, 1 = TLAST did not match inlen)
//   HASH_INBAND (ib) no AXI4-Lite (suggested by the supervisors for the uniss_dma driver,
//                   which only drives the AXI DMA): ap_ctrl_none (free-running IP, like VPA),
//                   parameters in the FIRST 64-bit beat of `in` (header), status in ONE extra
//                   beat after the digest (TLAST moves from the last digest beat to it)
//
// Header beat (TDATA, little-endian in memory = bytes 0..7 of the MM2S buffer):
//   [31:0] inlen (message bytes) | [47:32] mdlen (digest bytes) | [55:48] mode | [63:56] 0
//   TLAST on the header only when no message beat follows (inlen = 0).
// Status beat (TDATA): 0 = OK, 1 = TLAST did not match inlen (same meaning as ap_return).
// [OPT] B-13: + bit 1 (value 2) = unsupported mdlen in SHA-3 mode. The rate buffer holds at
//       most 18 words (SHA3-224), so only the four FIPS 202 digests are accepted:
//       mdlen = 28 / 32 / 48 / 64 bytes. With another mdlen the stream protocol stays the same
//       (input drained up to TLAST, ceil(mdlen/8) digest beats, at most 8, then the status)
//       but the digest is meaningless. Ascon ignores mdlen (always 32 bytes), as before.
#define HDR_INLEN(h)  ((int)     (uint32_t)  ((h)        & 0xFFFFFFFFULL))
#define HDR_MDLEN(h)  ((int)     (uint32_t) (((h) >> 32) & 0xFFFFULL))
#define HDR_MODE(h)   ((uint8_t) (uint32_t) (((h) >> 48) & 0xFFULL))

#define HASH_ST_LEN   1         // TLAST did not match inlen
#define HASH_ST_PARAM 2         // [OPT] B-13: unsupported mdlen (SHA-3 mode)

#ifdef HASH_INBAND
#define HASH_DIGEST_TLAST 0     // ib: TLAST on the status beat
#else
#define HASH_DIGEST_TLAST 1     // lite: TLAST on the last digest beat (b03)
#endif

#ifndef ROTL64
#define ROTL64(x, y) (((x) << (y)) | ((x) >> (64 - (y))))
#endif

#ifndef ROTR64
#define ROTR64(x, y) (((x) >> (y)) | ((x) << (64 - (y))))
#endif

// ----- B-13: one-round-per-cycle core, optimization steps -----
//
// [WAS] b04: hash_ctx_t (state + pt / rsiz / mdlen / mode) passed to hash_init / hash_absorb /
//       hash_squeeze, and keccakf_asconp12() = rolled round loop on a 2-port state
//       (SHA3-256: 3290 cycles per block, Ascon: 449; LOG-016)
// [OPT] B-13: the whole sponge is ONE finite-state machine in ONE loop with PIPELINE II=1
//       (1 iteration = 1 clock cycle, see hash.cpp). State and rate buffer are local arrays
//       fully partitioned into registers; the context struct and the per-phase functions
//       are gone (the phases are FSM states, named after hash_init / absorb / squeeze).
//
// The optimizations are added one at a time, so that each one is measured alone.
// B13_STEP selects how many are on (cumulative); the Tcl flow sets it from the design
// label (b13-s1 ... b13-s4, see scripts/hls/common.tcl).
// [WAS] default = all of them (4)
// [OPT] LOG-017: default = step 2, the measured best throughput/area (step 4: -26 % Fmax,
//       +35 % LUT for -4 % cycles; step 3 vs 2 still open, B-18). Also what the Vitis GUI builds.
//
//   step 1  1 round per clock cycle, shared chi, rate buffer, word-level padding;
//           no overlap: load block -> XOR into the state (1 cycle) -> 24 / 12 rounds
//   step 2  + overlap: the next block is loaded while the permutation runs (buffer free)
//   step 3  + Ascon-Hash256 initial state precomputed: p12(IV || 0) is a constant,
//           so the init permutation (12 cycles per message) is removed
//   step 4  + absorb XOR fused into the first round (no XOR cycle per block)
#ifndef B13_STEP
#define B13_STEP 2
#endif
#if B13_STEP < 1 || B13_STEP > 4
#error "B13_STEP must be 1, 2, 3 or 4"
#endif
#define B13_OVERLAP   (B13_STEP >= 2)
#define B13_ASCON_IV  (B13_STEP >= 3)
#define B13_FUSED_XOR (B13_STEP >= 4)

#define HASH_BUF_W   18         // rate buffer [64-bit words]: largest rate = SHA3-224, 1152 bit
#define HASH_MAX_OUT 8          // digest beats: at most 8 (SHA3-512)

// [WAS] void keccakf_asconp12 (uint64_t st[25], uint8_t mode);       (one call = 12 / 24 rounds)
// [OPT] B-13: one call = ONE round of either permutation (combinational, inlined in the FSM)
void round_keccak_ascon(const uint64_t a[25], uint64_t y[25], bool sha, int r);

// [WAS] int  hash_init   (hash_ctx_t *c, int mdlen, uint8_t mode);
//       int  hash_absorb (hash_ctx_t *c, hls::stream<axis64_t> &in, int inlen, uint8_t mode, bool ended);
//       void hash_squeeze(hash_ctx_t *c, hls::stream<axis64_t> &out, uint8_t mode);
// [OPT] B-13: one function, the FSM: init + absorb + squeeze (+ status beat in the ib version).
//       ended = no beat left in the stream when the message starts (as `ended` in b04).
//       Returns the status: 0 = OK, HASH_ST_LEN / HASH_ST_PARAM bits otherwise.
int  hash_sponge(hls::stream<axis64_t> &in, hls::stream<axis64_t> &out,
                 int inlen, int mdlen, uint8_t mode, bool ended);

// Top-level IP
// [WAS] void hash_top(uint8_t in[256], int inlen, uint8_t md[64], int mdlen, uint8_t mode);
//       array ports (ap_memory) wrapping hash(); the 256-byte bound limited the message length
// [OPT] B-03: AXI4-Stream in/out (64-bit), AXI4-Lite inlen/mdlen/mode + control (ap_ctrl_hs);
//       returns 0 = OK, 1 = TLAST did not match inlen (read via AXI4-Lite ap_return)
// [OPT] B-04: HASH_INBAND -> streams only (header beat in, digest + status beat out)
#ifdef HASH_INBAND
void hash_top(hls::stream<axis64_t> &in, hls::stream<axis64_t> &out);
#else
int  hash_top(hls::stream<axis64_t> &in, hls::stream<axis64_t> &out, int inlen, int mdlen, uint8_t mode);
#endif
 
#endif