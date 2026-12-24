#include "FIR_Filter.h"
#include <ap_fixed.h>

static const sine_t coe_FIR[8] = {
    0.0040, 0.0154, 0.0326, 0.0534, 0.0749, 0.0943, 0.1088, 0.1166
};

void Filter_FIR(stream &in_stream, stream &out_stream) {
    #pragma HLS INTERFACE mode=ap_ctrl_none port=return
    #pragma HLS INTERFACE mode=axis         port=in_stream
    #pragma HLS INTERFACE mode=axis         port=out_stream
    #pragma HLS PIPELINE II=1

    static sine_t shift_reg[16] = {0};
    #pragma HLS ARRAY_PARTITION variable=shift_reg type=complete dim=1
    #pragma HLS ARRAY_PARTITION variable=coe_FIR   type=complete dim=1

    ap_fixed<33, 5> calc = 0;

    shift:
    for (int i = 15; i > 0; i--) {
        #pragma HLS UNROLL
        shift_reg[i] = shift_reg[i - 1];
    }
    shift_reg[0] = in_stream.read();

    calc_fir:
    for (int b = 0; b < 8; b++) {
        #pragma HLS UNROLL
        ap_fixed<17, 3> pre_add = shift_reg[b] + shift_reg[15 - b];
        ap_fixed<33, 5> multi   = pre_add * coe_FIR[b];
        #pragma HLS BIND_OP variable=multi op=mul impl=dsp
        calc += multi;
    }

    out_stream.write(static_cast<sine_t>(calc));
}