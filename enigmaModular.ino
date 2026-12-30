// Enigma simulator for an ILI9341 shield with resistive touch.
#include <Adafruit_GFX.h>
#include "src/ModelCatalog.h"
#include "src/EnigmaCore.h"
#include "src/HistoricalPresets.h"
#include "src/ModelLayout.h"
#include "src/MCUFRIEND_kbv/MCUFRIEND_kbv.h"
#include "src/TouchScreen/TouchScreen.h"
#include <avr/pgmspace.h>

MCUFRIEND_kbv tft;

// The touchscreen shares A3 and A2 with the display.
constexpr uint8_t YP = A3, XM = A2, YM = 9, XP = 8;
constexpr uint16_t X_PLATE_OHMS = 300;

// Raw touch calibration (needs adjustment for other shields)
const int TS_LEFT = 920, TS_RT = 120, TS_TOP = 70, TS_BOT = 900;

constexpr int MINPRESSURE = 200, MAXPRESSURE = 1000;
TouchScreen ts(XP, YP, XM, YM, X_PLATE_OHMS);

// RGB565 display colors
constexpr uint16_t WHITE = 0xFFFF, BLACK = 0x0000, RED = 0xF800;
constexpr uint16_t DARK_GRAY = 0x29C5, YELLOW = 0xFFE0;

struct KeyInfo {
  char label;
  int x, y;  // Upper-left corner of the key's bounding box
  int r;
};

KeyInfo keyInfoAt(int index, bool indicator);

struct RotorWindow {
  int x, y, w, h;      // Position and dimensions of the window
};

struct Plug {
  int x, y;           // Top-left corner of the plug area
  int width, height;  // Dimensions of the plug
  bool isSelected;    // Whether the plug is selected

  Plug() : x(0), y(0), width(0), height(0), isSelected(false) {}

  Plug(int x, int y, int width, int height, bool isSelected)
      : x(x), y(y), width(width), height(height), isSelected(isSelected) {}
};

Plug plugs[26];

static const int NUM_INDICATORS = NUM_KEYS;
bool isEnigmaI() { return modelHas(MODEL_NUMERIC_WINDOWS); }
const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
const int numLetters = 26;

// Keyboard and lamp order; naval plugboard sockets are numbered separately.
const char keyLetters[] PROGMEM = "QWERTZUIOASDFGHJKPYXCVBNML";

// Coordinates of 26 equally spaced "contacts" on a roller's side view
const int8_t sideViewRing[26][2] PROGMEM = {
    {0, -64},   {15, -62},  {30, -57},  {42, -48},  {53, -36}, {60, -23}, {64, -8},
    {64, 8},    {60, 23},   {53, 36},   {42, 48},   {30, 57},  {15, 62},  {0, 64},
    {-15, 62},  {-30, 57},  {-42, 48},  {-53, 36},  {-60, 23}, {-64, 8},  {-64, -8},
    {-60, -23}, {-53, -36}, {-42, -48}, {-30, -57}, {-15, -62}};

char keyLetterAt(int index) {
  return (char)pgm_read_byte(&keyLetters[index]);
}

KeyInfo keyInfoAt(int index, bool indicator) {
  int row = (index < 9) ? 0 : ((index < 17) ? 1 : 2);
  int column = index - ((row == 0) ? 0 : ((row == 1) ? 9 : 17));
  KeyInfo key = {keyLetterAt(index), (row == 1 ? 16 : 3) + column * 26,
                 (indicator ? 115 : 221) + row * 32, 11};
  return key;
}

const int numRows = 3;            // Number of rows in the plugboard
const int numColumns = 17;        // Number of columns in the plugboard
const int padding = 14;           // Padding on both sides of the plugboard
const int rectWidth = 10;         // Width of each plug rectangle
const int rectHeight = 20;        // Height of each plug rectangle
const int spacing = 10;           // Vertical spacing between rows
const int outerCircleRadius = 3;  // Radius of the outer circle
const int innerCircleRadius = 2;  // Radius of the inner circle

int startY = 180;  // Starting Y-coordinate for the plugboard

void drawRotors();
void drawRotor(int rotorIndex);
void drawLockScreenRotorConnectorsAndReflector();
void updateRotorLetter(int rotorIndex, int direction);
void stepRotors();
void checkRotorDrag(int touchX, int touchY, bool isTouchReleased);
void drawKeyboard();
void drawVersionMenu();
void printModelName(MachineVersion version);
void selectVersion(MachineVersion version);
void printWindowValue(char letter);
void drawPrintingTape();
void appendTapeCell(char letter);
void appendPrintedLetter(char letter);
void drawPlugboardScreen();
void drawUhrTab();
void clearPlugboard();
void drawUhrDial();
void drawUhrDialValue();
void drawLockSplashScreen();
void drawRollerBox();
void drawRollerSideView(int8_t rollerId);
void drawRingSettingLetter(int8_t rollerId);
void drawUKWDEditor();
void printSocketNumber(uint8_t socketIndex);
int8_t ringIndexForRoller(int8_t rollerId);
int8_t lockScreenRollerAt(int16_t touchX, int16_t touchY);
int8_t machineSlotAt(int16_t touchX, int16_t touchY);
int8_t boxRollerAt(int16_t touchX, int16_t touchY);
int8_t machineSlotForRoller(int8_t rollerId);
bool machineComplete();
bool installRoller(int8_t rollerId, int8_t slot);
bool removeRoller(int8_t rollerId);
bool rotorAtTurnover(int8_t rollerId, char letter);
char encipherLetter(char input);
void drawNumberedLabel(int8_t rollerId, int16_t centerX, int16_t y);
void drawLockScreenRotor(int rotorIndex);
void drawLockScreenRotorRectangle(int rotorIndex);
void updateLockScreenRotorLetter(int rotorIndex, int direction);

RotorWindow rotors[4] = {
    {25, 60, 15, 18},  // Thin-rotor position; never steps
    {55, 60, 15, 18},  // Left numbered-rotor position
    {85, 60, 15, 18},  // Middle numbered-rotor position
    {115, 60, 15, 18}  // Right numbered-rotor position
};

// The reflector position is left of the thin-rotor position and has no window.
static const uint8_t ROTOR_I_INDEX = 1;
static const uint8_t ROTOR_II_INDEX = 2;
static const uint8_t ROTOR_III_INDEX = 3;
void initializePlugs() {
  int screenWidth = 240;                       // Screen width for the ILI9341 display
  int totalWidth = screenWidth - 2 * padding;  // Available width for plugs
  int numEffectiveColumns =
      (numColumns + 1) / 2;  // Number of actual columns (ignoring empty columns)
  int adjustedSpacing =
      (totalWidth - (numEffectiveColumns * rectWidth)) / (numEffectiveColumns - 1);

  if (adjustedSpacing < 0) {
    adjustedSpacing = 0;  // Prevent overlap
  }

  int currentIndex = 0;

  for (int row = 0; row < numRows; row++) {
    int rowOffset = (row % 2 == 0) ? 0 : (adjustedSpacing + rectWidth) / 2;

    // The middle row starts half a socket to the right.
    for (int col = row % 2; col < numColumns; col += 2) {
      if (currentIndex >= NUM_KEYS) return;

      int x = padding + rowOffset + (col / 2) * (rectWidth + adjustedSpacing);
      int y = startY + row * (rectHeight + spacing);

      plugs[currentIndex] = Plug(x, y, rectWidth, rectHeight, false);
      currentIndex++;
    }
  }
}

enum class Screen : uint8_t { Keyboard, Plugboard, Lock, VersionMenu, HistoricalMenu };
Screen currentScreen = Screen::Keyboard;
void showScreen(Screen next);
void drawHistoricalMenu();
void selectHistoricalMessage(uint8_t index);
static const int16_t HISTORICAL_MENU_TOP = 55;
static const int16_t HISTORICAL_MENU_STEP = 34;
static const int16_t MODEL_MENU_TOP = 45;
static const int16_t MODEL_MENU_STEP = 30;
static const int16_t ROLLER_BOX_TOP = 208;
static const unsigned long ROLLER_LONG_PRESS_MS = 600;
static const int16_t ROLLER_LONG_PRESS_SLOP = 5;
int8_t activeRollerSideView = -1;
bool ukwDEditorVisible = false;
int8_t ukwDSelected = -1;
int8_t pendingLongPressRoller = -1;
unsigned long longPressStartTime = 0;
int16_t longPressStartX = 0;
int16_t longPressStartY = 0;
bool sideViewPressOnRoller = false;
bool sideViewPressOnSchematic = false;
bool sideViewDragging = false;
unsigned long sideViewPressStartTime = 0;
int16_t sideViewPressStartX = 0;
int16_t sideViewPressStartY = 0;
int16_t sideViewLastY = 0;
int8_t boxDragRoller = -1;
int16_t lastValidTouchX = -1;
int16_t lastValidTouchY = -1;
static const uint8_t TAPE_TAB_WIDTH = 9;
static const uint8_t TAPE_CHAR_PITCH = 7;
static const uint8_t TAPE_MAX_CHARS = 33;  // 9 + 33 * 7 = 240 screen pixels.
static const uint8_t TAPE_Y = 2;
static const uint8_t TAPE_HEIGHT = 16;
static const unsigned long TAPE_TEAR_HOLD_MS = 600;
char tapeLetters[TAPE_MAX_CHARS];
uint8_t tapeLetterCount = 0;
uint8_t tapeGroupCount = 0;
bool tapePressActive = false;
unsigned long tapePressStartTime = 0;
bool uhrDialVisible = false;
bool uhrPressActive = false;
bool uhrDialDragged = false;
bool uhrTabPress = false;
unsigned long uhrPressStartTime = 0;
int16_t uhrPressStartX = 0;
int16_t uhrPressStartY = 0;
int16_t uhrLastY = 0;

int lastLitIndicator = -1;  // Lit lamp while a key is held
int lastTouchY = -1;
int draggedRotor = -1;
bool isDraggingRotor = false;
int lastClickedPlug = -1;  // Index of the last clicked plug (-1 means none)

void setup() {
  activateModel(defaultModel());
  resetModelSetup();
  tft.begin(0x9341);  // Hardcoding ILI9341 ID avoids linking runtime controller detection.
  tft.setRotation(0);

  initializePlugs();
  clearPlugboard();
  showScreen(Screen::Keyboard);

  pinMode(13, OUTPUT);  // used as scope pin during touch read
}

void loop() {
  checkTouch();
}

void showScreen(Screen next) {
  if (next == Screen::Plugboard && !modelHas(MODEL_PLUGBOARD)) next = Screen::Keyboard;
  activeRollerSideView = -1;
  ukwDEditorVisible = false;
  ukwDSelected = -1;
  pendingLongPressRoller = -1;
  sideViewPressOnRoller = false;
  sideViewPressOnSchematic = false;
  sideViewDragging = false;
  boxDragRoller = -1;
  uhrDialVisible = false;
  uhrPressActive = false;
  uhrTabPress = false;
  currentScreen = next;
  switch (next) {
    case Screen::Keyboard:
      drawKeyboard();
      drawRotors();
      break;
    case Screen::Plugboard:
      drawPlugboardScreen();
      break;
    case Screen::Lock:
      drawLockSplashScreen();
      break;
    case Screen::VersionMenu:
      drawVersionMenu();
      break;
    case Screen::HistoricalMenu:
      drawHistoricalMenu();
      break;
  }
}

void drawKeyboard() {
  tft.fillScreen(BLACK);
  drawIndicators();  // Draw the indicators in the middle of the screen
  drawAllKeys();
  drawGrayHorizontalLine(216);
  drawGrayHorizontalLine(248);
  drawGrayHorizontalLine(280);
  drawGrayHorizontalLine(312);

  if (modelHas(MODEL_PLUGBOARD)) drawPlugboardRectangles();
  drawEdgeLines();  // Add edge lines
  drawLock();
  drawPrintingTape();
}

void printModelName(MachineVersion version) {
  tft.print(modelName(version));
}

void drawVersionMenu() {
  tft.fillScreen(BLACK);
  drawEdgeLines();
  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(84, 35);
  tft.print(F("SELECT MODEL"));
  for (uint8_t i = 0; i < compiledModelCount(); i++) {
    MachineVersion version = compiledModelAt(i);
    int16_t top = MODEL_MENU_TOP + i * MODEL_MENU_STEP;
    tft.drawRect(28, top, 184, 30, version == currentVersion ? WHITE : DARK_GRAY);
    tft.setCursor(42, top + 11);
    printModelName(version);
  }
  tft.setCursor(108, 275);
  tft.print(F("BACK"));
}

void drawHistoricalMenu() {
  tft.fillScreen(BLACK);
  drawEdgeLines();
  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(75, 35);
  tft.print(F("HISTORICAL KEYS"));
  for (uint8_t i = 0; i < historicalPresetCount(); i++) {
    int16_t top = HISTORICAL_MENU_TOP + i * HISTORICAL_MENU_STEP;
    tft.drawRect(28, top, 184, 34, DARK_GRAY);
    tft.setCursor(42, top + 13);
    tft.print(historicalPresetName(i));
  }
  tft.setCursor(108, 275);
  tft.print(F("BACK"));
}

void selectVersion(MachineVersion next) {
  if (next != currentVersion) {
    activateModel(next);
    clearPlugboard();
    resetModelSetup();
  }
  showScreen(Screen::Lock);
}

void drawPrintingTape() {
  int16_t width = TAPE_TAB_WIDTH + tapeLetterCount * TAPE_CHAR_PITCH;
  int16_t left = tft.width() - width;
  uint16_t sand = tft.color565(230, 205, 90);
  tft.fillRect(0, TAPE_Y, tft.width(), TAPE_HEIGHT, BLACK);
  tft.fillRect(left, TAPE_Y, width, TAPE_HEIGHT, sand);
  for (uint8_t i = 0; i < tapeLetterCount; i++) {
    tft.drawChar(left + 1 + i * TAPE_CHAR_PITCH, TAPE_Y + 4, tapeLetters[i], BLACK, sand, 1);
  }
  tft.drawFastVLine(0, TAPE_Y, TAPE_HEIGHT, WHITE);
  tft.drawFastVLine(tft.width() - 1, TAPE_Y, TAPE_HEIGHT, WHITE);
}

void appendTapeCell(char letter) {
  if (tapeLetterCount == TAPE_MAX_CHARS) {
    for (uint8_t i = 1; i < TAPE_MAX_CHARS; i++) tapeLetters[i - 1] = tapeLetters[i];
    tapeLetterCount--;
  }
  tapeLetters[tapeLetterCount++] = letter;
}

void appendPrintedLetter(char letter) {
  if (tapeGroupCount == 4) {
    appendTapeCell(' ');
    tapeGroupCount = 0;
  }
  appendTapeCell(letter);
  tapeGroupCount++;
  drawPrintingTape();
}

void drawAllKeys() {
  uint16_t keyColor = machineComplete() ? WHITE : DARK_GRAY;
  for (int i = 0; i < NUM_KEYS; i++) {
    KeyInfo key = keyInfoAt(i, false);
    drawKey(key, keyColor, keyColor);
  }
}

void drawIndicators() {
  uint16_t darkGray = tft.color565(128, 128, 128);  // Gray for "off" lamps
  for (int i = 0; i < NUM_INDICATORS; i++) {
    KeyInfo indicator = keyInfoAt(i, true);
    drawKey(indicator, darkGray, darkGray);
  }
  drawGrayHorizontalLine(110);
}

void drawKey(const KeyInfo &k, uint16_t textColor, uint16_t fillColor) {
  int16_t centerX = k.x + k.r;
  int16_t centerY = k.y + k.r;

  tft.fillCircle(centerX, centerY, k.r, fillColor);  // Fill circle with specified color
  tft.fillCircle(centerX, centerY, k.r - 2, BLACK);  // Create border effect

  tft.setTextSize(2);
  tft.setTextColor(textColor);

  // One classic GFX glyph at size 2 is always 12 by 16 pixels.
  tft.setCursor(centerX - 5, centerY - 7);
  tft.print(k.label);
}

void drawEdgeLines() {
  int screenWidth = 240;
  int screenHeight = 320;

  tft.drawFastHLine(0, 0, screenWidth, WHITE);
  tft.drawFastHLine(0, screenHeight - 1, screenWidth, WHITE);
  tft.drawFastVLine(0, 0, screenHeight, WHITE);
  tft.drawFastVLine(screenWidth - 1, 0, screenHeight, WHITE);
}

void drawGrayHorizontalLine(int16_t yCoord) {
  int screenWidth = 240;
  uint16_t grayColor = tft.color565(128, 128, 128);
  tft.drawFastHLine(0, yCoord, screenWidth, grayColor);
}

void drawPlugboardRectangles() {
  int screenHeight = 320;
  int plugboardHeight = 7;
  int defaultRectWidth = 5;
  int defaultRectHeight = 3;
  int activeRectWidth = 9;
  int activeRectHeight = 9;

  uint16_t darkGrayColor = tft.color565(128, 128, 128);  // Default gray for inactive rectangles
  uint16_t darkerGrayColor = tft.color565(64, 64, 64);   // Darker gray for odd active columns
  uint16_t activeColor = WHITE;  // Active rectangle color (for even columns)

  // The outer rows share even columns. The middle row fills the gaps.
  for (int col = 0; col < 17; ++col) {
    const bool middle = col % 2;
    const int index = col / 2 + (middle ? 9 : 0);
    const Plug &socket = plugs[index];
    const bool active = socket.isSelected || (!middle && plugs[index + 17].isSelected);
    const int width = active ? activeRectWidth : defaultRectWidth;
    const int height = active ? activeRectHeight : defaultRectHeight;
    const int center = socket.x + socket.width / 2;
    tft.fillRect(center - width / 2, screenHeight - plugboardHeight, width, height,
                 active && middle ? darkerGrayColor : darkGrayColor);
  }
}

bool isWithinKey(const KeyInfo &key, int touchX, int touchY) {
  // Squared distances can overflow a 16-bit int on AVR.
  const long dx = (long)touchX - key.x - key.r;
  const long dy = (long)touchY - key.y - key.r;
  return dx * dx + dy * dy <= (long)key.r * key.r;
}

void highlightIndicator(int keyIndex) {
  uint16_t yellowColor = tft.color565(255, 255, 0);
  uint16_t darkGray = tft.color565(128, 128, 128);
  KeyInfo indicator = keyInfoAt(keyIndex, true);
  drawKey(indicator, yellowColor, darkGray);
}

void resetIndicator(int keyIndex) {
  uint16_t darkGray = tft.color565(128, 128, 128);
  KeyInfo indicator = keyInfoAt(keyIndex, true);
  drawKey(indicator, darkGray, darkGray);
}

void drawRotor(int i) {
  if (i == 0 && !modelHas(MODEL_THIN_SLOT)) return;
  uint16_t darkGray = tft.color565(90, 90, 90);
  tft.fillRect(rotors[i].x, rotors[i].y, rotors[i].w, rotors[i].h, BLACK);
  tft.drawRect(rotors[i].x, rotors[i].y, rotors[i].w, rotors[i].h, darkGray);

  // An empty slot retains the frame of the keyboard window.
  if (machine.wheels[i + 1] < 0) {
    const int cogwheelWidth = 3;
    const int cogwheelHeight = 56;
    int cogwheelX = rotors[i].x + rotors[i].w + 5;
    int cogwheelY = rotors[i].y + rotors[i].h / 2 - cogwheelHeight / 2;
    tft.fillRect(cogwheelX, cogwheelY, cogwheelWidth, cogwheelHeight, BLACK);
    tft.drawRect(cogwheelX, cogwheelY, cogwheelWidth, cogwheelHeight, darkGray);
    return;
  }
  uint16_t lightGray = tft.color565(200, 200, 200);  // Light gray for window background
  tft.fillRect(rotors[i].x + 1, rotors[i].y + 1, rotors[i].w - 2, rotors[i].h - 2, lightGray);

  // Enigma I's index rings show numbers; naval windows show letters.
  bool numbered = isEnigmaI();
  tft.setTextSize(numbered ? 1 : 2);
  tft.setTextColor(BLACK);
  int textX = rotors[i].x + (numbered ? 1 : 2);
  int textY = rotors[i].y + (numbered ? 5 : 1);
  tft.setCursor(textX, textY);
  printWindowValue(machine.positions[i]);

  updateRectangleColors(i);
}

void drawLockScreenRotorConnectorsAndReflector() {
  bool wide = !modelHas(MODEL_THIN_SLOT);
  const int16_t reflectorX = wide ? 25 : 8;
  const int16_t reflectorWidth = wide ? 15 : 9;
  const int16_t centerY = rotors[0].y + rotors[0].h / 2;
  const int16_t rollerHeight = rotors[0].h * 3;
  const int16_t reflectorHeight = rollerHeight;
  const int16_t reflectorY = centerY - reflectorHeight / 2;
  const int16_t connectorHeight = rollerHeight * 3 / 4;
  uint16_t connectorColor = tft.color565(120, 120, 120);

  if (machine.wheels[0] >= 0) {
    tft.fillRect(reflectorX, reflectorY, reflectorWidth, reflectorHeight,
                 tft.color565(200, 200, 200));
    tft.drawRect(reflectorX, reflectorY, reflectorWidth, reflectorHeight, WHITE);
    tft.setTextSize(1);
    tft.setTextColor(BLACK);
    tft.setCursor(reflectorX + (wide ? 5 : 2), centerY - 4);
    tft.print((modelHas(MODEL_SWISS_K) || modelHas(MODEL_RAILWAY))
                  ? machine.reflectorPosition : machine.wheels[0] == WIDE_A_ID
                  ? 'A'
                  : (machine.wheels[0] == WIDE_D_ID
                         ? 'D'
                         : (machine.wheels[0] == 4 || machine.wheels[0] == WIDE_B_ID ? 'B' : 'C')));
  } else {
    tft.drawRect(reflectorX, reflectorY, reflectorWidth, reflectorHeight, DARK_GRAY);
  }

  // Bridge each rotor window to its adjacent cogwheel strip.
  for (int i = 0; i < 4; i++) {
    if (machine.wheels[i + 1] < 0) continue;
    int16_t rotorRight = rotors[i].x + rotors[i].w;
    int16_t cogwheelX = rotorRight + 5;
    int16_t rotorCenterY = rotors[i].y + rotors[i].h / 2;
    tft.fillRect(rotorRight, rotorCenterY - connectorHeight / 2, cogwheelX - rotorRight,
                 connectorHeight, connectorColor);
  }
}

void drawRotors() {
  for (int i = 0; i < 4; i++) {
    drawRotor(i);
  }
}

void updateRotorLetter(int rotorIndex, int direction) {
  if (turnRotor(rotorIndex, direction)) drawRotor(rotorIndex);
}

void stepRotors() {
  uint8_t moved = advanceRotors();
  for (uint8_t i = 1; i <= 3; i++)
    if (moved & (1 << i)) drawRotor(i);
}

void checkRotorDrag(int touchX, int touchY, bool isTouchReleased) {
  const int bandHeight = 100;                          // Height of the horizontal band
  const int bandTop = rotors[0].y - (bandHeight / 2);  // Top of the band
  const int bandBottom = rotors[0].y + rotors[0].h + (bandHeight / 2);  // Bottom of the band

  if (isTouchReleased) {
    draggedRotor = -1;  // Reset dragged rotor
    lastTouchY = -1;    // Reset touch tracking
    return;
  }

  if (draggedRotor == -1) {
    for (int i = 0; i < 4; i++) {
      if (machine.wheels[i + 1] < 0) continue;
      if (touchX >= rotors[i].x && touchX <= rotors[i].x + rotors[i].w && touchY >= rotors[i].y &&
          touchY <= rotors[i].y + rotors[i].h) {
        draggedRotor = i;
        lastTouchY = touchY;
        break;
      }
    }
  } else {
    if (touchY >= bandTop && touchY <= bandBottom) {
      int deltaY = touchY - lastTouchY;
      if (abs(deltaY) > 5) {                    // Threshold for detecting a drag
        int direction = (deltaY > 0) ? -1 : 1;  // Down = 1, Up = -1
        updateRotorLetter(draggedRotor, direction);
        lastTouchY = touchY;  // Update last touch position
      }
    }
  }
}

bool touchActive = false;
bool tapHandled = false;
unsigned long lastValidTouchTime = 0;
unsigned long lastDragSampleTime = 0;
const unsigned long releaseDebounceMs = 25;
const unsigned long keyboardReleaseDebounceMs = 70;
const unsigned long dragSampleIntervalMs = 20;
const unsigned long keyboardSettleMs = 25;
int8_t keyboardCandidate = -1;
unsigned long keyboardCandidateSince = 0;
int8_t plugCandidate = -1;
unsigned long plugCandidateSince = 0;
int8_t recentPairA = -1;
int8_t recentPairB = -1;
unsigned long recentPairTime = 0;

void clearPlugboard() {
  for (uint8_t i = 0; i < NUM_KEYS; i++) plugs[i].isSelected = false;
  machine.pairCount = 0;
  machine.uhrEnabled = false;
  lastClickedPlug = -1;
  plugCandidate = -1;
  recentPairA = recentPairB = -1;
  recentPairTime = 0;
}

void selectHistoricalMessage(uint8_t index) {
  HistoricalPreset preset;
  if (!loadHistoricalPreset(index, preset)) return;

  activateModel(preset.version);
  machine.reflectorPosition = preset.windows[0];
  machine.reflectorRing = preset.rings[0] - 'A';
  machine.uhrSetting = 0;
  machine.uhrEnabled = false;
  for (uint8_t slot = 0; slot < 5; slot++) machine.wheels[slot] = preset.wheels[slot];
  for (uint8_t i = 0; i < 4; i++) machine.positions[i] = preset.windows[i];
  for (uint8_t i = 0; i < 10; i++) {
    machine.rings[i] = 0;
    machine.parkedLetters[i] = 'A';
  }
  for (uint8_t slot = 1; slot < 5; slot++) {
    if (machine.wheels[slot] < 0) continue;
    uint8_t ringIndex = ringIndexForRoller(machine.wheels[slot]);
    machine.rings[ringIndex] = preset.rings[slot - 1] - 'A';
    machine.parkedLetters[ringIndex] = preset.windows[slot - 1];
  }

  for (uint8_t i = 0; i < NUM_KEYS; i++) plugs[i].isSelected = false;
  machine.pairCount = modelHas(MODEL_PLUGBOARD) ? preset.pairCount : 0;
  for (uint8_t i = 0; i < machine.pairCount; i++) {
    uint8_t a = preset.pairs[i * 2] - 'A';
    uint8_t b = preset.pairs[i * 2 + 1] - 'A';
    machine.pairs[i][0] = a;
    machine.pairs[i][1] = b;
    plugs[a].isSelected = plugs[b].isSelected = true;
  }
  lastClickedPlug = -1;
  recentPairA = recentPairB = -1;
  recentPairTime = 0;
  tapeLetterCount = tapeGroupCount = 0;
  lastLitIndicator = -1;
  showScreen(Screen::Keyboard);
}

bool insidePlug(uint8_t index, int x, int y) {
  const Plug &plug = plugs[index];
  return x >= plug.x && x <= plug.x + plug.width && y >= plug.y && y <= plug.y + plug.height;
}

int8_t plugAt(int x, int y) {
  for (int8_t i = 0; i < NUM_KEYS; ++i) {
    if (insidePlug(i, x, y)) return i;
  }
  return -1;
}

void commitPlugTap(unsigned long now) {
  // A bouncing touch on either end could immediately undo a new connection.
  constexpr unsigned long pairDebounceMs = 200;
  if (now - recentPairTime < pairDebounceMs &&
      (plugCandidate == recentPairA || plugCandidate == recentPairB))
    return;
  const uint8_t previousPairs = machine.pairCount;
  selectPlug(plugCandidate);
  if (machine.pairCount > previousPairs) {
    recentPairA = machine.pairs[machine.pairCount - 1][0];
    recentPairB = machine.pairs[machine.pairCount - 1][1];
    recentPairTime = now;
  }
}

void finishUhrPress(unsigned long now) {
  if (uhrDialVisible) {
    if (!uhrDialDragged && now - uhrPressStartTime < ROLLER_LONG_PRESS_MS) {
      uhrDialVisible = false;
      drawPlugboardScreen();
    }
  } else if (uhrTabPress && machine.pairCount <= 10 &&
             now - uhrPressStartTime < ROLLER_LONG_PRESS_MS && lastValidTouchX >= 80 &&
             lastValidTouchX < 160 && lastValidTouchY >= 144 && lastValidTouchY < 164) {
    machine.uhrEnabled = !machine.uhrEnabled;
    if (machine.uhrEnabled && lastClickedPlug >= 0) {
      plugs[lastClickedPlug].isSelected = false;
      redrawPlug(lastClickedPlug);
      lastClickedPlug = -1;
    }
    drawUhrTab();
    drawConnectedPairs();
  } else if (plugCandidate >= 0 && now - uhrPressStartTime >= keyboardSettleMs &&
             now - uhrPressStartTime < ROLLER_LONG_PRESS_MS) {
    if (insidePlug(plugCandidate, lastValidTouchX, lastValidTouchY)) commitPlugTap(now);
  }
}

void releaseTouch(unsigned long now) {
  bool closeSideView = currentScreen == Screen::Lock && activeRollerSideView >= 0 &&
                       !ukwDEditorVisible && sideViewPressOnRoller && !sideViewDragging &&
                       now - sideViewPressStartTime < ROLLER_LONG_PRESS_MS;
  bool installedFromBox =
      currentScreen == Screen::Lock && boxDragRoller >= 0 &&
      installRoller(boxDragRoller, machineSlotAt(lastValidTouchX, lastValidTouchY));
  if (currentScreen == Screen::Plugboard && modelHas(MODEL_UHR) &&
      uhrPressActive) {
    finishUhrPress(now);
  }
  touchActive = false;
  tapHandled = false;
  tapePressActive = false;
  uhrPressActive = false;
  uhrTabPress = false;
  keyboardCandidate = -1;
  plugCandidate = -1;
  pendingLongPressRoller = -1;
  sideViewPressOnRoller = false;
  sideViewPressOnSchematic = false;
  sideViewDragging = false;
  boxDragRoller = -1;
  checkRotorDrag(-1, -1, true);
  isDraggingRotor = false;
  checkLockScreenRotorDrag(-1, -1, true);
  if (lastLitIndicator != -1) {
    resetIndicator(lastLitIndicator);
    lastLitIndicator = -1;
  }
  if (closeSideView) {
    activeRollerSideView = -1;
    drawLockSplashScreen();
  } else if (installedFromBox) {
    drawLockSplashScreen();
  }
}

void handleModelMenu(int16_t touchX, int16_t touchY, bool newPress) {
  if (newPress) {
    if (touchX >= 28 && touchX < 212) {
      for (uint8_t i = 0; i < compiledModelCount(); i++) {
        int16_t top = MODEL_MENU_TOP + i * MODEL_MENU_STEP;
        if (touchY >= top && touchY < top + 30) {
          tapHandled = true;
          selectVersion(compiledModelAt(i));
          return;
        }
      }
    }
    if (touchY >= 265 && touchY < 300) {
      tapHandled = true;
      showScreen(Screen::Lock);
    }
  }
}

void handleHistoryMenu(int16_t touchX, int16_t touchY, bool newPress) {
  if (newPress) {
    if (touchX >= 28 && touchX < 212) {
      for (uint8_t i = 0; i < historicalPresetCount(); i++) {
        int16_t top = HISTORICAL_MENU_TOP + i * HISTORICAL_MENU_STEP;
        if (touchY >= top && touchY < top + 34) {
          tapHandled = true;
          selectHistoricalMessage(i);
          return;
        }
      }
    }
    if (touchY >= 265 && touchY < 300) {
      tapHandled = true;
      showScreen(Screen::Lock);
    }
  }
}

void handleSideView(int16_t touchX, int16_t touchY, bool newPress, unsigned long now) {
  if (ukwDEditorVisible) {
    if (newPress) {
      tapHandled = true;
      if (touchY >= 184 && touchY < ROLLER_BOX_TOP && touchX >= 174) {
        ukwDEditorVisible = false;
        ukwDSelected = -1;
        drawRollerSideView(WIDE_D_ID);
      } else if (touchX >= 9 && touchX < 230 &&
                 ((touchY >= 54 && touchY < 75) || (touchY >= 82 && touchY < 103))) {
        uint8_t row = touchY >= 82;
        uint8_t socket = row * 13 + (touchX - 9) / 17;
        if (socket < 26 && socket != 9 && socket != 24) {
          if (ukwDSelected < 0)
            ukwDSelected = socket;
          else {
            if (ukwDSelected != socket && machine.ukwDPartner[ukwDSelected] != 'A' + socket) {
              uint8_t formerA = machine.ukwDPartner[ukwDSelected] - 'A';
              uint8_t formerB = machine.ukwDPartner[socket] - 'A';
              machine.ukwDPartner[ukwDSelected] = 'A' + socket;
              machine.ukwDPartner[socket] = 'A' + ukwDSelected;
              machine.ukwDPartner[formerA] = 'A' + formerB;
              machine.ukwDPartner[formerB] = 'A' + formerA;
            }
            ukwDSelected = -1;
          }
          drawUKWDEditor();
        }
      }
    }
    return;
  }
  if (newPress) {
    if (activeRollerSideView == WIDE_D_ID && touchX >= 88 && touchX < 152 && touchY >= 172 &&
        touchY < 190) {
      ukwDEditorVisible = true;
      ukwDSelected = -1;
      tapHandled = true;
      drawUKWDEditor();
      return;
    }
    if (boxRollerAt(touchX, touchY) == activeRollerSideView && removeRoller(activeRollerSideView)) {
      activeRollerSideView = -1;
      tapHandled = true;
      drawLockSplashScreen();
      return;
    }
    int32_t dx = (int32_t)touchX - 120;
    int32_t dy = (int32_t)touchY - 104;
    bool onSchematic = dx * dx + dy * dy <= 89L * 89L;
    bool onSelectedRoller = lockScreenRollerAt(touchX, touchY) == activeRollerSideView;
    sideViewPressOnRoller = onSchematic || onSelectedRoller;
    sideViewPressOnSchematic = onSchematic &&
        (ringIndexForRoller(activeRollerSideView) >= 0 ||
         ((modelHas(MODEL_SWISS_K) || modelHas(MODEL_RAILWAY)) &&
          activeRollerSideView == WIDE_A_ID));
    sideViewDragging = false;
    sideViewPressStartTime = now;
    sideViewPressStartX = touchX;
    sideViewPressStartY = touchY;
    sideViewLastY = touchY;
  } else if (sideViewPressOnSchematic) {
    if (now - sideViewPressStartTime < ROLLER_LONG_PRESS_MS) {
      if (abs(touchX - sideViewPressStartX) > ROLLER_LONG_PRESS_SLOP ||
          abs(touchY - sideViewPressStartY) > ROLLER_LONG_PRESS_SLOP) {
        sideViewPressOnSchematic = false;
        sideViewPressOnRoller = false;
      }
    } else {
      int16_t deltaY = touchY - sideViewLastY;
      if (abs(deltaY) > ROLLER_LONG_PRESS_SLOP) {
        int8_t ringIndex = ringIndexForRoller(activeRollerSideView);
        if (ringIndex >= 0) {
          uint8_t offset = machine.rings[ringIndex];
          machine.rings[ringIndex] =
              deltaY > 0 ? (offset == 0 ? 25 : offset - 1) : (offset == 25 ? 0 : offset + 1);
        } else {
          uint8_t offset = machine.reflectorRing;
          machine.reflectorRing =
              deltaY > 0 ? (offset == 0 ? 25 : offset - 1) : (offset == 25 ? 0 : offset + 1);
        }
        sideViewLastY = touchY;
        sideViewDragging = true;
        drawRingSettingLetter(activeRollerSideView);
      }
    }
  }
}

void handleLockRotors(int16_t touchX, int16_t touchY, bool newPress, unsigned long now) {
  if (newPress) {
    int8_t boxRoller = boxRollerAt(touchX, touchY);
    boxDragRoller = boxRoller >= 0 && machineSlotForRoller(boxRoller) < 0 ? boxRoller : -1;
    pendingLongPressRoller = lockScreenRollerAt(touchX, touchY);
    longPressStartTime = now;
    longPressStartX = touchX;
    longPressStartY = touchY;
  } else if (pendingLongPressRoller >= 0) {
    if (abs(touchX - longPressStartX) > ROLLER_LONG_PRESS_SLOP ||
        abs(touchY - longPressStartY) > ROLLER_LONG_PRESS_SLOP) {
      pendingLongPressRoller = -1;
    } else if (now - longPressStartTime >= ROLLER_LONG_PRESS_MS) {
      activeRollerSideView = pendingLongPressRoller;
      pendingLongPressRoller = -1;
      tapHandled = true;
      boxDragRoller = -1;
      sideViewPressOnRoller = false;
      sideViewPressOnSchematic = false;
      checkLockScreenRotorDrag(-1, -1, true);
      drawRollerSideView(activeRollerSideView);
      return;
    }
  }
  if (boxDragRoller >= 0) return;  // A box drag cannot turn a machine rotor.
  if (newPress || now - lastDragSampleTime >= dragSampleIntervalMs) {
    checkLockScreenRotorDrag(touchX, touchY, false);
    lastDragSampleTime = now;
  }
}

void handleUhrTouch(int16_t touchX, int16_t touchY, bool newPress, unsigned long now) {
  if (newPress) {
    if (!uhrDialVisible && touchY > tft.height() - 10) {
      tapHandled = true;
      showScreen(Screen::Keyboard);
      return;
    }
    uhrPressActive = true;
    uhrDialDragged = false;
    uhrPressStartTime = now;
    uhrPressStartX = touchX;
    uhrPressStartY = touchY;
    uhrLastY = touchY;
    plugCandidate = -1;
    uhrTabPress = !uhrDialVisible && machine.pairCount <= 10 && touchX >= 80 && touchX < 160 &&
                  touchY >= 144 && touchY < 164;
    if (!uhrDialVisible && !uhrTabPress) {
      plugCandidate = plugAt(touchX, touchY);
    }
  } else if (uhrPressActive && uhrDialVisible) {
    int16_t steps = (touchY - uhrLastY) / 6;
    if (steps) {
      int16_t next = machine.uhrSetting + steps;
      while (next < 0) next += 40;
      while (next >= 40) next -= 40;
      machine.uhrSetting = next;
      uhrLastY += steps * 6;
      uhrDialDragged = true;
      drawUhrDialValue();
    }
  } else if (uhrPressActive) {
    if (abs(touchX - uhrPressStartX) > ROLLER_LONG_PRESS_SLOP ||
        abs(touchY - uhrPressStartY) > ROLLER_LONG_PRESS_SLOP) {
      uhrPressActive = false;
      plugCandidate = -1;
    } else if (machine.pairCount <= 10 && now - uhrPressStartTime >= ROLLER_LONG_PRESS_MS) {
      uhrDialVisible = true;
      plugCandidate = -1;
      uhrLastY = touchY;
      drawUhrDial();
    }
  }
}

void handlePlugTouch(int16_t touchX, int16_t touchY, bool newPress, unsigned long now) {
  if (newPress) {
    plugCandidate = plugAt(touchX, touchY);
    if (plugCandidate >= 0) plugCandidateSince = now;
  } else if (plugCandidate >= 0) {
    if (!insidePlug(plugCandidate, touchX, touchY)) {
      plugCandidate = -1;
    } else if (now - plugCandidateSince >= keyboardSettleMs) {
      commitPlugTap(now);
      plugCandidate = -1;
      tapHandled = true;
    }
  }
}

void handleKeyboardTouch(int16_t touchX, int16_t touchY, bool newPress, unsigned long now) {
  const int bandHeight = 100;
  const int bandTop = rotors[0].y - (bandHeight / 2);
  const int bandBottom = rotors[0].y + rotors[0].h + (bandHeight / 2);

  if (touchY >= bandTop && touchY <= bandBottom) {
    if (newPress || now - lastDragSampleTime >= dragSampleIntervalMs) {
      checkRotorDrag(touchX, touchY, false);
      lastDragSampleTime = now;
    }
    isDraggingRotor = true;
    return;
  }

  if (lastLitIndicator != -1 || !machineComplete()) return;
  if (newPress) {
    for (int8_t i = 0; i < NUM_KEYS; i++) {
      KeyInfo key = keyInfoAt(i, false);
      if (isWithinKey(key, touchX, touchY)) {
        keyboardCandidate = i;
        keyboardCandidateSince = now;
        break;
      }
    }
    return;
  }
  if (keyboardCandidate < 0 || now - keyboardCandidateSince < keyboardSettleMs) return;

  KeyInfo key = keyInfoAt(keyboardCandidate, false);
  keyboardCandidate = -1;
  stepRotors();
  char output = encipherLetter(key.label);
  appendPrintedLetter(output);
  for (int8_t lamp = 0; lamp < NUM_INDICATORS; lamp++) {
    if (keyLetterAt(lamp) == output) {
      highlightIndicator(lamp);
      lastLitIndicator = lamp;
      break;
    }
  }
  tapHandled = true;
}

void checkTouch() {
  digitalWrite(13, HIGH);
  TSPoint p = ts.getPoint();
  digitalWrite(13, LOW);

  // Restore the shared TFT pins even when the pressure reading is invalid.
  pinMode(YP, OUTPUT);
  pinMode(XM, OUTPUT);
  digitalWrite(YP, HIGH);
  digitalWrite(XM, HIGH);

  // Ignore brief pressure dropouts during a drag.
  unsigned long now = millis();
  if (p.z < MINPRESSURE || p.z > MAXPRESSURE) {
    unsigned long releaseWait =
        currentScreen != Screen::Lock ? keyboardReleaseDebounceMs : releaseDebounceMs;
    if (!touchActive || now - lastValidTouchTime < releaseWait) return;
    releaseTouch(now);
    return;
  }

  bool newPress = !touchActive;
  touchActive = true;
  lastValidTouchTime = now;
  if (newPress) lastDragSampleTime = now;
  if (tapHandled) return;

  int16_t touchX = map(p.x, TS_LEFT, TS_RT, 0, tft.width());  // handles reversed ends
  int16_t touchY = map(p.y, TS_TOP, TS_BOT, 0, tft.height());

  touchX = constrain(touchX, 0, tft.width() - 1);
  touchY = constrain(touchY, 0, tft.height() - 1);
  lastValidTouchX = touchX;
  lastValidTouchY = touchY;

  if (currentScreen == Screen::Keyboard && keyboardCandidate >= 0) {
    KeyInfo key = keyInfoAt(keyboardCandidate, false);
    if (!isWithinKey(key, touchX, touchY)) keyboardCandidate = -1;
  }

  bool onTape = currentScreen == Screen::Keyboard && touchY < TAPE_Y + TAPE_HEIGHT + 6 &&
                touchX >= tft.width() - TAPE_TAB_WIDTH - tapeLetterCount * TAPE_CHAR_PITCH - 6;
  if (currentScreen == Screen::Keyboard && (tapePressActive || (newPress && onTape))) {
    if (newPress) {
      tapePressActive = true;
      tapePressStartTime = now;
    }
    if (!onTape) {
      tapePressStartTime = now;
    } else if (now - tapePressStartTime >= TAPE_TEAR_HOLD_MS) {
      tapeLetterCount = 0;
      tapeGroupCount = 0;
      drawPrintingTape();
      tapHandled = true;
    }
    return;
  }

  if (currentScreen == Screen::VersionMenu) {
    handleModelMenu(touchX, touchY, newPress);
    return;
  }

  if (currentScreen == Screen::HistoricalMenu) {
    handleHistoryMenu(touchX, touchY, newPress);
    return;
  }

  if (currentScreen == Screen::Lock && activeRollerSideView >= 0) {
    handleSideView(touchX, touchY, newPress, now);
    return;  // The overlay blocks all other lock-screen controls.
  }

  if (currentScreen == Screen::Lock && newPress) {
    if (touchX >= 140 && touchY >= 42 && touchY < 62) {
      tapHandled = true;
      showScreen(Screen::VersionMenu);
      return;
    }
    if (historicalPresetCount() && isWithinLockArea(touchX, touchY, 202, 90, 10)) {
      tapHandled = true;
      showScreen(Screen::HistoricalMenu);
      return;
    }
  }

  int lockCenterX = 170, lockCenterY = 90, lockOuterRadius = 10;

  if (isWithinLockArea(touchX, touchY, lockCenterX, lockCenterY, lockOuterRadius)) {
    if (newPress) {
      tapHandled = true;
      showScreen(currentScreen == Screen::Lock ? Screen::Keyboard : Screen::Lock);
    }
    return;
  }

  if (currentScreen == Screen::Lock) {
    handleLockRotors(touchX, touchY, newPress, now);
    return;
  }

  if (currentScreen == Screen::Plugboard && modelHas(MODEL_UHR)) {
    handleUhrTouch(touchX, touchY, newPress, now);
    return;
  }

  if (touchY > tft.height() - 10) {
    if (newPress && !isDraggingRotor && lastLitIndicator == -1) {
      tapHandled = true;
      if (modelHas(MODEL_PLUGBOARD))
        showScreen(currentScreen == Screen::Plugboard ? Screen::Keyboard : Screen::Plugboard);
    }
    return;
  }

  if (currentScreen == Screen::Plugboard) {
    handlePlugTouch(touchX, touchY, newPress, now);
    return;
  }

  handleKeyboardTouch(touchX, touchY, newPress, now);
}

void printSocketNumber(uint8_t socketIndex) {
  uint8_t number = socketIndex + 1;
  tft.print((char)('0' + number / 10));
  tft.print((char)('0' + number % 10));
}

void printWindowValue(char letter) {
  if (isEnigmaI())
    printSocketNumber(letter - 'A');
  else
    tft.print(letter);
}

void drawPlugboardScreen() {
  tft.fillScreen(BLACK);

  // Lid-style guide: socket 01 is A, through socket 26 being Z.
  bool isUhr = modelHas(MODEL_UHR);
  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  for (uint8_t i = 0; i < NUM_KEYS; i++) {
    tft.setCursor(isUhr ? 20 + (i / 9) * 75 : 42 + (i / 13) * 120,
                  isUhr ? 10 + (i % 9) * 15 : 10 + (i % 13) * 11);
    tft.print((char)('A' + i));
    tft.print(' ');
    tft.print('=');
    tft.print(' ');
    printSocketNumber(i);
  }

  if (isUhr) drawUhrTab();

  for (uint8_t i = 0; i < NUM_KEYS; i++) redrawPlug(i);

  drawConnectedPairs();
  drawEdgeLines();
}

void drawUhrTab() {
  // White: available; yellow: selected; gray: unavailable with >10 pairs.
  uint16_t color = machine.pairCount > 10 ? DARK_GRAY : (machine.uhrEnabled ? YELLOW : WHITE);
  tft.fillRect(80, 144, 80, 20, BLACK);
  tft.drawRect(80, 144, 80, 20, color);
  tft.setTextSize(1);
  tft.setTextColor(color);
  tft.setCursor(102, 150);
  tft.print(F("UHR "));
  tft.drawChar(126, 150, '0' + machine.uhrSetting / 10, color, BLACK, 1);
  tft.drawChar(132, 150, '0' + machine.uhrSetting % 10, color, BLACK, 1);
}

void drawUhrDialValue() {
  tft.fillRect(97, 73, 46, 32, DARK_GRAY);
  tft.drawChar(102, 77, '0' + machine.uhrSetting / 10, YELLOW, DARK_GRAY, 3);
  tft.drawChar(120, 77, '0' + machine.uhrSetting % 10, YELLOW, DARK_GRAY, 3);
}

void drawUhrDial() {
  // Modal overlay: no plug can be edited while this view is shown.
  tft.fillRect(20, 10, 200, 158, BLACK);
  tft.drawRect(20, 10, 200, 158, WHITE);
  tft.setTextSize(1);
  tft.setTextColor(YELLOW);
  tft.setCursor(111, 19);
  tft.print(F("UHR"));
  tft.fillCircle(120, 89, 52, DARK_GRAY);
  tft.drawCircle(120, 89, 52, WHITE);
  tft.drawCircle(120, 89, 36, WHITE);
  drawUhrDialValue();
  tft.setTextColor(WHITE);
  tft.setCursor(69, 155);
  tft.print(F("DRAG TO SET 00-39"));
}

void updateRectangleColors(int rotorIndex) {
  uint16_t white = WHITE;
  uint16_t darkGray = tft.color565(150, 150, 150);

  int rectWidth = 3;                   // 3-pixel wide rectangle
  int rectHeight = 56;                 // Total height of the rectangle
  int sectionHeight = rectHeight / 7;  // Height of each section (8 pixels)

  int rectX = rotors[rotorIndex].x + rotors[rotorIndex].w + 5;
  int rectY = rotors[rotorIndex].y + (rotors[rotorIndex].h / 2) - (rectHeight / 2);

  int currentIndex = strchr(letters, machine.positions[rotorIndex]) - letters;
  bool isOdd = currentIndex % 2 != 0;

  for (int j = 0; j < 7; j++) {
    uint16_t color = ((j % 2 == 0) == isOdd) ? white : darkGray;  // Alternate colors
    tft.fillRect(rectX, rectY + (j * sectionHeight), rectWidth, sectionHeight, color);
  }
}

void selectPlug(uint8_t i) {
  // A pending cable end cannot be joined to a socket already in another pair.
  if (lastClickedPlug >= 0 && lastClickedPlug != i && plugs[i].isSelected) return;

  if (plugs[i].isSelected) {
    plugs[i].isSelected = false;
    if (lastClickedPlug == i) {
      lastClickedPlug = -1;
    } else {
      for (uint8_t pair = 0; pair < machine.pairCount; pair++) {
        if (machine.pairs[pair][0] != i && machine.pairs[pair][1] != i) continue;
        uint8_t other =
            machine.pairs[pair][0] == i ? machine.pairs[pair][1] : machine.pairs[pair][0];
        plugs[other].isSelected = false;
        redrawPlug(other);
        for (uint8_t next = pair; next + 1 < machine.pairCount; next++) {
          machine.pairs[next][0] = machine.pairs[next + 1][0];
          machine.pairs[next][1] = machine.pairs[next + 1][1];
        }
        machine.pairCount--;
        break;
      }
    }
  } else {
    // With Uhr selected, even a pending cable end cannot create pair 11.
    if (machine.pairCount >=
        (modelHas(MODEL_UHR) && machine.uhrEnabled ? 10 : MAX_PLUG_PAIRS))
      return;
    plugs[i].isSelected = true;
    if (lastClickedPlug < 0) {
      lastClickedPlug = i;
    } else {
      machine.pairs[machine.pairCount][0] = lastClickedPlug;
      machine.pairs[machine.pairCount][1] = i;
      machine.pairCount++;
      lastClickedPlug = -1;
    }
  }
  if (modelHas(MODEL_UHR)) {
    drawUhrTab();
  }
  redrawPlug(i);
  drawConnectedPairs();
}

void redrawPlug(int index) {
  uint16_t lightGrayColor = tft.color565(150, 150, 150);
  uint16_t blackColor = BLACK;
  uint16_t selectedColor = YELLOW;
  uint16_t darkGrayColor = tft.color565(90, 90, 90);

  int x = plugs[index].x;
  int y = plugs[index].y;

  if (plugs[index].isSelected) {
    tft.fillRoundRect(x, y, plugs[index].width - 1, plugs[index].height + 1, 3, darkGrayColor);
    tft.drawRoundRect(x, y, plugs[index].width - 1, plugs[index].height + 1, 3, WHITE);
  } else {
    tft.fillRect(x - 2, y - 2, plugs[index].width + 4, plugs[index].height + 4, blackColor);

    int circleCenterX = x + plugs[index].width / 2 - 1;
    int circleTopY = y + outerCircleRadius;
    int circleBottomY = y + plugs[index].height - outerCircleRadius;

    tft.fillCircle(circleCenterX, circleTopY, outerCircleRadius, lightGrayColor);
    tft.fillCircle(circleCenterX, circleBottomY, outerCircleRadius, lightGrayColor);
    tft.fillCircle(circleCenterX, circleTopY, innerCircleRadius, blackColor);
    tft.fillCircle(circleCenterX, circleBottomY, innerCircleRadius, blackColor);
  }

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(x + plugs[index].width / 2 - 6, y - 10);
  printSocketNumber(index);
}

void drawConnectedPairs() {
  int startY = plugs[25].y + plugs[25].height + 20;  // 20 pixels below the last plug row
  int screenWidth = 240;                             // Screen width
  bool showUhrLeads =
      modelHas(MODEL_UHR) && machine.uhrEnabled && machine.pairCount <= 10;
  const int lineHeight = showUhrLeads ? 20 : 11;
  const int pairsPerLine = 5;
  const int pairWidth = 30;  // Five characters at text size 1: 05/08
  const int pairPitch = 46;  // 16 clear pixels between neighboring pairs

  tft.fillRect(0, startY, screenWidth, 40, BLACK);  // Clear the area for text display

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  if (modelHas(MODEL_UHR)) {
    tft.fillRect(56, 264, 128, 11, BLACK);
    if (machine.uhrEnabled) {
      tft.setTextColor(YELLOW);
      tft.setCursor(57, 266);
      tft.print(F("PAIR: LEFT=a, RIGHT=b"));
      tft.setTextColor(WHITE);
    }
  }

  // Center each line independently, including a partially filled last line.
  for (int i = 0; i < machine.pairCount; i++) {
    int line = i / pairsPerLine;
    int pairsOnLine = machine.pairCount - line * pairsPerLine;
    if (pairsOnLine > pairsPerLine) pairsOnLine = pairsPerLine;
    int lineWidth = (pairsOnLine - 1) * pairPitch + pairWidth;
    int16_t pairX = (screenWidth - lineWidth) / 2 + (i % pairsPerLine) * pairPitch;
    if (showUhrLeads) {
      tft.setTextColor(YELLOW);
      tft.setCursor(pairX + 10, startY + line * lineHeight);
      if (i == 9) tft.print('1');
      tft.print((char)(i == 9 ? '0' : '1' + i));
      // Ordered lead number; left=a (red), right=b (black).
      tft.setTextColor(WHITE);
    }
    tft.setCursor(pairX, startY + line * lineHeight + (showUhrLeads ? 10 : 0));
    printSocketNumber(machine.pairs[i][0]);
    tft.print('/');
    printSocketNumber(machine.pairs[i][1]);
  }

  drawEdgeLines();
}

void drawPlugHitboxes() {
  uint16_t debugColor = RED;  // Color for the hitbox (red for debugging)

  // Iterate through all plugs
  for (int i = 0; i < 26; i++) {
    // Draw a rectangle around the hitbox area
    tft.drawRect(plugs[i].x, plugs[i].y, plugs[i].width, plugs[i].height, debugColor);
  }
}

void drawLockShape(int centerX, int centerY, int outerRadius, int innerRadius, int lockWidth,
                   int lockHeight, uint16_t outerColor, uint16_t innerColor, uint16_t lockColor) {
  tft.fillCircle(centerX, centerY, outerRadius, outerColor);

  tft.fillCircle(centerX, centerY, innerRadius, innerColor);

  tft.fillCircle(centerX, centerY, innerRadius - 2, outerColor);

  int rectX = centerX - lockWidth / 2;
  int rectY = centerY;  // Positioned within the inner circle
  tft.fillRect(rectX, rectY, lockWidth, lockHeight, lockColor);
}

void drawLock() {
  int lockCenterX = 170;  // Example position, adjust as needed
  int lockCenterY = 90;   // Example position, adjust as needed
  int outerRadius = 10;   // Outer circle radius
  int innerRadius = 8;    // Inner circle radius
  int lockWidth = 3;      // Width of the lock rectangle
  int lockHeight = 8;     // Height of the lock rectangle

  uint16_t outerColor = tft.color565(128, 128, 128);  // Gray for the outer circle
  uint16_t innerColor = BLACK;                        // Black for the inner circle
  uint16_t lockColor = BLACK;                         // Black for the rectangle lock

  drawLockShape(lockCenterX, lockCenterY, outerRadius, innerRadius, lockWidth, lockHeight,
                outerColor, innerColor, lockColor);
}

bool isWithinLockArea(int touchX, int touchY, int lockCenterX, int lockCenterY, int outerRadius) {
  long dx = (long)touchX - (long)lockCenterX;
  long dy = (long)touchY - (long)lockCenterY;
  return (dx * dx + dy * dy <= (long)outerRadius * (long)outerRadius);
}

// Machine positions use the same centers as the four keyboard windows.
int8_t machineSlotAt(int16_t touchX, int16_t touchY) {
  int16_t centerY = rotors[0].y + rotors[0].h / 2;
  bool wideReflector = !modelHas(MODEL_THIN_SLOT);
  int16_t reflectorX = wideReflector ? 25 : 3;
  int16_t reflectorHalfHeight = 27;
  if (touchX >= reflectorX && touchX < reflectorX + 18 && touchY >= centerY - reflectorHalfHeight &&
      touchY < centerY + reflectorHalfHeight)
    return 0;

  for (int i = modelHas(MODEL_THIN_SLOT) ? 0 : 1; i < 4; i++) {
    int16_t rollerHeight = rotors[i].h * 3;
    int16_t rollerY = rotors[i].y + rotors[i].h / 2 - rollerHeight / 2;
    if (touchX >= rotors[i].x - 3 && touchX < rotors[i].x + rotors[i].w + 3 &&
        touchY >= rollerY - 3 && touchY < rollerY + rollerHeight + 3)
      return i + 1;
  }
  return -1;
}

// IDs 0=Beta, 1-3=I-III, 4=Bruno, 5-9=IV-VIII, 10=Gamma,
// 11=Caesar, 12=wide UKW B, 13=wide UKW C, 14=wide UKW A, 15=UKW D.
// Box geometry and hit testing live together in ModelLayout.cpp.

int8_t lockScreenRollerAt(int16_t touchX, int16_t touchY) {
  int8_t slot = machineSlotAt(touchX, touchY);
  if (slot >= 0) return machine.wheels[slot];
  int8_t rollerId = boxRollerAt(touchX, touchY);
  return rollerId >= 0 && machineSlotForRoller(rollerId) < 0 ? rollerId : -1;
}

void drawNumberedLabel(int8_t rollerId, int16_t centerX, int16_t y) {
  int8_t number = rollerId <= 3 ? rollerId : rollerId - 1;
  int8_t length = number <= 3 ? number : (number == 4 ? 2 : number - 4);
  tft.setCursor(centerX - 3 * length, y);
  if (number == 4) {
    tft.print(F("IV"));
  } else if (number >= 5) {
    tft.print('V');
    for (int8_t j = 5; j < number; j++) tft.print('I');
  } else {
    for (int8_t j = 0; j < number; j++) tft.print('I');
  }
}

void drawLockSplashScreen() {
  tft.fillScreen(BLACK);            // Fill screen with black
  drawLock();                       // Draw the lock at the same position
  drawLockScreenRotors();           // Draw the large rectangles with letters
  drawLockScreenRotorRectangles();  // Draw the extended rectangles with 9 sections
  drawLockScreenLamps();            // Add any additional placeholder graphics or text here

  // Label occupied machine positions; empty outlines remain available as drop targets.
  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  for (int i = 0; i < 4; i++) {
    int8_t rollerId = machine.wheels[i + 1];
    if (rollerId < 0) continue;
    int16_t centerX = rotors[i].x + rotors[i].w / 2;
    if (rollerId == 0 || rollerId == 10) {
      tft.setCursor(centerX - (rollerId == 0 ? 12 : 15), 20);
      if (rollerId == 0)
        tft.print(F("BETA"));
      else
        tft.print(F("GAMMA"));
    } else {
      drawNumberedLabel(rollerId, centerX, 20);
    }
  }
  // Center the model name in the space beyond the rightmost rotor/cogwheel,
  // level with the top character inside the large rotor drawing.
  tft.setCursor(189 - 3 * activeModel.nameLength, 48);
  printModelName(currentVersion);
  if (historicalPresetCount()) {
    tft.fillCircle(202, 90, 7, RED);
    tft.drawCircle(202, 90, 7, WHITE);
    tft.drawChar(200, 87, 'H', WHITE, RED, 1);
  }
  drawRollerBox();
}

void drawRingSettingLetter(int8_t rollerId) {
  int8_t ringIndex = ringIndexForRoller(rollerId);
  bool settableReflector = (modelHas(MODEL_SWISS_K) || modelHas(MODEL_RAILWAY)) &&
                           rollerId == WIDE_A_ID;
  if (ringIndex < 0 && !settableReflector) return;
  // Keep the compact readout clear of the wheel's lower rim.
  tft.fillRect(8, 178, 40, 12, BLACK);
  tft.setTextSize(1);
  tft.setTextColor(RED);
  tft.setCursor(10, 180);
  uint8_t setting = settableReflector ? machine.reflectorRing : machine.rings[ringIndex];
  tft.print((char)('A' + setting));
  tft.print(F(" / "));
  printSocketNumber(setting);
}

void drawRollerSideView(int8_t rollerId) {
  const int16_t centerX = 120;
  const int16_t centerY = 104;
  uint16_t silver = tft.color565(205, 202, 190);
  uint16_t steel = tft.color565(105, 108, 108);
  uint16_t darkSteel = tft.color565(36, 40, 43);
  uint16_t gold = tft.color565(244, 210, 95);

  // Cover only the upper lock-screen area. The roller box stays visible.
  tft.fillRect(0, 0, tft.width(), ROLLER_BOX_TOP, BLACK);
  tft.drawFastHLine(0, ROLLER_BOX_TOP - 1, tft.width(), WHITE);

  // Scalloped outer rim, concentric metal rings, and 26 contact pins.
  for (int i = 0; i < 26; i++) {
    int8_t ux = (int8_t)pgm_read_byte(&sideViewRing[i][0]);
    int8_t uy = (int8_t)pgm_read_byte(&sideViewRing[i][1]);
    tft.fillCircle(centerX + (int16_t)ux * 80 / 64, centerY + (int16_t)uy * 80 / 64, 8, silver);
  }
  tft.fillCircle(centerX, centerY, 78, silver);
  tft.drawCircle(centerX, centerY, 76, WHITE);
  tft.fillCircle(centerX, centerY, 70, steel);
  tft.drawCircle(centerX, centerY, 68, silver);
  tft.fillCircle(centerX, centerY, 62, darkSteel);
  tft.drawCircle(centerX, centerY, 60, steel);

  for (int i = 0; i < 26; i++) {
    int8_t ux = (int8_t)pgm_read_byte(&sideViewRing[i][0]);
    int8_t uy = (int8_t)pgm_read_byte(&sideViewRing[i][1]);
    tft.fillCircle(centerX + (int16_t)ux * 53 / 64, centerY + (int16_t)uy * 53 / 64, 4, gold);
  }

  tft.fillCircle(centerX, centerY, 31, BLACK);
  tft.drawCircle(centerX, centerY, 31, steel);
  const int16_t screwX[3] = {centerX, centerX - 18, centerX + 18};
  const int16_t screwY[3] = {centerY - 23, centerY + 18, centerY + 18};
  for (int i = 0; i < 3; i++) {
    tft.fillCircle(screwX[i], screwY[i], 5, RED);
    tft.drawFastHLine(screwX[i] - 4, screwY[i], 9, BLACK);
  }
  tft.fillCircle(centerX, centerY + 2, 12, gold);
  tft.fillCircle(centerX, centerY + 2, 8, BLACK);

  // The numbered rotors have turnover notches; Beta, Gamma, and reflectors do not.
  if ((rollerId >= 1 && rollerId <= 3) || (rollerId >= 5 && rollerId <= 9)) {
    tft.fillCircle(centerX - 52, centerY + 50, 3, RED);
  }
  drawRingSettingLetter(rollerId);

  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  uint8_t labelLength;
  switch (rollerId) {
    case 0:
      labelLength = 4;
      break;  // BETA
    case 1:
    case 6:
      labelLength = 1;
      break;  // I, V
    case 2:
    case 5:
    case 7:
      labelLength = 2;
      break;  // II, IV, VI
    case 3:
    case 8:
      labelLength = 3;
      break;  // III, VII
    case 9:
      labelLength = 4;
      break;  // VIII
    case 4:
    case 10:
    case 12:
    case 13:
    case 14:
    case 15:
      labelLength = 5;
      break;
    default:
      labelLength = 6;
      break;  // CAESAR
  }
  tft.setCursor(centerX - 3 * labelLength, 4);
  switch (rollerId) {
    case 0:
      tft.print(F("BETA"));
      break;
    case 1:
      tft.print('I');
      break;
    case 2:
      tft.print(F("II"));
      break;
    case 3:
      tft.print(F("III"));
      break;
    case 4:
      tft.print(F("BRUNO"));
      break;
    case 5:
      tft.print(F("IV"));
      break;
    case 6:
      tft.print('V');
      break;
    case 7:
      tft.print(F("VI"));
      break;
    case 8:
      tft.print(F("VII"));
      break;
    case 9:
      tft.print(F("VIII"));
      break;
    case 10:
      tft.print(F("GAMMA"));
      break;
    case 11:
      tft.print(F("CAESAR"));
      break;
    case 12:
      tft.print(F("UKW B"));
      break;
    case 13:
      tft.print(F("UKW C"));
      break;
    case 14:
      tft.print(modelHas(MODEL_RAILWAY) ? F("UKW R") :
                modelHas(MODEL_SWISS_K) ? F("UKW K") : F("UKW A"));
      break;
    case 15:
      tft.print(F("UKW D"));
      break;
  }
  if (rollerId == WIDE_D_ID) {
    tft.fillRect(88, 172, 64, 18, BLACK);
    tft.drawRect(88, 172, 64, 18, WHITE);
    tft.setCursor(102, 177);
    tft.print(F("WIRING"));
  }
  tft.setCursor(60, 197);
  tft.print(F("TAP ROLLER TO CLOSE"));
}

void drawUKWDEditor() {
  tft.fillRect(0, 0, tft.width(), ROLLER_BOX_TOP, BLACK);
  tft.drawFastHLine(0, ROLLER_BOX_TOP - 1, tft.width(), WHITE);
  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(87, 5);
  tft.print(F("UKW D WIRING"));
  tft.setCursor(43, 23);
  tft.print(F("TAP 2; FORMER MATES PAIR"));
  tft.setCursor(58, 42);
  tft.print(F("GERMAN CONTACTS"));
  for (uint8_t socket = 0; socket < 26; socket++) {
    uint8_t row = socket / 13;
    uint8_t col = socket % 13;
    int16_t x = 9 + col * 17;
    int16_t y = 57 + row * 28;
    if (socket == ukwDSelected) tft.fillRect(x, y - 3, 16, 18, RED);
    tft.setTextColor(socket == 9 || socket == 24 ? DARK_GRAY : WHITE);
    tft.setCursor(x + 5, y);
    tft.print((char)('A' + socket));
  }
  tft.setTextColor(WHITE);
  tft.setCursor(67, 112);
  tft.print(F("CURRENT PAIRS"));
  uint8_t pair = 0;
  for (uint8_t socket = 0; socket < 26; socket++) {
    uint8_t partner = machine.ukwDPartner[socket] - 'A';
    if (socket >= partner || socket == 9) continue;
    tft.setCursor(20 + (pair / 3) * 52, 131 + (pair % 3) * 17);
    tft.print((char)('A' + socket));
    tft.print('-');
    tft.print((char)('A' + partner));
    pair++;
  }
  tft.setCursor(16, 190);
  tft.print(F("J-Y FIXED"));
  tft.setCursor(185, 190);
  tft.print(F("BACK"));
}

void drawLockScreenRotor(int i) {
  if (i == 0 && !modelHas(MODEL_THIN_SLOT)) return;
  if (machine.wheels[i + 1] < 0) {
    int16_t rectHeight = rotors[i].h * 3;
    tft.drawRect(rotors[i].x, rotors[i].y + (rotors[i].h - rectHeight) / 2, rotors[i].w, rectHeight,
                 DARK_GRAY);
    return;
  }
  uint16_t lightGray = tft.color565(200, 200, 200);  // Light gray color for the rectangles

  int rectWidth = rotors[i].w * 1;   // Keep the same width as rotor
  int rectHeight = rotors[i].h * 3;  // Triple the height

  int rectX = rotors[i].x + rotors[i].w / 2 - rectWidth / 2;
  int rectY = rotors[i].y + rotors[i].h / 2 - rectHeight / 2;

  tft.fillRect(rectX, rectY, rectWidth, rectHeight, lightGray);

  char centerLetter = machine.positions[i];
  char precedingLetter = (centerLetter == 'A') ? 'Z' : centerLetter - 1;
  char followingLetter = (centerLetter == 'Z') ? 'A' : centerLetter + 1;

  bool numbered = isEnigmaI();
  tft.setTextSize(numbered ? 1 : 2);
  tft.setTextColor(BLACK);
  int textX = rectX + (numbered ? 1 : 2);
  tft.setCursor(textX, rectY + (numbered ? 5 : 2));
  printWindowValue(precedingLetter);
  tft.setCursor(textX, rectY + (numbered ? 23 : 20));
  printWindowValue(centerLetter);
  tft.setCursor(textX, rectY + (numbered ? 41 : 38));
  printWindowValue(followingLetter);
}

void drawLockScreenRotors() {
  for (int i = 0; i < 4; i++) {
    drawLockScreenRotor(i);
  }
  drawEdgeLines();
}

void checkLockScreenRotorDrag(int touchX, int touchY, bool isTouchReleased) {
  static int draggedRotor = -1;
  static int lastTouchY = -1;

  if (isTouchReleased) {
    draggedRotor = -1;
    lastTouchY = -1;
    return;
  }

  if (draggedRotor == -1) {
    if ((modelHas(MODEL_SWISS_K) || modelHas(MODEL_RAILWAY)) && machine.wheels[0] >= 0 &&
        machineSlotAt(touchX, touchY) == 0) {
      draggedRotor = -2;
      lastTouchY = touchY;
      return;
    }
    for (int i = 0; i < 4; i++) {
      if (machine.wheels[i + 1] < 0) continue;
      int rectWidth = rotors[i].w * 1;
      int rectHeight = rotors[i].h * 3;
      int rectX = rotors[i].x + rotors[i].w / 2 - rectWidth / 2;
      int rectY = rotors[i].y + rotors[i].h / 2 - rectHeight / 2;

      if (touchX >= rectX && touchX <= rectX + rectWidth && touchY >= rectY &&
          touchY <= rectY + rectHeight) {
        draggedRotor = i;
        lastTouchY = touchY;
        break;
      }
    }
  } else {
    int deltaY = touchY - lastTouchY;
    if (abs(deltaY) > 5) {
      int direction = (deltaY > 0) ? -1 : 1;
      if (draggedRotor == -2) {
        turnReflector(direction);
        drawLockScreenRotorConnectorsAndReflector();
      } else {
        updateLockScreenRotorLetter(draggedRotor, direction);
      }
      lastTouchY = touchY;
    }
  }
}

void updateLockScreenRotorLetter(int rotorIndex, int direction) {
  if (!turnRotor(rotorIndex, direction)) return;
  drawLockScreenRotor(rotorIndex);
  drawLockScreenRotorRectangle(rotorIndex);
}

void drawLockScreenRotorRectangle(int i) {
  if (machine.wheels[i + 1] < 0) return;
  uint16_t white = WHITE;
  uint16_t darkGray = tft.color565(150, 150, 150);

  int rectWidth = 3;    // Same thickness as on the keyboard screen
  int rectHeight = 72;  // Extended total height for lock screen

  int rectX = rotors[i].x + rotors[i].w + 5;  // Same horizontal offset as on keyboard
  int rectY = rotors[i].y + rotors[i].h / 2 - rectHeight / 2;  // Centered vertically

  int currentIndex = strchr(letters, machine.positions[i]) - letters;
  bool isOdd = currentIndex % 2 != 0;

  for (int j = 0; j < 9; j++) {
    int sectionHeight = rectHeight / 9;  // Calculate the height of each section
    uint16_t color =
        ((j % 2 == 0) == isOdd) ? darkGray : white;  // Alternate based on odd/even logic
    tft.fillRect(rectX, rectY + (j * sectionHeight), rectWidth, sectionHeight, color);
  }
}

void drawLockScreenRotorRectangles() {
  for (int i = 0; i < 4; i++) {
    drawLockScreenRotorRectangle(i);
  }
  drawLockScreenRotorConnectorsAndReflector();
}

void drawLockScreenLamps() {
  // Nine pixels trace the small lamp filament without linking GFX's generic
  // line rasterizer.
  static const int8_t filamentY[9] PROGMEM = {0, -2, -4, -2, 0, 2, 4, 2, 0};
  uint16_t lightGray = tft.color565(64, 64, 64);  // Light gray for the circle
  int diameterReduction = 2;                      // Diameter reduction for smaller circles

  for (int i = 0; i < NUM_INDICATORS; i++) {
    KeyInfo indicator = keyInfoAt(i, true);
    int centerX = indicator.x + indicator.r;       // Center X of the circle
    int centerY = indicator.y + indicator.r;       // Center Y of the circle
    int radius = indicator.r - diameterReduction;  // Reduced radius

    tft.fillCircle(centerX, centerY, radius, lightGray);

    for (uint8_t pixel = 0; pixel < 9; pixel++)
      tft.drawPixel(centerX - 4 + pixel, centerY + (int8_t)pgm_read_byte(&filamentY[pixel]), BLACK);
  }
}

void drawRollerBoxSlot(int16_t x, int16_t y, int16_t width, int16_t height, int16_t rollerWidth,
                       int16_t rollerHeight) {
  tft.drawRect(x, y, width, height, tft.color565(80, 80, 80));
  if (rollerWidth == 0) return;  // Installed rollers leave an empty space.

  int16_t rollerX = x + (width - rollerWidth) / 2;
  int16_t rollerY = y + (height - rollerHeight) / 2;
  tft.fillRect(rollerX, rollerY, rollerWidth, rollerHeight, tft.color565(170, 170, 170));
  tft.drawRect(rollerX, rollerY, rollerWidth, rollerHeight, WHITE);
}

void drawRollerBox() {
  tft.drawRect(8, ROLLER_BOX_TOP, 224, 104, WHITE);
  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  BoxSlot slot;
  for (int8_t id = 0; id < 16; id++) {
    if (!modelBoxSlot(id, slot)) continue;
    drawRollerBoxSlot(slot.x, slot.y, slot.width, slot.height,
                      machineSlotForRoller(id) < 0 ? slot.wheelWidth : 0, slot.wheelHeight);
    if (modelAllows(activeModel.numberedRotors, id)) {
      drawNumberedLabel(id, slot.labelX, slot.labelY);
      continue;
    }
    tft.setCursor(slot.labelX, slot.labelY);
    switch (id) {
      case 0: tft.print(F("BETA")); break;
      case 4: tft.print(F("BRUNO")); break;
      case 10: tft.print(F("GAMMA")); break;
      case 11: tft.print(F("CAESAR")); break;
      case WIDE_A_ID:
        tft.print(modelHas(MODEL_RAILWAY) ? F("UKW R") :
                  modelHas(MODEL_SWISS_K) ? F("UKW K") : F("UKW A"));
        break;
      case WIDE_B_ID: tft.print(F("UKW B")); break;
      case WIDE_C_ID: tft.print(F("UKW C")); break;
      case WIDE_D_ID: tft.print(F("UKW D")); break;
    }
  }
}
