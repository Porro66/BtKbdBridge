/*
 * IBM PC AT PS/2 + Bluetooth Keyboard Bridge
 *
 * 1. Complete Wiring Guide
 *
 * A. Bluetooth Module (HC-05 / HC-06) -> Arduino Nano (ATmega328P)
 *   - VCC -> Nano 5V
 *   - GND -> Nano GND
 *   - TXD -> Nano D6 (BT_RX, direct wire)
 *   - RXD -> Nano D7 (BT_TX, via 1k/2k resistor divider or 5V-to-3.3V level shifter)
 *
 * Signal Path                        Arduino Nano (5V)   Level Shifter (HV/LV)   HC-06 (3.3V)
 * --------------------------------------------------------------------------------------------
 * 5V Power                           5V                  HV / —                  VCC
 * 3.3V Reference                     3V3                 — / LV                  —
 * Ground                             GND                 GND / GND               GND
 * Nano TX -> HC-06 RX (5V to 3.3V)   D7 (BT_TX)          RXI / RXO               RXD
 * HC-06 TX -> Nano RX (3.3V to 5V)   D6 (BT_RX)          TXO / TXI               TXD
 *
 * B. Keyboard Pass-Through -> Arduino Nano
 *   Looking at the front face of the 5-pin DIN female socket (or solder side of male plug):
 *   - Pin 1 (Clock) : Far left of the 180-degree arc
 *   - Pin 2 (Data)  : Far right of the 180-degree arc
 *   - Pin 3 (Reset) : Next to Pin 1 (leave disconnected)
 *   - Pin 4 (GND)   : Next to Pin 2
 *   - Pin 5 (+5V)   : Center pin
 *   Note: Add 4.7k - 5.1k pull-up resistors to +5V on KBD_CLK (D3) and KBD_DATA (D4).
 *
 * Signal   Real AT Keyboard (Female DIN)   Arduino Nano              IBM PC AT (Male DIN)
 * ---------------------------------------------------------------------------------------
 * CLK      Pin 1                           D3 (Input) / D9 (Output)  Pin 1
 * DATA     Pin 2                           D4 (Input) / D8 (Output)  Pin 2
 * GND      Pin 4                           GND                       Pin 4
 * +5V      Pin 5                           5V                        Pin 5
 * NeoPixel —                               D2 (Data In)              —
 *
 * C. Linux Quick-Start Commands (MAC: 00:25:03:D0:2D:0F)
 *   bluetoothctl pair 00:25:03:D0:2D:0F
 *   bluetoothctl trust 00:25:03:D0:2D:0F
 *   sudo rfcomm bind 0 00:25:03:D0:2D:0F 1
 *   stty -F /dev/rfcomm0 9600 raw -echo
 *   printf '10 PRINT "HELLO FROM BLUETOOTH!"\rRUN\r' > /dev/rfcomm0
 *
 *   # Stop program (Ctrl+Break), clear RAM (NEW), load game, and press F2 (RUN):
 *   printf '\x03\x0e' > /dev/rfcomm0
 *   sleep 0.5
 *   ./bt_send.sh /dev/rfcomm0 star_dodger.bas
 *   printf '\x12' > /dev/rfcomm0
 */
#include <ps2dev.h>
#include <PS2KeyRaw.h>
#include <SoftwareSerial.h>
#include <Adafruit_NeoPixel.h>

//#define DEBUG 1

#define PC_CLK    9
#define PC_DATA   8

#define KBD_CLK   3  // Moved to D3 (INT1) for PS2KeyRaw hardware interrupt
#define KBD_DATA  4  // Stays on D4

#define BT_TX     7
#define BT_RX     6

#define LED_PIN   2  // Stays on D2
#define LED_COUNT 3

// Bluetooth HC-05/HC-06 on D6 (RX) and D7 (TX)
SoftwareSerial btSerial(BT_RX, BT_TX);

// Output to IBM PC AT: D9 = CLK, D8 = DATA (Arduino acts as PS/2 Device)
PS2dev pc_port(PC_CLK, PC_DATA);

// Input from Real AT Keyboard: D3 = CLK, D4 = DATA (Arduino acts as PS/2 Host)
PS2KeyRaw real_kb;

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

unsigned char leds = 0;
unsigned char prev_leds = 0;

// Lookup table for ASCII 32 (' ') to 126 ('~')
// Flat pairs: AT_Set2_ScanCode, NeedsShift (1 = yes, 0 = no)
const uint8_t ascii_to_at[] PROGMEM = {
  0x29, 0, // 32 ' '
  0x16, 1, // 33 '!'
  0x52, 1, // 34 '"'
  0x26, 1, // 35 '#'
  0x25, 1, // 36 '$'
  0x2E, 1, // 37 '%'
  0x3D, 1, // 38 '&'
  0x52, 0, // 39 '''
  0x46, 1, // 40 '('
  0x45, 1, // 41 ')'
  0x3E, 1, // 42 '*'
  0x55, 1, // 43 '+'
  0x41, 0, // 44 ','
  0x4E, 0, // 45 '-'
  0x49, 0, // 46 '.'
  0x4A, 0, // 47 '/'
  0x45, 0, // 48 '0'
  0x16, 0, // 49 '1'
  0x1E, 0, // 50 '2'
  0x26, 0, // 51 '3'
  0x25, 0, // 52 '4'
  0x2E, 0, // 53 '5'
  0x36, 0, // 54 '6'
  0x3D, 0, // 55 '7'
  0x3E, 0, // 56 '8'
  0x46, 0, // 57 '9'
  0x4C, 1, // 58 ':'
  0x4C, 0, // 59 ';'
  0x41, 1, // 60 '<'
  0x55, 0, // 61 '='
  0x49, 1, // 62 '>'
  0x4A, 1, // 63 '?'
  0x1E, 1, // 64 '@'
  0x1C, 1, // 65 'A'
  0x32, 1, // 66 'B'
  0x21, 1, // 67 'C'
  0x23, 1, // 68 'D'
  0x24, 1, // 69 'E'
  0x2B, 1, // 70 'F'
  0x34, 1, // 71 'G'
  0x33, 1, // 72 'H'
  0x43, 1, // 73 'I'
  0x3B, 1, // 74 'J'
  0x42, 1, // 75 'K'
  0x4B, 1, // 76 'L'
  0x3A, 1, // 77 'M'
  0x31, 1, // 78 'N'
  0x44, 1, // 79 'O'
  0x4D, 1, // 80 'P'
  0x15, 1, // 81 'Q'
  0x2D, 1, // 82 'R'
  0x1B, 1, // 83 'S'
  0x2C, 1, // 84 'T'
  0x3C, 1, // 85 'U'
  0x2A, 1, // 86 'V'
  0x1D, 1, // 87 'W'
  0x22, 1, // 88 'X'
  0x35, 1, // 89 'Y'
  0x1A, 1, // 90 'Z'
  0x54, 0, // 91 '['
  0x5D, 0, // 92 '\'
  0x5B, 0, // 93 ']'
  0x36, 1, // 94 '^'
  0x4E, 1, // 95 '_'
  0x0E, 0, // 96 '`'
  0x1C, 0, // 97 'a'
  0x32, 0, // 98 'b'
  0x21, 0, // 99 'c'
  0x23, 0, // 100 'd'
  0x24, 0, // 101 'e'
  0x2B, 0, // 102 'f'
  0x34, 0, // 103 'g'
  0x33, 0, // 104 'h'
  0x43, 0, // 105 'i'
  0x3B, 0, // 106 'j'
  0x42, 0, // 107 'k'
  0x4B, 0, // 108 'l'
  0x3A, 0, // 109 'm'
  0x31, 0, // 110 'n'
  0x44, 0, // 111 'o'
  0x4D, 0, // 112 'p'
  0x15, 0, // 113 'q'
  0x2D, 0, // 114 'r'
  0x1B, 0, // 115 's'
  0x2C, 0, // 116 't'
  0x3C, 0, // 117 'u'
  0x2A, 0, // 118 'v'
  0x1D, 0, // 119 'w'
  0x22, 0, // 120 'x'
  0x35, 0, // 121 'y'
  0x1A, 0, // 122 'z'
  0x54, 1, // 123 '{'
  0x5D, 1, // 124 '|'
  0x5B, 1, // 125 '}'
  0x0E, 1  // 126 '~'
};

// Helper for Extended AT Set 2 keys (0xE0 prefix)
void send_extended_mkbrk(uint8_t code) {
  pc_port.write(0xE0);
  pc_port.write(code);
  delay(10);
  pc_port.write(0xE0);
  pc_port.write(0xF0);
  pc_port.write(code);
}

// Helper for standard IBM PC AT Ctrl+Break (supports both 101-key E0 46 and 84-key 7E)
void send_ctrl_break() {
  pc_port.keyboard_press(0x14);   // Left Ctrl make (Set 2: 0x14)
  delay(15);

  // 1. 101-key Enhanced AT Ctrl+Break sequence: E0 46 (make) -> E0 F0 46 (break)
  pc_port.write(0xE0);
  delay(5);
  pc_port.write(0x46);
  delay(20);
  pc_port.write(0xE0);
  delay(5);
  pc_port.write(0xF0);
  delay(5);
  pc_port.write(0x46);
  delay(15);

  pc_port.keyboard_release(0x14); // Left Ctrl release (Set 2: F0 14)
}

void send_ascii_char(char c) {
  switch ((uint8_t)c) {
    case '\r': // Enter
      pc_port.keyboard_mkbrk(0x5A);
      return;
    case '\b': // Backspace
    case 0x7F: // DEL / Backspace from Linux terminals
      pc_port.keyboard_mkbrk(0x66);
      return;
    case '\t': // Tab
      pc_port.keyboard_mkbrk(0x0D);
      return;
    case 0x03: // Ctrl+C -> IBM Ctrl+Break (Stop running BASIC program)
      send_ctrl_break();
      return;
    case 0x12: // Ctrl+R -> F2 (RUN)
      pc_port.keyboard_mkbrk(0x06);
      return;
    case 0x0C: // Ctrl+L -> F1 (LIST)
      pc_port.keyboard_mkbrk(0x05);
      return;
    case 0x0E: // Ctrl+N -> Type "NEW" + Enter
      pc_port.keyboard_mkbrk(0x31); delay(15); // N
      pc_port.keyboard_mkbrk(0x24); delay(15); // E
      pc_port.keyboard_mkbrk(0x1D); delay(15); // W
      pc_port.keyboard_mkbrk(0x5A);            // Enter
      return;
    case 0x1B: // ESC -> Esc key
      pc_port.keyboard_mkbrk(0x76);
      return;
    case 0x17: // Ctrl+W -> Up Arrow
      send_extended_mkbrk(0x75);
      return;
    case 0x13: // Ctrl+S -> Down Arrow
      send_extended_mkbrk(0x72);
      return;
    case 0x01: // Ctrl+A -> Left Arrow
      send_extended_mkbrk(0x6B);
      return;
    case 0x04: // Ctrl+D -> Right Arrow
      send_extended_mkbrk(0x74);
      return;
  }

  // Standard printable ASCII 32..126
  if (c >= 32 && c <= 126) {
    uint16_t offset = (c - 32) * 2;
    uint8_t code = pgm_read_byte(ascii_to_at + offset);
    uint8_t shift = pgm_read_byte(ascii_to_at + offset + 1);

    if (shift) {
      pc_port.keyboard_press(0x12); // Left Shift make
      delay(5);
    }

    pc_port.keyboard_mkbrk(code);

    if (shift) {
      delay(5);
      pc_port.keyboard_release(0x12); // Left Shift break
    }
  }
}

void setup() {
  pinMode(PC_CLK, INPUT_PULLUP);
  pinMode(PC_DATA, INPUT_PULLUP);
  // Send 0xAA self-test pass to PC AT BIOS
  //pc_port.keyboard_init();

#ifdef DEBUG
  Serial.begin(115200);
#endif
  btSerial.begin(9600);

#ifdef DEBUG
  Serial.println(F("=== AT PS/2 + Bluetooth Bridge Booting ==="));
#endif

  // Initialize Real AT Keyboard in Host mode (DataPin, IrqPin)
  real_kb.begin(KBD_DATA, KBD_CLK);
#ifdef DEBUG
  Serial.println(F("PS2KeyRaw initialized on D3 (CLK) and D4 (DATA)"));
#endif

  strip.begin();
  strip.setBrightness(50);
  strip.clear();
  strip.show();
}

void loop() {
  // 1. Keep PC AT BIOS happy & update NeoPixels for Caps/Num/Scroll Lock
  if (pc_port.keyboard_handle(&leds)) {
    if (leds != prev_leds) {
#ifdef DEBUG
      Serial.print(F("[PC->LED] Mask: 0x"));
      Serial.print(leds, HEX);
      Serial.print(F(" (Scroll:")); Serial.print((leds & 1) ? 1 : 0);
      Serial.print(F(" Num:"));    Serial.print((leds & 2) ? 1 : 0);
      Serial.print(F(" Caps:"));   Serial.print((leds & 4) ? 1 : 0);
      Serial.println(F(")"));
#endif
      prev_leds = leds;

      strip.clear();
      if (leds & 1) strip.setPixelColor(0, strip.Color(255, 0, 0)); // Scroll: Red
      if (leds & 2) strip.setPixelColor(1, strip.Color(0, 255, 0)); // Num: Green
      if (leds & 4) strip.setPixelColor(2, strip.Color(0, 0, 255)); // Caps: Blue
      strip.show();
    }
  }

  // 2. Forward raw Set 2 scan codes from Real Keyboard -> PC AT
  if (real_kb.available()) {
    uint8_t scancode = real_kb.read();
#ifdef DEBUG
    Serial.print(F("[KBD->PC] Scancode: 0x"));
    Serial.println(scancode, HEX);
#endif
    pc_port.write(scancode);
  }

  // 3. Type characters arriving over Bluetooth -> PC AT
  if (btSerial.available() > 0) {
    char c = btSerial.read();
#ifdef DEBUG
    Serial.print(F("[BT->PC] Byte: 0x"));
    Serial.print((uint8_t)c, HEX);
    if (c >= 32 && c <= 126) {
      Serial.print(F(" ('"));
      Serial.print(c);
      Serial.print(F("')"));
    }
    Serial.println();
#endif
    if (c == '\n') return; // Ignore LF; CR (\r) triggers Enter

    send_ascii_char(c);

    // Extra pause on Enter so ROM BASIC finishes tokenizing the line
    if (c == '\r') {
      delay(300);
    }
  }
}
