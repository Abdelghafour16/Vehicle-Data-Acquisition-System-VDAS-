#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <EEPROM.h>
#include <Servo.h>

// Car sensor variables
String engineTemp;      // Engine temperature (°C)
String fuelLevel;       // Fuel level (%)
String speed;           // Vehicle speed (km/h)
String rpm;             // Engine RPM
String batteryVoltage;  // Battery voltage (V)
String oilPressure;     // Oil pressure (bar)
String tirePressure;    // Tire pressure (PSI)
String pvEnergy;        // PV energy from second sender
String sender;

void setup() {
  // Initialize Serial Monitor
  Serial.begin(9600);
  
  // Initialize LoRa
  if(!LoRa.begin(868E6)) {
    Serial.println("Starting LoRa failed");
    while(1);
  }
   
  LoRa.setSyncWord(0xF3);
  Serial.println("LoRa Car Sensor Receiver Ready!");
}

void loop() {
  // Try to parse packet
  int packetSize = LoRa.parsePacket();
  
  if (packetSize) {
    while (LoRa.available()) {
      sender = LoRa.readStringUntil('|');
      
      // Car sensors from sender 0XBB
      if (sender == "0XBB") {
        engineTemp = LoRa.readStringUntil('|');
        fuelLevel = LoRa.readStringUntil('|');
        speed = LoRa.readStringUntil('|');
        rpm = LoRa.readStringUntil('|');
        batteryVoltage = LoRa.readStringUntil('|');
        oilPressure = LoRa.readStringUntil('|');
        tirePressure = LoRa.readStringUntil('|');
        
        // Display car sensor data
        Serial.println("\n=== Car Sensor Data ===");
        Serial.print("Engine Temp: "); Serial.print(engineTemp); Serial.println(" °C");
        Serial.print("Fuel Level: "); Serial.print(fuelLevel); Serial.println(" %");
        Serial.print("Speed: "); Serial.print(speed); Serial.println(" km/h");
        Serial.print("RPM: "); Serial.println(rpm);
        Serial.print("Battery: "); Serial.print(batteryVoltage); Serial.println(" V");
        Serial.print("Oil Pressure: "); Serial.print(oilPressure); Serial.println(" bar");
        Serial.print("Tire Pressure: "); Serial.print(tirePressure); Serial.println(" PSI");
        Serial.print("RSSI: "); Serial.println(LoRa.packetRssi());
      }
      
      // PV energy from sender 0XCC
      if (sender == "0XCC") {
        pvEnergy = LoRa.readStringUntil('|');
        Serial.println("\n=== PV Energy Data ===");
        Serial.print("PV Energy: "); Serial.println(pvEnergy);
        Serial.print("RSSI: "); Serial.println(LoRa.packetRssi());
      }
    }
  }
}