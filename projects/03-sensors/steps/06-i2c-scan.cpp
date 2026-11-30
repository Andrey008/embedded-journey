// Step 6: I2C scanner. Two wires (SDA = A4, SCL = A5) shared by every device; each device has its own address.
// We knock on every address 1..127 and print who answers. Then ask the BME/BMP chip who it is (register 0xD0).
#include <Arduino.h>
#include <Wire.h>

bool present(uint8_t addr) {
  Wire.beginTransmission(addr);       // "knock" on this address
  return Wire.endTransmission() == 0; // 0 = device answered with ACK
}

void scan() {
  Serial.println(F("--- scanning 1..127 ---"));
  int found = 0;
  for (uint8_t a = 1; a < 128; a++) {
    if (present(a)) {
      Serial.print(F("found 0x"));
      if (a < 16) Serial.print('0');
      Serial.print(a, HEX);
      if (a == 0x76 || a == 0x77) Serial.print(F("  <- BME280/BMP280"));
      if (a == 0x68) Serial.print(F("  <- DS3231 clock"));
      if (a == 0x57) Serial.print(F("  <- AT24C32 memory on the DS3231 board"));
      Serial.println();
      found++;
    }
  }
  Serial.print(F("devices: "));
  Serial.println(found);
}

void whoIsBme() {
  for (uint8_t a = 0x76; a <= 0x77; a++) {
    if (!present(a)) continue;
    Wire.beginTransmission(a);
    Wire.write(0xD0);                 // chip-id register
    Wire.endTransmission();
    Wire.requestFrom(a, (uint8_t)1);  // read 1 byte back
    uint8_t id = Wire.read();
    Serial.print(F("chip id 0x"));
    Serial.print(id, HEX);
    if (id == 0x60) Serial.println(F(" = BME280 (temperature + pressure + humidity)"));
    else if (id == 0x58) Serial.println(F(" = BMP280 (temperature + pressure, NO humidity)"));
    else Serial.println(F(" = unknown"));
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin();                       // Uno becomes I2C master on A4/A5
  delay(1000);                        // clear start marker
  Serial.println(F("=== I2C scanner start ==="));
}

void loop() {
  scan();
  whoIsBme();
  delay(5000);                        // rescan every 5 s: you can plug modules in and watch
}
