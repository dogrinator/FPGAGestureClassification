# FPGA Gesture Classification

**Dominik Capko** — PYNQ-Z2, LSM6DSO32, Vivado/Vitis 2026.1.
CNN/SNN with DFX; raw, FIR and IIR profiles; 364 samples per gesture.

```text
hardware/     RTL, HLS sources, IP and board files
vivado/       Vivado project and block designs
vitis/        ARM application, platform and current weights
programming/  Matching full bitstream and XSA
pc/           Terminal controller and gesture recorder
config/       Runtime configuration
```

1. Open `vivado/gesture_dfx.xpr` in Vivado. Generate output products if requested;
   use the GUI synthesis/implementation runs to rebuild.
2. Open `vitis/` as the Vitis workspace. Build `gesture_platform`, then
   `gesture_app`. Run the application's `gesture_runtime` launch to program the board.
3. From this folder, run the PC terminal:

```bash
python -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python pc/control.py --port /dev/ttyUSB1 --latest --log session.log
```

Type `cnn fir`, `snn iir`, or either model with `raw`, `fir`, or `iir`.
Draw when recording starts. Enter repeats; `status`, `cancel`, and `quit` are available.

Optional recording: run `python pc/control.py --port /dev/ttyUSB1 --capture`,
then `python pc/record.py --port /dev/ttyUSB1 --samples 364`. Enter a class label.

Keep the full bitstream, XSA and embedded `partials.h` from the same hardware build.
