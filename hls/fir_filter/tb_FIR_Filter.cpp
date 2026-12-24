#include "FIR_Filter.h"
#include <iostream>
#include <cmath>

static const double coe_FIR[16] = {
    0.0040, 0.0154, 0.0326, 0.0534, 0.0749, 0.0943, 0.1088, 0.1166,
    0.1166, 0.1088, 0.0943, 0.0749, 0.0534, 0.0326, 0.0154, 0.0040
};

int main(void) {
    stream in_stream;
    stream out_stream;

    double shift_reg[16] = {0};
    int error = 0;
    double max_diff = 0.0;

    for (int i = 0; i < 256; i++) {
        double acc = 0.0;
        double calc = 0.7 * std::sin(2.0 * 3.14159265 * i / 64.0)
                    + 0.25 * std::sin(2.0 * 3.14159265 * i / 4.0);

        in_stream.write(sine_t(calc));
        Filter_FIR(in_stream, out_stream);
        double output_FIR = out_stream.read().to_double();

        for (int c = 15; c > 0; c--) {
            shift_reg[c] = shift_reg[c - 1];
        }
        shift_reg[0] = calc;

        for (int b = 0; b < 16; b++) {
            acc += shift_reg[b] * coe_FIR[b];
        }

        double diff = std::fabs(output_FIR - acc);
        if (diff > max_diff) {
            max_diff = diff;
        }

        std::cout << "i=" << i
                  << " | out_stream: " << output_FIR
                  << " | cpu_ref: " << acc
                  << " | diff: " << diff << std::endl;

        if (diff > 0.001) {
            error++;
        }
    }

    std::cout << "Max Diff: " << max_diff << " | Errors: " << error << std::endl;

    if (error == 0) {
        std::cout << "Test Passed" << std::endl;
        return 0;
    } else {
        std::cout << "Test Failed" << std::endl;
        return 1;
    }
}