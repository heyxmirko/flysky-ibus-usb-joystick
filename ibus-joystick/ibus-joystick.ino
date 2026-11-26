// FlySky i-BUS -> USB joystick
// https://github.com/heyxmirko/flysky-ibus-usb-joystick
// Board: Arduino Pro Micro or Leonardo  (Tools > Board > "Arduino Leonardo")
// Wiring: receiver i-BUS  S -> RX1,  + -> VCC,  - -> GND

#include <HID.h>

const uint8_t REPORT_ID = 3;

// How the joystick looks to the computer: 12 buttons + 8 axes (values 1000-2000)
// You can parse this with https://eleccelerator.com/usbdescreqparser/ for details
const uint8_t DESCRIPTOR[] PROGMEM = {
  0x05, 0x01, 0x09, 0x04, 0xA1, 0x01, 0x85, REPORT_ID,  // joystick
  0x05, 0x09, 0x19, 0x01, 0x29, 0x0C, 0x15, 0x00, 0x25, 0x01,
  0x75, 0x01, 0x95, 0x0C, 0x81, 0x02,                   // 12 buttons
  0x75, 0x01, 0x95, 0x04, 0x81, 0x03,                   // 4 bits padding
  0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x09, 0x32, 0x09, 0x33,
  0x09, 0x34, 0x09, 0x35, 0x09, 0x36, 0x09, 0x37,
  0x16, 0xE8, 0x03, 0x26, 0xD0, 0x07,
  0x75, 0x10, 0x95, 0x08, 0x81, 0x02,                   // 8 axes
  0xC0
};

struct __attribute__((packed)) Report {
  uint16_t buttons;
  uint16_t axes[8];
};

uint8_t frame[32];
uint8_t pos = 0;

void setup() {
  static HIDSubDescriptor node(DESCRIPTOR, sizeof(DESCRIPTOR));
  HID().AppendDescriptor(&node);
  Serial1.begin(115200);  // i-BUS speed
}

void loop() {
  while (Serial1.available()) {
    uint8_t b = Serial1.read();

    // Collect full frame ( 32 bytes long, always starts with 0x20 0x40 )
    if (pos == 1 && b != 0x40) pos = 0;
    if (pos == 0 && b != 0x20) continue;
    frame[pos++] = b;
    if (pos < 32) continue;
    pos = 0;

    // Checksum ( last 2 bytes are 0xFFFF minus the sum of the first 30.
    uint16_t sum = 0xFFFF;
    for (uint8_t i = 0; i < 30; i++) sum -= frame[i];
    if (sum != (frame[30] | (frame[31] << 8))) continue;
    
    // Send report ( CH1-8 as axes, CH9-14 as buttons )
    Report r = {};
    for (uint8_t ch = 0; ch < 14; ch++) {
      // read channel value ( 2 bytes, low byte first (DC 05 = 1500), within 1000-2000 )
      uint16_t v = constrain(frame[2 + ch * 2] | (frame[3 + ch * 2] << 8), 1000, 2000);
      
      if (ch < 8) r.axes[ch] = v;                                   // CH1-8: axis
      else if (v < 1300) r.buttons |= 1 << ((ch - 8) * 2);          // CH9-14: switch low -> button A
      else if (v > 1700) r.buttons |= 1 << ((ch - 8) * 2 + 1);      // CH9-14: switch high -> button B
    }
    HID().SendReport(REPORT_ID, &r, sizeof(r));
  }
}
