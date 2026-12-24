#ifndef DUAL_TUNE_GEN
#define DUAL_TUNE_GEN

#include <ap_int.h>
#include <ap_fixed.h>
#include <hls_stream.h>

typedef ap_fixed<16, 2, AP_RND, AP_SAT> sine_t;
typedef hls::stream<sine_t> stream;

struct brom_t {
    ap_uint<12> step1;
    sine_t      gain1;
    ap_uint<12> step2;
    sine_t      gain2;
};

void dual_tune_gen(const brom_t &cfg, stream &out_stream);

#endif