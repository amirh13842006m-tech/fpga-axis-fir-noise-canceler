#ifndef FIR_FILTER_H
#define FIR_FILTER_H

#include <ap_fixed.h>
#include <hls_stream.h>

typedef ap_fixed<16, 2, AP_RND, AP_SAT> sine_t;
typedef hls::stream<sine_t> stream;

void Filter_FIR(stream &in_stream, stream &out_stream);

#endif