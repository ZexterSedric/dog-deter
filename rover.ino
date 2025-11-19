#include <SPI.h>
#include <RF24.h>
#include <Wire.h>
#include <HMC5883L.h>
#include <TinyGPSPlus.h>

// ------------------ NRF24 ------------------
RF24 radio(7, 8);  //CE-CSN
const byte radioAddr[6] = "CH001";

struct GPSPacket {
  float lat;
  float lon;
};

float targetLat = 0.0;
float targetLon = 0.0;
bool hasTarget = false;

// ------------------ GPS (NEO-6M) ------------------
TinyGPSPlus gps;

// ------------------ COMPASS (HMC5883L) ------------------
HMC5883L compass;

// ------------------ MOTOR PINS ------------------
int in1 = 5;
int in2 = 4;
int in3 = 6;
int in4 = 7;

// ------------------ GEO HELPERS ------------------
float deg2rad(float d) { return d * PI / 180.0; }
float rad2deg(float r) { return r * 180.0 / PI; }

float computeDistance(float lat1, float lon1, float lat2, float lon2) {
  float R = 6371000.0;
  float dLat = deg2rad(lat2 - lat1);
  float dLon = deg2rad(lon2 - lon1);

  float a = sin(dLat/2) * sin(dLat/2) +
            cos(deg2rad(lat1)) * cos(deg2rad(lat2)) *
            sin(dLon/2) * sin(dLon/2);

  float c = 2 * atan2(sqrt(a), sqrt(1 - a));
  return R * c;
}

float computeBearing(float lat1, float lon1, float lat2, float lon2) {
  float y = sin(deg2rad(lon2 - lon1)) * cos(deg2rad(lat2));
  float x = cos(deg2rad(lat1)) * sin(deg2rad(lat2)) -
            sin(deg2rad(lat1)) * cos(deg2rad(lat2)) *
            cos(deg2rad(lon2 - lon1));

  float brng = rad2deg(atan2(y, x));
  if (brng < 0) brng += 360;
  return brng;
}

// ------------------ COMPASS ------------------
float getCompassHeading() {
  Vector norm = compass.readNormalize();
  float heading = atan2(norm.YAxis, norm.XAxis) * 180 / PI;
  if (heading < 0) heading += 360;
  return heading;
}

// ------------------ MOTORS ------------------
void stopMotors() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
}

void moveForward() {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void turnLeft() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void turnRight() {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

// ------------------ NRF RECEIVE ------------------
void checkForPacket() {
  if (radio.available()) {
    GPSPacket pkt;
    radio.read(&pkt, sizeof(pkt));
    targetLat = pkt.lat;
    targetLon = pkt.lon;
    hasTarget = true;

    Serial.print("New target received: ");
    Serial.print(targetLat, 6);
    Serial.print(", ");
    Serial.println(targetLon, 6);
  }
}

// ------------------ GPS UPDATE ------------------
bool updateGPS() {
  while (Serial1.available()) {
    gps.encode(Serial1.read());
  }
  return gps.location.isValid();
}

// ------------------ NAVIGATION ------------------
void navigate() {
  if (!hasTarget) return;

  if (!gps.location.isValid()) {
    stopMotors();
    Serial.println("Waiting for GPS fix...");
    return;
  }

  float myLat = gps.location.lat();
  float myLon = gps.location.lng();

  float distance = computeDistance(myLat, myLon, targetLat, targetLon);
  float bearing = computeBearing(myLat, myLon, targetLat, targetLon);
  float heading = getCompassHeading();

  float diff = bearing - heading;
  if (diff < -180) diff += 360;
  if (diff > 180) diff -= 360;

  Serial.print("Heading: "); Serial.print(heading);
  Serial.print(" | Bearing: "); Serial.print(bearing);
  Serial.print(" | Dist: "); Serial.println(distance);

  if (distance < 1.5) {
    stopMotors();
    Serial.println("Arrived at destination.");
    return;
  }

  if (abs(diff) < 15) {
    moveForward();
  } else if (diff > 0) {
    turnRight();
  } else {
    turnLeft();
  }
}

// ------------------ SETUP ------------------
void setup() {
  Serial.begin(9600);
  Serial1.begin(9600);   // NEO-6M

  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);

  Wire.begin();
  compass.begin();

  // Set compass gain
  compass.setRange(HMC5883L_RANGE_1_3GA);
  compass.setMeasurementMode(HMC5883L_CONTINUOUS);
  compass.setDataRate(HMC5883L_DATARATE_30HZ);
  compass.setSamples(HMC5883L_SAMPLES_8);

  radio.begin();
  radio.openReadingPipe(0, radioAddr);
  radio.setPALevel(RF24_PA_LOW);
  radio.startListening();

  Serial.println("Rover navigation initialized.");
}

// ------------------ LOOP ------------------
void loop() {
  checkForPacket();
  updateGPS();
  navigate();
  delay(100);
}
