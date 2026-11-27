// Minimal stand-in for Vitis HLS ap_axi_sdata.h / ap_int.h (cloud check only).
#pragma once
#include <stdint.h>
template <int W> struct ap_uint {
    uint64_t v;
    ap_uint() : v(0) {}
    ap_uint(uint64_t x) : v(W >= 64 ? x : (x & ((1ULL << W) - 1))) {}
    operator uint64_t() const { return v; }
};
template <int D, int U, int TI, int TD> struct ap_axiu {
    ap_uint<D> data; ap_uint<D / 8> keep; ap_uint<D / 8> strb; ap_uint<1> last;
};
