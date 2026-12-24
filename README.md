# FPGA Real-Time AXI4-Stream FIR Noise Canceler (Vitis HLS + Vivado)

A hardware-accelerated real-time digital signal processing (DSP) pipeline designed in **AMD Vitis HLS 2025** and integrated in **Vivado 2025** for Zynq-7000 FPGAs (`[YOUR_PART_NUMBER]`).

The system generates a continuous dual-tone signal (a 1.5625 MHz sine wave corrupted by 25 MHz high-frequency noise at 100 MSPS), streams it through an **AXI4-Stream** pipeline buffered by FIFOs, and removes the noise in real time using a **16-tap Hann-windowed low-pass FIR filter** achieving **1 sample/clock throughput (`II = 1`)**.

---

## System Architecture

```text
+--------------------+     +-----------------+     +------------------+     +-----------------+     +--------------+
|  dual_tune_gen IP  | --> | AXIS Data FIFO  | --> |  Filter_FIR IP   | --> | AXIS Data FIFO  | --> |  M_AXIS_OUT  |
|  (Dual-Port BRAM   |     |    (16-bit)     |     | (16-tap LPF,     |     |    (16-bit)     |     |  (Clean Wave |
|   4096-entry LUT)  |     |                 |     |  II = 1, 100MSPS)|     |                 |     |   @ 100MSPS) |
+--------------------+     +-----------------+     +------------------+     +-----------------+     +--------------+
         ^
  cfg_step1, cfg_gain1
  cfg_step2, cfg_gain2
```

![Vivado Block Design](docs/block_design.png)

---

## Simulation Results (Before vs. After Filtering)

Behavioral simulation in Vivado (`100 MHz` clock, mixed VHDL/Verilog simulation):
- **Signal Tone:** `step1 = 64` → `f1 = (64 / 4096) × 100 MHz = 1.5625 MHz`, `gain1 = 0.70` (`0x2CCD` in Q2.14)
- **Noise Tone:** `step2 = 1024` → `f2 = (1024 / 4096) × 100 MHz = 25.0 MHz`, `gain2 = 0.25` (`0x1000` in Q2.14)
- **Fixed-Point Format:** `ap_fixed<16, 2, AP_RND, AP_SAT>` (signed Q2.14, 14 fractional bits, rounding & saturation enabled)
- **Filtering Performance:** Theoretical attenuation at `fs/4` (25 MHz) is ~50 dB, while the passband main tone maintains `0.668` peak amplitude (~0.4 dB loss).

![Analog Waveform Comparison](docs/waveform_before_after.png)

---

## HLS Synthesis Summary (Target: 100 MHz / 10.00 ns Clock)

Clock uncertainty is set to the Vitis HLS 2025 default (27%, effective target `7.30 ns`).

| HLS IP Core           | Latency           | Initiation Interval (`II`) | Throughput | Est. Delay | BRAM (18K) | DSP |   FF   | LUT   |
| :---                  | :---:             | :---:                      | :---:      | :---:      | :---:      |:---:|  :---: | :---: |
| **`dual_tune_gen`**   | `50 ns` (5 cyc)   | **`1`**                    | 100 MSPS   | `6.915 ns` | 4          | 2   | 209    | 236   |
| **`Filter_FIR`**      | `70 ns` (7 cyc)   | **`1`**                    | 100 MSPS   | `7.192 ns` | 0          | 8   | 481    | 06    |

*Note: Vitis HLS optimized the two smallest outer direct-form FIR taps (`0.0040`) using shift-add logic, reducing DSP usage from 16 to 14. The `hls/fir_filter/FIR.cpp` source also includes the symmetric folded optimization to further halve DSP usage.*

### Synthesis Reports

**Dual-Tone DDS Generator:**
![DDS Synthesis Report](docs/synth_dds.png)

**16-Tap FIR Filter:**
![FIR Synthesis Report](docs/synth_fir.png)

---

## Key HLS Techniques Demonstrated

- **Arbitrary-Precision Fixed-Point (`ap_fixed`)** with `AP_RND` rounding and `AP_SAT` saturation instead of costly floating-point logic.
- **Custom `struct` Interfaces** with `#pragma HLS DISAGGREGATE` for clean top-level configuration ports.
- **Dual-Port Block RAM (`rom_2p`)** via `#pragma HLS BIND_STORAGE` to read both signal and noise phases from a single shared 4096-entry sine LUT simultaneously.
- **Loop Pipelining & Unrolling** (`#pragma HLS PIPELINE II=1`, `#pragma HLS UNROLL`) combined with **Complete Array Partitioning** on the FIR coefficients and delay line.
- **Symmetric Folded FIR Optimization** exploiting linear-phase coefficient symmetry (`h[k] = h[15 - k]`) with pre-addition before multiplication.
- **Explicit DSP Binding** (`#pragma HLS BIND_OP ... impl=dsp`) for timing-closed high-speed multiply-accumulate datapaths.
- **AXI4-Stream (`hls::stream`)** integration with Vivado `AXI4-Stream Data FIFO` IPs (handling active-low `ap_rst_n`, GSR timing, and mixed-language simulation).
- **Self-Checking C++ Testbench** validating fixed-point hardware output against a double-precision CPU golden reference (`std::fabs` check with `max_diff` reporting).

---

## Repository Structure

- `hls/dual_tone_gen/` — Dual-tone noisy sine generator HLS source, header, and testbench
- `hls/fir_filter/` — 16-tap symmetric low-pass FIR filter HLS source, header, and golden-reference testbench
- `vivado/tb_system.vhd` — VHDL testbench for the integrated Block Design
- `docs/` — Block design, synthesis reports, and analog waveform captures

---

## How to Reproduce

1. **Vitis HLS 2025:**
   - Create two HLS Components (`Vivado IP Flow Target`, `100 MHz` clock, target Zynq part) using files in `hls/dual_tone_gen/` and `hls/fir_filter/`.
   - Run **C Simulation**, **C Synthesis**, **C/RTL Co-Simulation**, and **Package IP** for both components.
   - *(Tip: Use `mode=ap_ctrl_none` on `Filter_FIR` so it runs continuously whenever AXI-Stream data arrives.)*
2. **Vivado 2025:**
   - Set **Target Language = VHDL** and **Simulator Language = Mixed** (required for `AXI4-Stream Data FIFO`).
   - Add both packaged IP paths (`.../hls/impl/ip`) via **IP Catalog → Add Repository**.
   - Connect `dual_tune_gen → FIFO → Filter_FIR → FIFO → M_AXIS_OUT`, validate, generate output products, and create HDL wrapper.
   - Add `vivado/tb_system.vhd` as simulation top, run behavioral simulation for `4 us`, and switch the data traces to **Signed Decimal + Analog**.

---

## Future Improvements

- Add a dedicated benchmark table comparing non-pipelined baseline, direct-form (`II = 1`), and symmetric folded (`II = 1`) FIR implementations.
- Add **AXI4-Lite** control registers and **AXI DMA** to deploy and verify live on a Zynq hardware board via the ARM Cortex-A9 PS.