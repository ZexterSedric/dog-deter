#include <Tone.h>

Tone buzPin1;
Tone buzPin2;

const int micPin = A5;
const int threshold = 150;

void setup() {
  Serial.begin(9600);
  buzPin1.begin(6);
  buzPin2.begin(5);
}

void loop() {
  int micValue = analogRead(micPin);
  Serial.println(micValue);
  delay(10);

  if ((micValue > 240 + threshold) || (micValue < 240 - threshold)) {
    buzPin1.play(15000);
    buzPin2.play(15000);
    delay(2000);
    buzPin1.stop();
    buzPin2.stop();
  }
}
