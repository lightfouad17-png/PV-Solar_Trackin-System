#include <Arduino.h>

// =====================================
// 1. PIN DEFINITIONS
// =====================================

// Potentiometers
#define PV_VOLTAGE_PIN 1
#define PV_CURRENT_PIN 2
#define BAT_VOLTAGE_PIN 3
#define BAT_CURRENT_PIN 4

// LDR sensor
#define LDR_PIN 5

// LEDs
#define GREEN_LED 6
#define RED_LED 7

// A4988
#define STEP_PIN 18
#define DIR_PIN 19
#define ENABLE_PIN 21

// =====================================
// 2. PARAMETERS
// =====================================

const float PV_MAX_VOLTAGE = 20.0;
const float PV_MAX_CURRENT = 3.0;

const float BAT_MAX_VOLTAGE = 5.0;
const float BAT_MAX_CURRENT = 2.0;

const float BAT_LIMIT_VOLTAGE = 4.2;
const float BAT_LIMIT_CURRENT = 1.0;

// =====================================
// 3. VARIABLES
// =====================================

float pvVoltage = 0;
float pvCurrent = 0;
float pvPower = 0;

float batVoltage = 0;
float batCurrent = 0;

float mpptDuty = 128;

float previousPower = 0;
float previousVoltage = 0;

int lightIntensity = 0;

// =====================================
// 4. SETUP
// =====================================

void setup() {

Serial.begin(115200);

pinMode(GREEN_LED, OUTPUT);
pinMode(RED_LED, OUTPUT);

pinMode(STEP_PIN, OUTPUT);
pinMode(DIR_PIN, OUTPUT);
pinMode(ENABLE_PIN, OUTPUT);

// Disable stepper initially
digitalWrite(ENABLE_PIN, HIGH);

Serial.println("PV ENERGY SYSTEM STARTED");
}

// =====================================
// 5. SENSOR READING
// =====================================

float readAnalog(int pin, float maximum) {

int raw = analogRead(pin);

return (raw / 4095.0) * maximum;
}

void readSensors() {

pvVoltage = readAnalog(PV_VOLTAGE_PIN,
PV_MAX_VOLTAGE);

pvCurrent = readAnalog(PV_CURRENT_PIN,
PV_MAX_CURRENT);

batVoltage = readAnalog(BAT_VOLTAGE_PIN,
BAT_MAX_VOLTAGE);

batCurrent = readAnalog(BAT_CURRENT_PIN,
BAT_MAX_CURRENT);

lightIntensity = analogRead(LDR_PIN);

pvPower = pvVoltage * pvCurrent;
}

// =====================================
// 6. MPPT - PERTURB AND OBSERVE
// =====================================

void MPPT() {

if (pvVoltage < 0.1 || pvCurrent < 0.01) {
return;
}

float power = pvVoltage * pvCurrent;

if (power > previousPower) {

if (pvVoltage > previousVoltage) {
mpptDuty += 2;
}
else {
mpptDuty -= 2;
}

}
else {

if (pvVoltage > previousVoltage) {
mpptDuty -= 2;
}
else {
mpptDuty += 2;
}

}

mpptDuty = constrain(mpptDuty, 0, 255);

previousPower = power;
previousVoltage = pvVoltage;
}

// =====================================
// 7. BATTERY CONTROL
// =====================================

bool batteryControl() {

if (batVoltage >= BAT_LIMIT_VOLTAGE ||
batCurrent >= BAT_LIMIT_CURRENT) {

return false;
}

if (pvVoltage < 0.5 || pvCurrent < 0.05) {
return false;
}

return true;
}

// =====================================
// 8. SOLAR SENSOR
// =====================================

void solarMonitoring() {

if (lightIntensity > 2000) {
Serial.println("LIGHT: HIGH");
}
else if (lightIntensity > 800) {
Serial.println("LIGHT: MEDIUM");
}
else {
Serial.println("LIGHT: LOW");
}
}

// =====================================
// 9. STEPPER MOTOR
// =====================================

void moveStepper(bool direction, int steps) {

digitalWrite(ENABLE_PIN, LOW);

digitalWrite(DIR_PIN, direction);

for (int i = 0; i < steps; i++) {

digitalWrite(STEP_PIN, HIGH);
delayMicroseconds(5);

digitalWrite(STEP_PIN, LOW);
delayMicroseconds(1000);
}

digitalWrite(ENABLE_PIN, HIGH);
}

// =====================================
// 10. LED CONTROL
// =====================================

void updateIndicators(bool charging) {

digitalWrite(GREEN_LED, charging);

bool fault =
batVoltage >= BAT_LIMIT_VOLTAGE ||
batCurrent >= BAT_LIMIT_CURRENT;

digitalWrite(RED_LED, fault);
}

// =====================================
// 11. DISPLAY DATA
// =====================================

void displayData(bool charging) {

Serial.println("\n===== PV SYSTEM =====");

Serial.printf("PV Voltage: %.2f V\n", pvVoltage);
Serial.printf("PV Current: %.2f A\n", pvCurrent);
Serial.printf("PV Power: %.2f W\n", pvPower);

Serial.println("---------------------");

Serial.printf("Battery Voltage: %.2f V\n", batVoltage);
Serial.printf("Battery Current: %.2f A\n", batCurrent);

Serial.println("---------------------");

Serial.printf("MPPT Duty: %.0f\n", mpptDuty);

Serial.printf("Charging: %s\n",
charging ? "ON" : "OFF");

Serial.printf("Light intensity: %d\n",
lightIntensity);

Serial.println("=====================");
}

// =====================================
// 12. MAIN LOOP
// =====================================

void loop() {

readSensors();

MPPT();

bool charging = batteryControl();

updateIndicators(charging);

solarMonitoring();

displayData(charging);

delay(500);
}