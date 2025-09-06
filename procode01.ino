#include "SoftwareSerial.h"
#include "Servo.h"
#include "TinyGPS.h"
const byte npulse = 12; 
SoftwareSerial mySerial(8, 7);
SoftwareSerial myGPS(12,13); 
const byte pin_pulse = A0; 
const byte pin_cap = A1; 
const byte pin_LED = 11; 
int Servopin=3;
Servo Servo1;
void setup() {
  pinMode(pin_pulse, OUTPUT);
  digitalWrite(pin_pulse, LOW);
  pinMode(pin_cap, INPUT);
  pinMode(pin_LED, OUTPUT);
  digitalWrite(pin_LED, LOW);
  Serial.begin(9600);
  mySerial.begin(9600);
  Servo1.attach(Servopin);
  TinyGPSPlus gps;
  Servo1.write(90);
}

const int nmeas = 256; 
long int sumsum = 0; 
long int skip = 0;
long int diff = 0; 
long int flash_period = 0; 
long unsigned int prev_flash = 0;
int threshold = 500; 
void loop() {
  int minval = 1023;
  int maxval = 0;

  // perform measurement
  long unsigned int sum = 0;
  for (int imeas = 0; imeas < nmeas + 2; imeas++) {
    pinMode(pin_cap, OUTPUT);
    digitalWrite(pin_cap, LOW);
    delayMicroseconds(20);
    pinMode(pin_cap, INPUT);
    for (int ipulse = 0; ipulse < npulse; ipulse++) {
      digitalWrite(pin_pulse, HIGH); 
      delayMicroseconds(3);
      digitalWrite(pin_pulse, LOW); 
      delayMicroseconds(3);
    }
    int val = analogRead(pin_cap); 
    minval = min(val, minval);
    maxval = max(val, maxval);
    sum += val;
  }
  sum -= minval;
  sum -= maxval;
  if (sumsum == 0) sumsum = sum << 6; 
  long int avgsum = (sumsum + 32) >> 6;
  diff = sum - avgsum;
  if (abs(diff) < (avgsum >> 10)) { 
    sumsum = sumsum + sum - avgsum;
    skip = 0;
  } else {
    skip++;
  }
  if (skip > 64) { 
    sumsum = sum << 6;
    skip = 0;
  }
  if (diff == 0) flash_period = 1000000;
  else flash_period = avgsum / (2 * abs(diff));

  long unsigned int timestamp = millis();
  byte ledstat = 0;
  if (timestamp < prev_flash + 12) {
    if (diff > threshold) ledstat = 1;
    if (diff < -threshold) ledstat = 2;
  }
  if (timestamp > prev_flash + flash_period) {
    if (diff > threshold) ledstat = 1;
    if (diff < -threshold) ledstat = 2;
    prev_flash = timestamp;
  }
  if (flash_period > 1000) ledstat = 0;
  if (ledstat == 0) {
    digitalWrite(pin_LED, LOW);
  }
  if (ledstat == 1) {
    digitalWrite(pin_LED, LOW);
  }
  if (ledstat == 2) {
    digitalWrite(pin_LED, HIGH);
    delay(3000);
    digitalWrite(pin_LED, LOW);
    Serial.println("Initializing...");
    delay(1000);
    mySerial.println("AT");
    updateSerial();
    mySerial.println("AT+CMGF=1");
    updateSerial();
    mySerial.println("AT+CMGS=\"+919106114583\""); 
    updateSerial();
    mySerial.print("Warning! Pipeline Impact Detected ,");
    mySerial.print(gps.location.lat(),6);
    mySerial.print(gps.location.lng(),6);
    updateSerial();
    mySerial.write(26);
    ledstat = 0;
    for(int i=90;i>=0;i--)
    {
      Servo1.write(i);
      delay(30);
    }

    //Servo1.write(75);
    threshold=5000;
    delay(15000);
    threshold = 500;
    for(int i=0;i<=90;i+=1)
    {
      Servo1.write(i);
      delay(30);
    }
  }
}
void updateSerial() {
  delay(500);
  while (Serial.available()) {
    mySerial.write(Serial.read());
  }
  while (mySerial.available()) {
    Serial.write(mySerial.read());
  }
}
