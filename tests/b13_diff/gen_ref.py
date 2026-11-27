# Reference digests for the B-13 differential test, independent of the repo's C code:
#   SHA3-224/256/384/512: Python hashlib (FIPS 202)
#   Ascon-Hash256: written here from NIST SP 800-232 (little-endian lanes), checked on the
#   two official KAT vectors used by main.cpp before any digest is printed.
import hashlib
M = (1 << 64) - 1
def rotr(v, n): return ((v >> n) | (v << (64 - n))) & M
def p12(s):
    for i in range(12):
        s[2] ^= (0xF0 - i * 0x0F) & 0xFF
        s[0] ^= s[4]; s[4] ^= s[3]; s[2] ^= s[1]
        t = [s[k] ^ ((~s[(k + 1) % 5] & M) & s[(k + 2) % 5]) for k in range(5)]
        t[1] ^= t[0]; t[0] ^= t[4]; t[3] ^= t[2]; t[2] = ~t[2] & M
        s[0] = t[0] ^ rotr(t[0], 19) ^ rotr(t[0], 28); s[1] = t[1] ^ rotr(t[1], 61) ^ rotr(t[1], 39)
        s[2] = t[2] ^ rotr(t[2], 1) ^ rotr(t[2], 6);   s[3] = t[3] ^ rotr(t[3], 10) ^ rotr(t[3], 17)
        s[4] = t[4] ^ rotr(t[4], 7) ^ rotr(t[4], 41)
def ascon_hash256(m):
    s = [0x0000080100CC0002, 0, 0, 0, 0]; p12(s)
    m = m + b"\x01" + b"\x00" * ((-len(m) - 1) % 8)       # pad 0x01, then zeros (LE word)
    for i in range(0, len(m), 8):
        s[0] ^= int.from_bytes(m[i:i + 8], "little"); p12(s)
    out = b""
    for j in range(4):
        out += s[0].to_bytes(8, "little")
        if j < 3: p12(s)
    return out
assert ascon_hash256(b"").hex().upper() == "0B3BE5850F2F6B98CAF29F8FDEA89B64A1FA70AA249B8F839BD53BAA304D92B2"
assert ascon_hash256(bytes(range(23))).hex().upper() == "B4F88D121EDDF6D1FEA9AEF15F68A0F3A16D3D2CDD9817225809C20452B04C61"
MAXL = 700
def msg(n, seed): return bytes(((i * 167 + 13 + 31 * seed) & 0xFF) for i in range(n))
for seed in (0, 1):
    for n in range(MAXL + 1):
        m = msg(n, seed)
        for mdlen, f in ((28, hashlib.sha3_224), (32, hashlib.sha3_256), (48, hashlib.sha3_384), (64, hashlib.sha3_512)):
            print(1, mdlen, seed, n, f(m).hexdigest())
        print(0, 32, seed, n, ascon_hash256(m).hex())
