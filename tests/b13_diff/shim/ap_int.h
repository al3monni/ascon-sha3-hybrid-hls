// Minimal stand-in for Vitis HLS ap_int.h (functional C only, widths <= 64; cloud / g++ tests).
// Unsigned W-bit value with wrap-around, as ap_uint<W>; no ap_int, no range(), no bit references.
#pragma once
#include <stdint.h>
template <int W> struct ap_uint {
    static_assert(W >= 1 && W <= 64, "shim: 1 <= W <= 64");
    static constexpr uint64_t M = (W == 64) ? ~0ULL : ((1ULL << W) - 1);
    uint64_t v;
    ap_uint() : v(0) {}
    ap_uint(uint64_t x) : v(x & M) {}
    template <int W2> ap_uint(const ap_uint<W2> &o) : v(o.v & M) {}
    operator uint64_t() const { return v; }
    bool operator[](int k) const { return (v >> k) & 1; }
    ap_uint &operator=(uint64_t x) { v = x & M; return *this; }
    ap_uint &operator++() { v = (v + 1) & M; return *this; }
    ap_uint operator++(int) { ap_uint t = *this; ++*this; return t; }
    ap_uint &operator--() { v = (v - 1) & M; return *this; }
    ap_uint operator--(int) { ap_uint t = *this; --*this; return t; }
    ap_uint &operator|=(uint64_t x) { v = (v | x) & M; return *this; }
    ap_uint &operator&=(uint64_t x) { v = (v & x) & M; return *this; }
    ap_uint &operator<<=(int s) { v = (s >= 64) ? 0 : ((v << s) & M); return *this; }
};
// shift of an ap_uint keeps its width (bits shifted out are lost), as in Vitis; any integer or
// ap_uint shift amount (one generic template: no ambiguity with the built-in shift)
template <int W, typename T> ap_uint<W> operator<<(const ap_uint<W> &a, const T &s) {
    uint64_t k = (uint64_t) s; return ap_uint<W>(k >= 64 ? 0 : (a.v << k)); }
template <int W, typename T> ap_uint<W> operator>>(const ap_uint<W> &a, const T &s) {
    uint64_t k = (uint64_t) s; return ap_uint<W>(k >= 64 ? 0 : (a.v >> k)); }
template <int W> ap_uint<W> operator&(const ap_uint<W> &a, const ap_uint<W> &b) { return ap_uint<W>(a.v & b.v); }
template <int W> ap_uint<W> operator|(const ap_uint<W> &a, const ap_uint<W> &b) { return ap_uint<W>(a.v | b.v); }
