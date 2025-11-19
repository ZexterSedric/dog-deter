#include <SPI.h>
#include <RF24.h>
#include <TinyGPSPlus.h>
#include <SoftwareSerial.h>

// ---------- Pins ----------
const uint8_t BUTTON_PIN = 7;      // LOW = transmit
SoftwareSerial gpsSerial(3, 2);    // GPS: RX=D3, TX=D2
RF24 radio(9, 10);                 // CE=9, CSN=10

// ---------- Radio ----------
const uint64_t PIPE = 0xE8E8F0F0A1LL;

// ---------- Payload ----------
struct Payload {
  int32_t lat_e7;   // latitude * 1e7
  int32_t lon_e7;   // longitude * 1e7
};

TinyGPSPlus gps;

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  radio.begin();
  radio.setChannel(76);
  radio.setDataRate(RF24_1MBPS);
  radio.setPALevel(RF24_PA_LOW);
  radio.openWritingPipe(PIPE);
  radio.stopListening();
}

void loop() {

  // Read GPS always
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  // Only send when button is LOW (your "off to activate" logic)
  if (digitalRead(BUTTON_PIN) == LOW) {

    if (gps.location.isValid()) {

      Payload p;
      p.lat_e7 = (int32_t)(gps.location.lat() * 1e7);
      p.lon_e7 = (int32_t)(gps.location.lng() * 1e7);

      radio.write(&p, sizeof(p));

      Serial.print("Sent: ");
      Serial.print(p.lat_e7 / 1e7, 7);
      Serial.print(", ");
      Serial.println(p.lon_e7 / 1e7, 7);

    } else {
      Serial.println("No GPS fix yet");
    }

    delay(1500); // don’t spam radio like a maniac
  }
}
