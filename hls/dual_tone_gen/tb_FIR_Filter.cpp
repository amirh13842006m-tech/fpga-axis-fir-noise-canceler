#include "dual_tune_gen.h"
#include <iostream>
#include <fstream>

int main() {
    brom_t cfg = {64, 0.7, 1024, 0.25};
    stream out_stream;

    for (int i = 0; i < 16384; i++) {
        dual_tune_gen(cfg, out_stream);
    }

    std::ofstream fout("dual_tone_out.csv");
    for (int i = 0; i < 16384; i++) {
        sine_t val = out_stream.read();
        fout << i << "," << val << "\n";
        if (i < 20) {
            std::cout << "i=" << i
                      << " | step1=" << cfg.step1
                      << " | gain1=" << cfg.gain1
                      << " | step2=" << cfg.step2
                      << " | gain2=" << cfg.gain2
                      << " | out=" << val << "\n";
        }
    }
    fout.close();
    return 0;
}