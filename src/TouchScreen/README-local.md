# Sketch-local TouchScreen

This folder contains a modified copy of Adafruit TouchScreen 1.1.6. `modular.ino` includes it directly, and Arduino compiles the source files under `src`. The installed Arduino library is unchanged. The original license and notices are in `license.txt`.

The `getPoint()` pressure calculation uses integer arithmetic to save program space on the Uno. It assumes the sketch's 300-ohm plate setting and 10-bit ADC readings; review the 32-bit intermediate if those values change.

To use the unmodified Adafruit TouchScreen library, install it through Arduino Library Manager, move this local `TouchScreen` folder **out of the sketch's `src` directory** so its `.cpp` is no longer compiled, and change the include in `modular.ino` to `<TouchScreen.h>`. The unmodified calculation may increase the Uno's flash usage.
