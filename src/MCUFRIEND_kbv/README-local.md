# Sketch-local MCUFRIEND_kbv

This folder contains a modified copy of MCUFRIEND_kbv 3.0.0-Release. `modular.ino` includes it directly, and Arduino compiles the source files under `src`. The installed Arduino library is unchanged. The original license and notices are in `license.txt`.

This copy disables several `SUPPORT_*` controller options and defines `FUNCTIONAL_ILI9341_ONLY` in `MCUFRIEND_kbv.cpp`. The sketch initializes the display with `tft.begin(0x9341)` rather than detecting its controller. These changes reduce program size for an ILI9341 shield.

To use the unmodified MCUFRIEND_kbv library, install it through Arduino Library Manager, move this local `MCUFRIEND_kbv` folder **out of the sketch's `src` directory** so its `.cpp` is no longer compiled, and change the include in `modular.ino` to `<MCUFRIEND_kbv.h>`. If your shield uses another controller, identify its ID with a stock MCUFRIEND_kbv diagnostic example and update the sketch's `tft.begin(...)` call accordingly. The unmodified driver may require more flash than the Uno has available for this sketch.
