#include <stdio.h>
#include <string.h>
#include <time.h>
#include "hash.h"

// read a hex string, return byte length or -1 on error.

static int test_hexdigit(char ch){
    if (ch >= '0' && ch <= '9')
        return  ch - '0';
    if (ch >= 'A' && ch <= 'F')
        return  ch - 'A' + 10;
    if (ch >= 'a' && ch <= 'f')
        return  ch - 'a' + 10;
    return -1;
}

static int test_readhex(uint8_t *buf, const char *str, int maxbytes){
    int i, h, l;

    for (i = 0; i < maxbytes; i++) {
		
        h = test_hexdigit(str[2 * i]);
		
        if (h < 0)
            return i;
		
        l = test_hexdigit(str[2 * i + 1]);
		
        if (l < 0)
            return i;
		
        buf[i] = (h << 4) + l;
    }

    return i;
}

// ---------------------------------------------------------------------------
// [OPT] B-03: AXI4-Stream helpers (the testbench plays the role of the AXI DMA)
// ---------------------------------------------------------------------------

// Message bytes -> beats, packed as the AXI DMA MM2S channel does: byte 8k+n in
// TDATA[8n+7:8n] of beat k, TKEEP marks the valid bytes of the last beat, TLAST on the last beat.
// beats = ceil(len/8) for a correct transfer; fewer / more beats emulate a wrong DMA length
// (beats beyond the message carry a filler pattern with TKEEP = 0xFF).

static void tb_send(hls::stream<axis64_t> &in, const uint8_t *msg, int len, int beats){

    int k, n, nb;

    for (k = 0; k < beats; k++) {

        axis64_t beat;
        uint64_t d = 0;

        for (n = 0, nb = 0; n < 8; n++)
            if (8 * k + n < len) { d |= ((uint64_t) msg[8 * k + n]) << (8 * n); nb++; }

        if (nb == 0) d = 0xA5A5A5A5A5A5A5A5ULL;            // filler beat (wrong DMA length)

        beat.data = d;
        beat.keep = (nb == 0 || nb == 8) ? 0xFF : ((1 << nb) - 1);
        beat.strb = beat.keep;
        beat.last = (k == beats - 1);
        in.write(beat);
    }
}

// Digest beats -> bytes (what the S2MM channel writes to memory). Checks the stream protocol:
// exactly ceil(mdlen/8) beats, TLAST only on the last one, TKEEP consistent with mdlen.
// Returns the number of protocol errors.
// [OPT] B-04: ib version (HASH_INBAND): digest beats without TLAST, then one status beat
//       with TLAST; its TDATA is returned in *status (lite: *status untouched, ap_return is used)

static int tb_recv(hls::stream<axis64_t> &out, uint8_t *md, int mdlen, int *status){

    int k, n, errs = 0, nout = (mdlen + 7) >> 3;

    for (k = 0; k < nout; k++) {

        if (out.empty()) { fprintf(stderr, "  digest: only %d of %d beats\n", k, nout); return errs + 1; }

        axis64_t beat = out.read();
        uint64_t d = (uint64_t) beat.data;
        int nb = (k == nout - 1 && (mdlen & 7)) ? (mdlen & 7) : 8;

        for (n = 0; n < nb; n++) md[8 * k + n] = (uint8_t) (d >> (8 * n));

        // [WAS] beat.last != (k == nout - 1)
        // [OPT] B-04: expected TLAST from HASH_DIGEST_TLAST (lite: last digest beat, ib: never)
        if ((int) beat.last != (HASH_DIGEST_TLAST && k == nout - 1)) { fprintf(stderr, "  digest beat %d: TLAST = %d\n", k, (int) beat.last); errs++; }
        if ((int) beat.keep != (nb == 8 ? 0xFF : (1 << nb) - 1)) { fprintf(stderr, "  digest beat %d: TKEEP = 0x%02X\n", k, (int) beat.keep); errs++; }
    }

#ifdef HASH_INBAND
    // [OPT] B-04: status beat (replaces ap_return), the only one with TLAST
    if (out.empty()) { fprintf(stderr, "  status beat missing\n"); return errs + 1; }
    axis64_t s = out.read();
    *status = (int) (uint64_t) s.data;
    if ((int) s.last != 1)    { fprintf(stderr, "  status beat: TLAST = 0\n"); errs++; }
    if ((int) s.keep != 0xFF) { fprintf(stderr, "  status beat: TKEEP = 0x%02X\n", (int) s.keep); errs++; }
#else
    (void) status;
#endif

    if (!out.empty()) { fprintf(stderr, "  digest: extra beats after TLAST\n"); errs++; }

    return errs;
}

// One transaction of the IP. beats < 0 -> correct transfer (ceil(len/8) beats).
// *ret = hash_top return value (0 = OK, 1 = length mismatch). Returns the protocol errors,
// including input beats left in the stream (the IP must always consume up to TLAST).

static int tb_hash(const uint8_t *msg, int len, uint8_t *md, int mdlen, uint8_t mode, int beats, int *ret){

    hls::stream<axis64_t> in, out;
    int errs;
    int nb = beats < 0 ? (len + 7) >> 3 : beats;

#ifdef HASH_INBAND
    // [OPT] B-04: ib version, the parameters travel in the first beat of the MM2S stream
    //       (header layout in hash.h); TLAST on the header only if no message beat follows
    axis64_t hdr;
    hdr.data = ((uint64_t) (uint32_t) len) | (((uint64_t) mdlen) << 32) | (((uint64_t) mode) << 48);
    hdr.keep = 0xFF;
    hdr.strb = 0xFF;
    hdr.last = (nb == 0);
    in.write(hdr);
    tb_send(in, msg, len, nb);
    hash_top(in, out);
    errs = tb_recv(out, md, mdlen, ret);        // *ret = status beat
#else
    // [WAS] tb_send(in, msg, len, beats < 0 ? (len + 7) >> 3 : beats);
    tb_send(in, msg, len, nb);
    *ret = hash_top(in, out, len, mdlen, mode);
    errs = tb_recv(out, md, mdlen, ret);        // *ret = ap_return (left untouched by tb_recv)
#endif

    if (!in.empty()) { fprintf(stderr, "  message: input beats left after TLAST\n"); errs++; }

    return errs;
}

// returns zero on success, nonzero + stderr messages on failure
// [WAS] use_top selected hash_top (RTL in cosim) or the C function hash()
// [OPT] B-03: hash() no longer exists; every KAT is one transaction of the IP through the streams

int test_hash(void){
	
    // message / digest pairs, lifted from ShortMsgKAT_SHA3-xxx.txt files
    // in the official package: https://github.com/gvanas/KeccakCodePackage

    const char *testvec[][2] = {
       
        {   // SHA3-256, short message
            "9F2FCC7C90DE090D6B87CD7E9718C1EA6CB21118FC2D5DE9F97E5DB6AC1E9C10",
            "2F1A5F7159E34EA19CDDC70EBF9B81F1A66DB40615D7EAD3CC1F1B954D82A3AF"
        },
      
        {   // SHA3-512, multiblock message
            "3A3A819C48EFDE2AD914FBF00E18AB6BC4F14513AB27D0C178A188B61431E7F5"
            "623CB66B23346775D386B50E982C493ADBBFC54B9A3CD383382336A1A0B2150A"
            "15358F336D03AE18F666C7573D55C4FD181C29E6CCFDE63EA35F0ADF5885CFC0"
            "A3D84A2B2E4DD24496DB789E663170CEF74798AA1BBCD4574EA0BBA40489D764"
            "B2F83AADC66B148B4A0CD95246C127D5871C4F11418690A5DDF01246A0C80A43"
            "C70088B6183639DCFDA4125BD113A8F49EE23ED306FAAC576C3FB0C1E256671D"
            "817FC2534A52F5B439F72E424DE376F4C565CCA82307DD9EF76DA5B7C4EB7E08"
            "5172E328807C02D011FFBF33785378D79DC266F6A5BE6BB0E4A92ECEEBAEB1",
            "6E8B8BD195BDD560689AF2348BDC74AB7CD05ED8B9A57711E9BE71E9726FDA45"
            "91FEE12205EDACAF82FFBBAF16DFF9E702A708862080166C2FF6BA379BC7FFC2"
        },
		
		{	//ascon 256
			"000102030405060708090A0B0C0D0E0F10111213141516",
			"B4F88D121EDDF6D1FEA9AEF15F68A0F3A16D3D2CDD9817225809C20452B04C61"
		},
       
		{	//ascon 256
			"",
			"0B3BE5850F2F6B98CAF29F8FDEA89B64A1FA70AA249B8F839BD53BAA304D92B2"
		}
    };
	
    uint8_t modev[4]={1,2,0,0};
    int i, fails, msg_len, hash_len, ret;
    uint8_t digest[64], buf[64], msg[256];

    fails = 0;
    for (i = 0; i < 4; i++) {

        memset(digest, 0, sizeof(digest));
        memset(buf, 0, sizeof(buf));
        memset(msg, 0, sizeof(msg));

        msg_len = test_readhex(msg, testvec[i][0], sizeof(msg));
        hash_len = test_readhex(digest, testvec[i][1], sizeof(digest));

        // [WAS] hash_top(msg, msg_len, buf, hash_len, modev[i]) with arrays, or hash() in pure C
        // [OPT] B-03: stream transaction; the protocol and the return value are checked too

        if (tb_hash(msg, msg_len, buf, hash_len, modev[i], -1, &ret) != 0 || ret != 0) {

            fprintf(stderr, "[%d] HASH-%d, len %d: stream protocol error or ap_return = %d.\n", i, hash_len * 8, msg_len, ret);
            fails++;
        }

        if (memcmp(digest, buf, hash_len) != 0) {
			
            fprintf(stderr, "[%d] HASH-%d, len %d test FAILED.\n", i, hash_len * 8, msg_len);
            fails++;
        }
    }

    return fails;
}

// ---------------------------------------------------------------------------
// [OPT] B-03: robustness to a wrong DMA length (TLAST != inlen)
// The IP must consume the stream exactly up to TLAST (no stall, no beat left for the next
// message) and return 1. Run by default in csim; in cosim only with -argv robust, so the
// default cosim latency statistics still cover the 4 KAT only (comparable with b01).
// ---------------------------------------------------------------------------

static int test_robust(void){

    uint8_t msg[256], md[64];
    int i, ret, fails = 0;

    for (i = 0; i < 256; i++) msg[i] = (uint8_t)(i * 167u + 13u);

    // SHA3-256, 30-byte message = 4 beats (last one partial)
    const int len = 30, mdlen = 32, mode = 1;

    // TLAST one beat early: the IP stops at TLAST and reports the mismatch
    if (tb_hash(msg, len, md, mdlen, mode, 3, &ret) != 0 || ret != 1) { fprintf(stderr, "robust: early TLAST, ap_return = %d\n", ret); fails++; }

    // TLAST two beats late: the extra beats are drained and the mismatch reported
    if (tb_hash(msg, len, md, mdlen, mode, 6, &ret) != 0 || ret != 1) { fprintf(stderr, "robust: late TLAST, ap_return = %d\n", ret); fails++; }

#ifdef HASH_INBAND
    // [OPT] B-04: ib only, TLAST already on the header (inlen > 0 but no message beat)
    if (tb_hash(msg, len, md, mdlen, mode, 0, &ret) != 0 || ret != 1) { fprintf(stderr, "robust: TLAST on header, status = %d\n", ret); fails++; }
#endif

    // correct length right after: no state leaks from the previous transactions
    if (tb_hash(msg, len, md, mdlen, mode, -1, &ret) != 0 || ret != 0) { fprintf(stderr, "robust: exact length, ap_return = %d\n", ret); fails++; }

    if (fails == 0) printf("Robustness tests OK (early / late TLAST detected, stream drained).\n");

    return fails;
}

// ---------------------------------------------------------------------------
// [OPT] Throughput mode (cosim_design -argv <algo>)
// One algorithm per cosim run, exactly two RTL transactions: L(len0), L(len1).
// cosim report: min = L(len0), max = L(len1), avg = check (L0+L1)/2.
// len1 - len0 = k * rate  ->  c = (lat_max - lat_min) / k  [cycles per block].
// [WAS] reference digest from the C function hash()
// [OPT] B-03: reference digests from tests/equivalence/golden.txt (Python hashlib / pyascon),
//       same message: msg[i] = (i*167 + 13) mod 256.
// ---------------------------------------------------------------------------

typedef struct {
    const char *name;   // -argv value
    uint8_t mode;       // hybrid: 0 = Ascon, != 0 = SHA-3 (rate from mdlen)
    int mdlen;          // digest bytes
    int rate;           // r [bytes]
    // [WAS] len1 <= 256
    // [OPT] B-13: len1 <= TP_MAXLEN (512)
    int len0, len1;     // message lengths, len1 - len0 = k * rate, len1 <= TP_MAXLEN
    const char *d0, *d1;    // [OPT] B-03: expected digests of L(len0), L(len1) (golden.txt)
} tp_cfg_t;

// [WAS] len0 = 0 (sha3-256 / sha3-512 / ascon): the difference L(len1) - L(len0) also contained
//       the load of the first block. Without overlap (b04, B-13 step 1) every block costs the
//       same, so the value was the cycles per block anyway.
// [OPT] B-13: with the overlap (step 2+) the first block is loaded while nothing else runs,
//       the following ones during the rounds of the previous block: measured from len0 = 0
//       SHA3-256 gave 42 cycles in csim instead of the 25 of every later block. Both lengths
//       now start with ONE full block (len0 >= rate), so the first load cancels out and
//       C_blk is the steady-state cost of a block, as in the throughput of the literature
//       (TP = r * f / C_blk, long messages). Same value as before for b04 and step 1.
//       Digests: Python hashlib (SHA-3) and an Ascon-Hash256 written from SP 800-232 and
//       checked on the KAT of test_hash(); same message msg[i] = (i*167 + 13) mod 256.
#define TP_MAXLEN 512

static const tp_cfg_t TP_CFG[] = {
    { "sha3-256",  1, 32, 136, 136, 408,    // k = 2
      "8637968A097008C992AF0EE4342D218DE523A99EEF03A4DAF8359CCCB473A432",
      "9521719889B17B3C5F38696E6CBD6B558426DD46F07CFEB3FCC5601C54984D1A" },
    { "sha3-256v", 1, 32, 136, 150, 422,    // k = 2, linearity check
      "42A6F2800B373945FF6912E9D184B66AF39F4E8B02FA4C56D9CA0E830B37F5FF",
      "200843683058227833C84B26436073CE8140C5C8B837AF567627169873467C3F" },
    { "sha3-512",  2, 64,  72,  72, 360,    // k = 4
      "9276684EE72B6E3E741CDF242F2A4955928959E42AF669342456CCDB54A0DFEB2DEA9FFA5C8E58D9AD5AC869F8C20EE91B88A45C0966F99C8F4325636A20F580",
      "795E7C0DEA1E71C125A7F569AA9D9C5DC5BBC9AE3C699E80D714824325C469FE2C5E2ACFA9C43201CABD854445468BAB330107A4DACCFF497E4A5678DEDE73FD" },
    { "sha3-512v", 2, 64,  72, 100, 388,    // k = 4, linearity check (optional)
      "5126802FB57E5F67293DC6E77A99D810A34943717E6F6E25921505CD25C2ABD66CC02245851B71F8621E82BF0DB2E749AA7DD08277FB29D81A48FA3BCC0A8A92",
      "68785F9373E267CA0F97A90087FA754EA467E2194FC72A803CA8CB6ED2F5C4338DC1659890B9998E3CE493676703AA0BD206119DFE6492AEF0ED48B660CDC662" },
    { "ascon",     0, 32,   8,   8, 264,    // k = 32
      "CC3817154487671A5FBBC78B9FACE865993385606430480E9974418A15215628",
      "286310B40CCE944E7071CED2130786B5BCE36A77E0E8891E518F7F5DC466CDFA" },
};
#define TP_NCFG ((int)(sizeof(TP_CFG) / sizeof(TP_CFG[0])))

static int test_throughput(const char *algo){

    const tp_cfg_t *c = NULL;
    int i, j, ret, fails = 0;
    // [WAS] uint8_t msg[256]   [OPT] B-13: TP_MAXLEN bytes (steady-state configs, see TP_CFG)
    uint8_t msg[TP_MAXLEN], ref[64], out[64];

    for (i = 0; i < TP_NCFG; i++)
        if (strcmp(TP_CFG[i].name, algo) == 0) c = &TP_CFG[i];

    if (c == NULL) {
        fprintf(stderr, "Unknown algo '%s'. Valid:", algo);
        for (i = 0; i < TP_NCFG; i++) fprintf(stderr, " %s", TP_CFG[i].name);
        fprintf(stderr, "\n");
        return 1;
    }

    // [WAS] 1) the C reference hash() had to pass the KAT first (pure C, no RTL transaction)
    // [OPT] B-03: no C reference any more, the expected digests are constants (golden.txt)

    // deterministic message (latency is data-independent; content only feeds the digest check)
    for (i = 0; i < TP_MAXLEN; i++) msg[i] = (uint8_t)(i * 167u + 13u);

    const int lens[2] = { c->len0, c->len1 };
    const char *refs[2] = { c->d0, c->d1 };
    for (j = 0; j < 2; j++) {
        memset(ref, 0, sizeof(ref));
        memset(out, 0, sizeof(out));
        test_readhex(ref, refs[j], c->mdlen);                                   // expected digest
        if (tb_hash(msg, lens[j], out, c->mdlen, c->mode, -1, &ret) != 0 || ret != 0) fails++;   // 1 RTL transaction
        if (memcmp(ref, out, c->mdlen) != 0) {
            fprintf(stderr, "[%s] len %d: digest != golden FAILED.\n", c->name, lens[j]);
            fails++;
        }
    }

    printf("TB_THROUGHPUT algo=%s mode=%d mdlen=%d rate=%d len0=%d len1=%d k=%d\n",
           c->name, c->mode, c->mdlen, c->rate, c->len0, c->len1, (c->len1 - c->len0) / c->rate);
    if (fails == 0) printf("Throughput vectors OK (hash_top == golden).\n");

    return fails;
}

// main
int main(int argc, char **argv) {

    // [OPT] with an argument: throughput mode (or robust); without: KAT as before
    // [OPT] B-03: -argv robust runs the wrong-DMA-length tests (also in cosim)
    if (argc > 1 && strcmp(argv[1], "robust") == 0) return test_robust() != 0;
    if (argc > 1) return test_throughput(argv[1]) != 0;

    // [WAS] if (test_hash() == 0 ) printf("All Self-Tests OK!\n");
    // [WAS] return 0;   -> csim/cosim reported PASS even on a digest mismatch
    int fails = test_hash();
    if (fails == 0) printf("All Self-Tests OK!\n");

#ifndef __RTL_SIMULATION__
    // [OPT] B-03: csim only (cosim: -argv robust), keeps the default cosim = 4 KAT transactions
    fails += test_robust();
#endif

    return fails != 0;   // [OPT] nonzero exit -> csim/cosim FAIL on mismatch
}