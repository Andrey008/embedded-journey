// Step 3: KY-022 IR receiver + any household IR remote.
// The receiver outputs the demodulated 38 kHz bursts; IRremote turns them into protocol + address + command.
#include <Arduino.h>
#include <IRremote.hpp>

const int IR_PIN = 11;

void setup() {
  Serial.begin(115200);
  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);   // LED L blinks on every received burst
  delay(1000);                                     // clear start marker
  Serial.println(F("=== KY-022 start: press remote buttons ==="));
}

void loop() {
  if (!IrReceiver.decode()) return;                // nothing new yet

  IRData &d = IrReceiver.decodedIRData;
  if (d.flags & IRDATA_FLAGS_IS_REPEAT) {          // button held down: remote sends "repeat" frames
    Serial.println(F("  (repeat)"));
  } else {
    Serial.print(F("protocol="));
    Serial.print(getProtocolString(d.protocol));
    Serial.print(F("  address=0x"));
    Serial.print(d.address, HEX);
    Serial.print(F("  command=0x"));
    Serial.println(d.command, HEX);                // this number = the button; write it down
  }
  IrReceiver.resume();                             // ready for the next frame
}
