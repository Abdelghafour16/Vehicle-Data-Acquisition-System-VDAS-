#include <SPI.h>
#include <LoRa.h>

// Pin definitions for sensors
#define ENGINE_TEMP_PIN A0    // Temperature sensor (LM35 or thermistor)
#define FUEL_LEVEL_PIN A1     // Fuel level sensor (float sensor)
#define SPEED_SENSOR_PIN 2    // Hall effect sensor for speed
#define RPM_SENSOR_PIN 3      // Hall effect sensor for RPM
#define BATTERY_VOLTAGE_PIN A2 // Voltage divider for battery
#define OIL_PRESSURE_PIN A3   // Pressure sensor
#define TIRE_PRESSURE_PIN A4  // Pressure sensor

// Variables for sensor readings
float engineTemp = 0;
float fuelLevel = 0;
float speed = 0;
int rpm = 0;
float batteryVoltage = 0;
float oilPressure = 0;
float tirePressure = 0;

// Speed calculation variables
volatile unsigned long lastSpeedPulse = 0;
volatile unsigned long speedPulseInterval = 0;
const float WHEEL_CIRCUMFERENCE = 2.0; // meters (adjust for your vehicle)

// RPM calculation variables
volatile unsigned long lastRpmPulse = 0;
volatile unsigned long rpmPulseInterval = 0;

void setup() {
  Serial.begin(9600);
  
  // Initialize LoRa
  if (!LoRa.begin(868E6)) {
    Serial.println("Starting LoRa failed!");
    while (1);
  }
  
  LoRa.setSyncWord(0xF3);
  
  // Setup speed sensor interrupt
  pinMode(SPEED_SENSOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(SPEED_SENSOR_PIN), speedISR, FALLING);
  
  // Setup RPM sensor interrupt
  pinMode(RPM_SENSOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(RPM_SENSOR_PIN), rpmISR, FALLING);
  
  Serial.println("LoRa Car Sensor Sender Ready!");
}

void loop() {
  // Read all sensors
  readSensors();
  
  // Send data via LoRa
  sendLoRaData();
  
  // Print to serial for debugging
  printSensorData();
  
  // Send every 2 seconds
  delay(2000);
}

void readSensors() {
  // Read engine temperature (LM35: 10mV per degree C)
  int tempReading = analogRead(ENGINE_TEMP_PIN);
  engineTemp = (tempReading * 5.0 * 100.0) / 1024.0;
  
  // Read fuel level (0-100%)
  int fuelReading = analogRead(FUEL_LEVEL_PIN);
  fuelLevel = map(fuelReading, 0, 1023, 0, 100);
  
  // Calculate speed from pulse interval (km/h)
  if (speedPulseInterval > 0) {
    speed = (WHEEL_CIRCUMFERENCE / (speedPulseInterval / 1000000.0)) * 3.6; // Convert m/s to km/h
  } else {
    speed = 0;
  }
  
  // Calculate RPM from pulse interval
  if (rpmPulseInterval > 0) {
    rpm = 60000000 / rpmPulseInterval; // 60 seconds * 1000000 microseconds
  } else {
    rpm = 0;
  }
  
  // Read battery voltage (voltage divider: R1=10K, R2=10K for 12V max)
  int batteryReading = analogRead(BATTERY_VOLTAGE_PIN);
  batteryVoltage = (batteryReading * 5.0 * 2.0) / 1024.0; // Adjust multiplier based on divider
  
  // Read oil pressure (sensor dependent - adjust formula)
  int oilReading = analogRead(OIL_PRESSURE_PIN);
  oilPressure = (oilReading * 5.0) / 1024.0; // Convert to bar (adjust for your sensor)
  
  // Read tire pressure (sensor dependent - adjust formula)
  int tireReading = analogRead(TIRE_PRESSURE_PIN);
  tirePressure = map(tireReading, 0, 1023, 0, 50); // 0-50 PSI range
}

void sendLoRaData() {
  // Begin LoRa packet
  LoRa.beginPacket();
  
  // Send sender ID and sensor data separated by '|'
  LoRa.print("0XBB|");
  LoRa.print(engineTemp, 1);
  LoRa.print("|");
  LoRa.print(fuelLevel, 1);
  LoRa.print("|");
  LoRa.print(speed, 1);
  LoRa.print("|");
  LoRa.print(rpm);
  LoRa.print("|");
  LoRa.print(batteryVoltage, 2);
  LoRa.print("|");
  LoRa.print(oilPressure, 2);
  LoRa.print("|");
  LoRa.print(tirePressure, 1);
  LoRa.print("|");
  
  // End and send packet
  LoRa.endPacket();
}

void printSensorData() {
  Serial.println("\n=== Sending Car Sensor Data ===");
  Serial.print("Engine Temp: "); Serial.print(engineTemp); Serial.println(" °C");
  Serial.print("Fuel Level: "); Serial.print(fuelLevel); Serial.println(" %");
  Serial.print("Speed: "); Serial.print(speed); Serial.println(" km/h");
  Serial.print("RPM: "); Serial.println(rpm);
  Serial.print("Battery: "); Serial.print(batteryVoltage); Serial.println(" V");
  Serial.print("Oil Pressure: "); Serial.print(oilPressure); Serial.println(" bar");
  Serial.print("Tire Pressure: "); Serial.print(tirePressure); Serial.println(" PSI");
}

// Interrupt service routine for speed sensor
void speedISR() {
  unsigned long currentTime = micros();
  speedPulseInterval = currentTime - lastSpeedPulse;
  lastSpeedPulse = currentTime;
}

// Interrupt service routine for RPM sensor
void rpmISR() {
  unsigned long currentTime = micros();
  rpmPulseInterval = currentTime - lastRpmPulse;
  lastRpmPulse = currentTime;
}