#include <Arduino.h>
#include <stdint.h>

/*
 * Upload this sketch to the Uno temporarily to discover the real IR values.
 * Open Serial Monitor at 115200 baud, press buttons 0..5, and copy the
 * command/raw values into RelayController.ino.
 */

#if defined(__has_include)
#  if __has_include(<IRremote.hpp>)
#    define IR_DIAGNOSTIC_MODERN 1
#  else
#    define IR_DIAGNOSTIC_MODERN 0
#  endif
#else
#  define IR_DIAGNOSTIC_MODERN 1
#endif

#if IR_DIAGNOSTIC_MODERN
#  include <IRremote.hpp>
#else
#  include <IRremote.h>
#endif

const uint8_t IR_RECEIVE_PIN = 7;

#if !IR_DIAGNOSTIC_MODERN
IRrecv irReceiver(IR_RECEIVE_PIN);
decode_results irResults;
#endif

void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println(F("IR diagnostic started"));
  Serial.println(F("Press remote buttons 0..5 and record command/raw values."));

#if IR_DIAGNOSTIC_MODERN
  IrReceiver.begin(IR_RECEIVE_PIN, DISABLE_LED_FEEDBACK);
#else
  irReceiver.enableIRIn();
#endif
}

void loop() {
#if IR_DIAGNOSTIC_MODERN
  if (IrReceiver.decode()) {
    Serial.print(F("protocol="));
    Serial.print(static_cast<int>(IrReceiver.decodedIRData.protocol));
    Serial.print(F(" address=0x"));
    Serial.print(IrReceiver.decodedIRData.address, HEX);
    Serial.print(F(" command=0x"));
    Serial.print(IrReceiver.decodedIRData.command, HEX);
    Serial.print(F(" raw=0x"));
    Serial.print(static_cast<uint32_t>(IrReceiver.decodedIRData.decodedRawData), HEX);

    if ((IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) != 0) {
      Serial.print(F(" repeat"));
    }

    Serial.println();
    IrReceiver.resume();
  }
#else
  if (irReceiver.decode(&irResults)) {
    Serial.print(F("raw=0x"));
    Serial.println(irResults.value, HEX);
    irReceiver.resume();
  }
#endif
}
