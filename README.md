# Enigma simulator

This Enigma simulator runs on an **Arduino Uno** with a portrait **240 × 320 ILI9341 MCUFRIEND style TFT shield with resistive touch**. It shows the keyboard, lamps, rotor setup, plugboard, and a short output tape on the display.

## Features

- On the rotor setup screen, choose from the models included in the build: Enigma I (A), Enigma I (B/C), M3, M4, Luftwaffe, Swiss K, and Rocket I (Railway Enigma). The available rotors and reflectors change with the model.
- Set rotor positions and ring settings, move compatible wheels between the machine and roller box, and inspect a wheel's side view.
- Military models accept up to 13 plugboard pairs, though ten was the customary historical maximum. The Luftwaffe model also supports an optional 40-position Uhr with 10 or fewer pairs and a configurable UKW-D reflector. Swiss K and Rocket I have no plugboard.
- Type on the touchscreen keyboard to step the rotors, light the output lamp, and print letters in groups of four on the tape. The keyboard is inactive when a required machine slot is empty.
- Load historical key settings through the **H** button.

## Hardware and build

1. Select **Arduino Uno** in the Arduino IDE and install [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library) through Library Manager. Install any dependencies requested by Library Manager.
2. Connect a compatible MCUFRIEND style ILI9341 resistive-touch shield and open `enigmaModular.ino` from this folder. Compile and upload it to the Uno.
3. If touch positions are wrong, adjust `TS_LEFT`, `TS_RT`, `TS_TOP`, and `TS_BOT` near the top of the sketch for your shield. The sketch currently uses `XP = 8`, `YP = A3`, `XM = A2`, `YM = 9`, and a 300-ohm plate setting.

The sketch calls `tft.begin(0x9341)` and the local display driver is optimized for **ILI9341**. A shield with a different display controller requires driver and initialization changes. The local copies of the display and touch libraries are compiled from `src/`; installing separate copies of those two libraries is unnecessary for this sketch.

## Using the screens

### Keyboard

Tap a letter to encipher it. Drag a rotor window to change its starting position. Tap the lock to open rotor setup, or use the bottom strip to open the plugboard when the selected model has one. Hold the tape at the upper right to tear it off. The tape keeps its contents when you switch screens.

### Rotor setup

Tap the model name to choose a model, or the red **H** button to load a historical key. Drag a mounted rotor to change its window letter. Hold a rotor to see its side view and drag there to change its ring setting; tap it again to close the view.

To remove a mounted wheel, tap its labeled empty slot in the roller box. Drag the wheel from the box into an empty, compatible machine slot to reinstall it. Tap the lock to return to the keyboard. Switching models clears the plugboard.

### Plugboard

Tap two numbered sockets to connect them. Tap a connected socket to remove its pair. The table at the top maps letters to socket numbers, from `A = 01` to `Z = 26`. Use the bottom strip to return to the keyboard. On the Luftwaffe model, tap **UHR** to enable or disable it; hold **UHR** to open the dial, then drag to set a value from `00` to `39`. Uhr is unavailable above 10 pairs, and you must disable it before adding an eleventh pair.

### Historical presets

Presets set the machine configuration, including plugboard pairs, but do not include ciphertext. The **H** button is hidden when the build has no presets. Selecting a preset clears the tape. The matching ciphertext, raw decrypts, translations, and source links are in [HISTORICAL_MESSAGES.txt](HISTORICAL_MESSAGES.txt).

The 7 July 1941 Barbarossa message has separate presets for 20/1 and 20/2 because they use different starting positions. Select 20/1 and type its ciphertext body, then select 20/2 and type its body. Switching preset, however, will delete the "printed" tape; to preserve it initialize the machine manually using the parameters provided in HISTORICAL_MESSAGES.txt.

## Choosing models at compile time

Edit [src/BuildConfig.h](src/BuildConfig.h) before compiling. Each `ENIGMA_ENABLE_*` switch defaults to `1`; set it to `0` to leave that model out. At least one model must remain enabled. The model menu shows only enabled models.

The historical menu includes presets only for enabled models, in this order: Enigma I (A), Enigma I (B/C) Barbarossa 20/1 and 20/2, M4 U-264, M3 Scharnhorst, and the 1940 Railway demonstration. Luftwaffe and Swiss K have no historical presets. `HISTORICAL_MESSAGES.txt` has the complete catalog and a separate Swiss K verification section; entries for omitted models do not appear in the device menu.

With all models enabled, this version compiles for Uno at about 31,516 bytes of flash and 809 bytes of global RAM using Arduino AVR Boards 1.8.8 and Adafruit GFX 2.0.0. Confirm the size with your installed libraries before uploading.

## Swiss K - notes

Swiss K uses the documented Swiss Air Force set of three rotors, with Swiss rotor wiring and standard Enigma stepping. Its entry wheel follows QWERTZ order, and its reflector window can be set from A to Z. On the rotor setup screen, drag the reflector to change its window position. Hold it to open the side view, then drag there to change its ring setting. The historical Swiss K had no plugboard, so the plugboard screen is unavailable. This model does not include the Swiss Army's modified 1941 stepping or its undocumented alternative rotor wirings.


## Rocket I (Railway Enigma) - notes

Rocket I uses the [Bletchley Park reconstructed Railway wheel labels and wiring](https://cryptocellar.org/pubs/enigvar.pdf). It has three moving rotors, a QWERTZ entry wheel, a settable reflector, and no plugboard. On the rotor setup screen, drag the reflector to change its window position. Hold it to open the side view, then drag there to change its ring setting. A Railway test message attributed to Turing's wartime study is available in the **H** menu and in [HISTORICAL_MESSAGES.txt](HISTORICAL_MESSAGES.txt). Reports of a surviving Railway machine give different physical wheel labels and wiring, so use the Bletchley reconstruction with this preset.

## Adding a model

The sketch handles drawing and touch in `enigmaModular.ino`. `src/EnigmaCore.*` holds stepping, signal flow, plugboard, Uhr, and wheel placement. Profiles in `src/models/` define each model's wheels, reflectors, display flags, and defaults.

`src/ModelCatalog.*` loads enabled profiles, while `src/ModelLayout.*` places wheels in the roller box and sets their touch targets. `src/models/SwissKWiring.*` and `src/models/RailwayWiring.*` contain model-specific wiring; `src/models/CommercialEntry.*` holds their shared QWERTZ entry wheel. `src/HistoricalPresets.*` compiles presets for enabled models.

Swiss K is already in the project. Its implementation shows where to define a model's wheel choices, wiring, and controls. Use these files as a guide for another machine.

1. Start with the machine's hardware. Swiss K has three numbered rotors, a settable reflector, and a QWERTZ entry wheel. It has no plugboard. Before writing code, find a source for its rotor and reflector wiring and its turnover positions.

2. Give the model a build switch and an ID. [`src/BuildConfig.h`](src/BuildConfig.h) defines `ENIGMA_ENABLE_SWISS_K` and includes it in `ENIGMA_MODEL_COUNT`. [`src/ModelCatalog.h`](src/ModelCatalog.h) adds `SwissK` to `MachineVersion` and `MODEL_SWISS_K` to `ModelFlag`. Swiss K leaves `MODEL_PLUGBOARD` out of its profile, which hides the plugboard screen and skips cable swaps. It has no historical menu preset, so it is not included in `ENIGMA_PRESET_COUNT`.

3. Define the wheels and starting setup in [`src/models/SwissK.h`](src/models/SwissK.h):

   ```cpp
   static const ModelSpec swissKProfile PROGMEM = {
       rollerBit(1) | rollerBit(2) | rollerBit(3), // rotors I, II, III
       rollerBit(14), 0,                           // UKW K; no thin rotor
       MODEL_SWISS_K,                               // no MODEL_PLUGBOARD
       {14, -1, 1, 2, 3}, 7};                       // initial wheels; "SWISS K" has 7 characters, hence "7" - this value is used for model name centering
   ```

   The first three values select the numbered rotors, reflectors, and thin rotors available for this model. The five values in the last array are the installed reflector, optional thin rotor (`-1` here), and left, middle, and right rotors. The final `7` is the length of `SWISS K`, including the space; the sketch uses it to center the name. The [wheel catalog](#wheel-catalog-and-profile-masks) explains the IDs. ID `14` is shared with other models, but Swiss K supplies its own reflector wiring.

4. Store the Swiss K wiring in [`src/models/SwissKWiring.cpp`](src/models/SwissKWiring.cpp). These are the rotor and reflector tables used by the project:

   ```cpp
   static const char rotors[3][27] PROGMEM = {
       "PEZUOHXSCVFMTBGLRINQJWAYDK",
       "ZOUESYDKFWPCIQXHMVBLGNJRAT",
       "EHRVXGAOBQUSIMZFLYNWKTPDJC"};
   static const char ukw[] PROGMEM = "IMETCGFRAYSQBZXWLHKDVUPOJN";
   ```

   The rotor strings are I, II, and III in that order. Each string gives the output contact for input contacts A through Z. For example, with the ring and window at A, rotor I maps A to P. UKW K maps A to I and I to A. Every rotor string contains each letter once; the reflector pairs contacts in both directions and maps no contact to itself. `PROGMEM` keeps these tables in flash. The table size is `27` because each 26-letter string also has a terminating byte.

   [`src/models/SwissKWiring.h`](src/models/SwissKWiring.h) declares the functions that read these tables. For each rotor contact, `rotorContact()` calculates `shift = (window - 'A') - ring`. `swissRotorContact()` adds that shift to the incoming contact, reads the corresponding letter from the table, then subtracts the shift. On the return path, it searches the table for the incoming letter to find the inverse contact. `swissReflect()` uses the same offset method with the reflector position and ring. `wrap26()` keeps contact numbers in the range 0–25, and `pgm_read_byte()` reads the tables from flash. `swissAtTurnover()` tests for Y, E, and N at the windows of rotors I, II, and III. The `.cpp` code is guarded by `#if ENIGMA_ENABLE_SWISS_K` so it can be omitted from a build.

5. Add the QWERTZ entry wheel. [`src/models/CommercialEntry.cpp`](src/models/CommercialEntry.cpp) stores `QWERTZUIOASDFGHJKPYXCVBNML`. `commercialEntryIn()` maps a pressed letter to an entry-wheel contact; `commercialEntryOut()` maps the returning contact to a lamp letter. Rocket I shares this mapping. If another model uses it, extend the compile guards in this file and `src/EnigmaCore.cpp` to include that model's build switch.

6. Register Swiss K in [`src/ModelCatalog.cpp`](src/ModelCatalog.cpp). It includes `SwissK.h`, adds `MachineVersion::SwissK` to `compiledModels`, copies `swissKProfile` in `activateModel()`, and returns `SWISS K` from `modelName()`. Each entry is guarded by `#if ENIGMA_ENABLE_SWISS_K`, so disabling the switch removes the model from the build.

7. Route the signal through the new wiring. [`src/EnigmaCore.cpp`](src/EnigmaCore.cpp) selects `swissAtTurnover()` in `rotorAtTurnover()` and `swissRotorContact()` in `rotorContact()` when `MODEL_SWISS_K` is active. In `encipherLetter()`, the signal passes through `commercialEntryIn()`, the three Swiss rotors, `swissReflect()`, the rotors in reverse, and `commercialEntryOut()`. The stepping sequence remains shared with the other three-rotor models.

   The Swiss K profile installs reflector ID `14`, and the Swiss branch calls `swissReflect()`. Enigma I (A) uses its separate UKW A table for the same ID. Swiss K omits `MODEL_PLUGBOARD`, so the signal never passes through cable swaps.

8. Check the screen and cipher behavior. [`enigmaModular.ino`](enigmaModular.ino) labels the reflector `UKW K` and lets the user adjust it. [`src/ModelLayout.cpp`](src/ModelLayout.cpp) already lays out three numbered rotors and one wide reflector; a different layout needs changes to both drawing and touch targets. Run `python tests/verify_swiss_k.py` to check that the strings are valid permutations, the reflector pairs contacts, and the worked examples match. At Swiss K's default settings, `AAAAA` produces `YLYMI` and leaves the windows at `AAF`. The Python test reads the wiring from source and does not run the AVR binary. Compile for **Arduino Uno** with Swiss K enabled and disabled, check flash and RAM use, and test the controls on the shield.

For another model, copy the closest profile and wiring files under new names. Add a build switch and catalog entry, then change the wiring or controls that differ. Historical presets are optional: add one to `src/HistoricalPresets.cpp` and `ENIGMA_PRESET_COUNT` only when you have the complete key, and cite its source in `HISTORICAL_MESSAGES.txt`. The menu fits seven models. If you add one, you may need to disable another in `src/BuildConfig.h`.

### Wheel catalog and profile masks

The wheel IDs are internal code identifiers, not numbers printed on the wheels. A model profile chooses from this catalog:

| ID | Wheel | Type |
| ---: | --- | --- |
| 0 | Beta | Thin rotor |
| 1 | I | Numbered rotor |
| 2 | II | Numbered rotor |
| 3 | III | Numbered rotor |
| 4 | Bruno (thin UKW B) | Thin reflector |
| 5 | IV | Numbered rotor |
| 6 | V | Numbered rotor |
| 7 | VI | Numbered rotor |
| 8 | VII | Numbered rotor |
| 9 | VIII | Numbered rotor |
| 10 | Gamma | Thin rotor |
| 11 | Caesar (thin UKW C) | Thin reflector |
| 12 | UKW B | Wide reflector |
| 13 | UKW C | Wide reflector |
| 14 | UKW A; UKW K in Swiss K; UKW R in Rocket I | Wide or settable reflector, depending on model |
| 15 | UKW D | Rewirable wide reflector |

The model profiles make these wheels available:

| Model | Numbered rotors | Reflectors | Thin rotors | Plugboard |
| --- | --- | --- | --- | --- |
| Enigma I (A) | I–III | UKW A | None | Yes |
| Enigma I (B/C) | I–V | UKW B, C | None | Yes |
| Enigma M3 | I–VIII | UKW B, C | None | Yes |
| Enigma M4 | I–VIII | Bruno, Caesar | Beta, Gamma | Yes |
| Luftwaffe | I–V | UKW B, C, D | None | Yes |
| Swiss K | Swiss K I–III | UKW K | None | No |
| Rocket I | Railway I–III | UKW R | None | No |

Swiss K and Rocket I reuse numbered IDs `1`–`3` and reflector ID `14`. Their wiring differs from Enigma I, even though the IDs are the same. In a `ModelSpec`, the first three values are masks for numbered rotors, reflectors, and thin rotors. `rollerBit(id)` sets one wheel's bit (`1U << id`), and `|` combines the allowed wheels. For example, `EnigmaM4.h` selects IDs `1, 2, 3, 5, 6, 7, 8, 9` for rotors I–VIII; `4, 11` for Bruno and Caesar; and `0, 10` for Beta and Gamma. These masks control which wheels fit each machine slot and appear in the roller box.

`ModelSpec` uses 16-bit masks, and `MachineState` has four wheel positions and ten ring entries. The roller-box loops expect IDs below 16; `ModelLayout.cpp` spaces sets of three, five, or eight numbered wheels. A model outside those limits needs changes to the data structures, drawing, and touch targets.

## Credits and third-party licenses

- Inspired by [Mark J. Culross's Enigma Visual Simulator](https://github.com/mjculross/Enigma_Visual_Simulator/tree/master).
- [MCUFRIEND_kbv](https://github.com/prenticedavid/MCUFRIEND_kbv) by David Prentice is included as a trimmed, sketch-local copy under `src/MCUFRIEND_kbv`. Its FreeBSD-style license and notices for the Adafruit GFX and Arduino classes it uses are retained in [its license file](src/MCUFRIEND_kbv/license.txt).
- [Adafruit TouchScreen](https://github.com/adafruit/Adafruit_TouchScreen) by Limor Fried / Adafruit Industries is included as a sketch-local copy with a small arithmetic change. Its BSD license is retained in [its license file](src/TouchScreen/license.txt).
- [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library) by Adafruit Industries is an installed dependency, distributed under a [BSD license](https://github.com/adafruit/Adafruit-GFX-Library/blob/master/license.txt). Its Library Manager dependencies are installed separately.

The two local library folders also contain notes describing their changes. No license for this project's own sketch is declared here; the third-party license notices apply to their respective library code.
