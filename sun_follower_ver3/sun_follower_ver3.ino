#include <Servo.h>

// Servos
Servo servoTilt;   // corresponds to vertical movement
Servo servoPan;    // corresponds to horizontal movement

// Servo positions
int posTilt = 90;
int posPan = 90;

// Threshold and step
const int ERROR_THRESHOLD = 70;
const int ERROR_THRESHOLD_PAN = 120;
const int ANGLE_STEP = 7;

const int MIN_POS_PAN = 70;
const int MAX_POS_PAN = 110;

const int MIN_POS = 5;
const int MAX_POS = 175;

const int CALIBRATION_TIME = 5000;


// LDR pins and calibrations
const int LDR_PINS[4] = {A1, A0, A2, A3};  // top-left, top-right, bottom-left, bottom-right
int CALIBRATION[4] = {0, 0, 0, 0};

// Sensor readings storage
int readings[4] = {0, 0, 0, 0};

void setup() {
  servoTilt.attach(10);
  servoPan.attach(9);
  servoTilt.write(posTilt);
  servoPan.write(posPan);
  Serial.begin(9600);
  for (int i = 0; i < 4; i++) {
    pinMode(LDR_PINS[i], INPUT);
  }

  calibrateSensors();

}

void calibrateSensors() {

    Serial.println("Starting calibration... flash light over the sensors.");

    long startTime = millis();
    
    while (millis() - startTime < CALIBRATION_TIME) {
      for(int i = 0; i<4; i++){
        CALIBRATION[i] = max(CALIBRATION[i], analogRead(LDR_PINS[i]));
      }
    }
    
    int max = CALIBRATION[0];
    
    for(int i = 0; i<4; i++){
      if(CALIBRATION[i] > max)
        max = CALIBRATION[i];
    }
    
    Serial.println("Calibration complete! Calibrated values:");

    for(int i = 0; i<4; i++){
      CALIBRATION[i] = max - CALIBRATION[i];

      Serial.println(CALIBRATION[i]);
    }

}


void readSensors() {
  // Read all LDRs; no extra delay between reads since analogRead itself takes time
  for (int i = 0; i < 4; i++) {
    readings[i] = analogRead(LDR_PINS[i]) + CALIBRATION[i];
  }
}

void printReadingsAndErrors(int errorH, int errorV, int east, int west, int north, int south) {
  Serial.print("LDR: ");
  for (int i = 0; i < 4; i++) {
    Serial.print(readings[i]);
    if (i < 3) Serial.print(", ");
  }
  Serial.println();

  Serial.print("East/West: "); Serial.print(east); Serial.print(" / "); Serial.print(west);
  Serial.print(" | H_Error: "); Serial.println(errorH);

  Serial.print("North/South: "); Serial.print(north); Serial.print(" / "); Serial.print(south);
  Serial.print(" | V_Error: "); Serial.println(errorV);

  Serial.print("PosTilt: "); Serial.print(posTilt);
  Serial.print(" | PosPan: "); Serial.println(posPan);
}

void adjustTilt(int errorV) {

  

  if (errorV > ERROR_THRESHOLD) {

    posTilt = max(posTilt - ANGLE_STEP, MIN_POS);
    servoTilt.write(posTilt);
    Serial.println("Tilt east");

  }
  else if (errorV < -ERROR_THRESHOLD) {

    posTilt = min(posTilt + ANGLE_STEP, MAX_POS);
    servoTilt.write(posTilt);
    Serial.println("Tilt west");

  }
}

void adjustPan(int errorH) {
  if (errorH > ERROR_THRESHOLD_PAN) {
    
    posPan = max(posPan - ANGLE_STEP, MIN_POS_PAN);
    servoPan.write(posPan);
    Serial.println("Pan south");
  }
  else if (errorH < -ERROR_THRESHOLD_PAN) {
    posPan = min(posPan + ANGLE_STEP, MAX_POS_PAN);
    servoPan.write(posPan);
    Serial.println("Pan north");
  }
}

void loop() {
  readSensors();

  // Compute averages
  int east  = (readings[0] + readings[1]) / 2; // top-left + top-right
  int west  = (readings[2] + readings[3]) / 2; // bottom-left + bottom-right
  int north = (readings[2] + readings[1]) / 2; // bottom-left + top-right
  int south = (readings[0] + readings[3]) / 2; // top-left + bottom-right

  int errorV = east - west;
  int errorH = south-north;

  printReadingsAndErrors(errorH, errorV, east, west, north, south);

  // First try to correct vertical error by rotating pan servo; if within threshold, correct horizontal by tilting
  // if (abs(errorH) > ERROR_THRESHOLD) {
  
  
  if (errorH > ERROR_THRESHOLD && posPan > MIN_POS_PAN)
      adjustPan(errorH);
  
  else if (errorH < -ERROR_THRESHOLD && posPan < MAX_POS_PAN)
      adjustPan(errorH);

  else if (abs(errorV) > ERROR_THRESHOLD) {
    adjustTilt(errorV);
    
  } else {
    Serial.println("Within threshold; no movement");
  }

  delay(50);
}
