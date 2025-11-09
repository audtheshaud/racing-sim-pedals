// Title: Racing Pedals HID Controller with Inversion
// File: pedal_hid_controller.ino

// Include the PicoGamepad library for HID functionality.
#include <PicoGamepad.h>

// Define the HID object using the PicoGamepad class.
// Axes are now mapped to dedicated Rx, Ry, and Slider axes.
PicoGamepad GamePad; 

// --- 1. PIN & AXIS DEFINITIONS ---
const int THROTTLE_PIN = 28; // ADC2 -> Mapped to Ry (Y-Rotation) Axis (Throttle)
const int BRAKE_PIN = 27;    // ADC1 -> Mapped to Rx (X-Rotation) Axis (Brake)
const int CLUTCH_PIN = 26;   // ADC0 -> Mapped to Slider Axis (Clutch)

// --- 2. CALIBRATION CONSTANTS (ADJUST THESE TO YOUR PEDALS) ---
// IMPORTANT: These values determine the effective range of your pedals.
// MIN = Pedal fully RELEASED | MAX = Pedal fully PRESSED (Raw 0-4095 readings)

// THROTTLE Calibration (GP28)
const int THROTTLE_MIN = 750;
const int THROTTLE_MAX = 1000;

// BRAKE Calibration (GP27)
const int BRAKE_MIN = 770;
const int BRAKE_MAX = 1000;

// CLUTCH Calibration (GP26)
const int CLUTCH_MIN = 720;
const int CLUTCH_MAX = 1000;

// Target output range for the PicoGamepad library (0 to 32767 for unipolar axes)
const int HID_MAX_VALUE = 32767;

// --- 3. HELPER FUNCTION: MAPPING/SCALING ---
long map_value(long value, long in_min, long in_max, long out_min, long out_max) {
  // Clamp the input value to the defined range before mapping
  if (value <= in_min) return out_min;
  if (value >= in_max) return out_max;
  
  // Map and return
  return (value - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void setup() {
  // Initialize Serial communication for initial debugging and setup
  Serial.begin(115200);
  
  // Wait for USB connection (Serial only)
  while (!Serial && millis() < 5000) { delay(100); }
  
  Serial.println("--- 3-Pedal HID Controller Ready (using PicoGamepad.h) ---");
  Serial.println("Status: Inputs are inverted as requested.");
  Serial.print("Mapping Range: 0 (Pressed) to "); Serial.print(HID_MAX_VALUE); Serial.println(" (Released)");
  Serial.println("HID Axes: Throttle (Ry), Brake (Rx), Clutch (Slider)"); // Updated description
  Serial.println("--------------------------------------------------");
}

void loop() {
  // 1. READ RAW 12-BIT VALUES (0-4095)
  int rawThrottle = analogRead(THROTTLE_PIN);
  int rawBrake = analogRead(BRAKE_PIN);
  int rawClutch = analogRead(CLUTCH_PIN);
  
  // 2. MAP VALUES using hardcoded constants to the unipolar HID range 0 - 32767
  // 0 represents the minimum mapped value (pedal released) and 32767 the maximum (pedal pressed).
  int mappedThrottle = map_value(rawThrottle, THROTTLE_MIN, THROTTLE_MAX, 0, HID_MAX_VALUE);
  int mappedBrake = map_value(rawBrake, BRAKE_MIN, BRAKE_MAX, 0, HID_MAX_VALUE);
  int mappedClutch = map_value(rawClutch, CLUTCH_MIN, CLUTCH_MAX, 0, HID_MAX_VALUE);
  
  // 3. APPLY INVERSION LOGIC
  // We flip the value so that pressing the pedal (max mapped value) results in 0 (HID value)
  // and releasing the pedal (min mapped value) results in 32767 (HID value).
  int invertedThrottle = HID_MAX_VALUE - mappedThrottle;
  int invertedBrake = HID_MAX_VALUE - mappedBrake;
  int invertedClutch = HID_MAX_VALUE - mappedClutch;
  
  // 4. SEND HID REPORT
  
  // Set the axes with the inverted values using the dedicated pedal functions
  GamePad.SetRy(invertedThrottle);       // Throttle (Now Y-Rotation Axis)
  GamePad.SetRx(invertedBrake);          // Brake (X-Rotation)
  GamePad.SetSlider(invertedClutch);     // Clutch (Slider Axis)
  
  // Send the report to the PC
  GamePad.send_update();
  
  
  // 5. PRINT MAPPED (INVERTED) DATA for debugging
  Serial.print("T[Raw:"); Serial.print(rawThrottle); Serial.print("] ");
  Serial.print("B[Raw:"); Serial.print(rawBrake); Serial.print("] ");
  Serial.print("C[Raw:"); Serial.print(rawClutch); Serial.print("] | ");
  Serial.print("T(HID:"); Serial.print(invertedThrottle); Serial.print(") ");
  Serial.print("B(HID:"); Serial.print(invertedBrake); Serial.print(") ");
  Serial.print("C(HID:"); Serial.print(invertedClutch); Serial.print(") ");
  Serial.println();

  // 6. Small delay for stability
  delay(10); // Sends an update roughly every 10ms (100Hz)
}
