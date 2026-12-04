// Minimal stand-in for Vitis HLS ap_axi_sdata.h (cloud / g++ tests only).
#pragma once
#include <stdint.h>
#include "ap_int.h"
template <int D, int U, int TI, int TD> struct ap_axiu {
    ap_uint<D> data; ap_uint<D / 8> keep; ap_uint<D / 8> strb; ap_uint<1> last;
};
