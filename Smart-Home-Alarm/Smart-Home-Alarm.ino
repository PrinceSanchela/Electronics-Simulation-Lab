/*
 * Smart Home Security Alarm System
 * Author: Prince Sanchela
 *
 * Description:
 * Implements a microcontroller-based alarm system using an Arduino UNO. 
 * Reads a Passive Infrared (PIR) motion sensor and an HC-SR04 Ultrasonic 
 * distance sensor. When armed, triggering either sensor activates a buzzer 
 * siren and warning LEDs.
 */

// Pin Definitions
const int PIR_PIN = 2;         // PIR Sensor Input (digital interrupt)
const int TRIGGER_PIN = 3;     // HC-SR04 Ultrasonic Trigger
const int ECHO_PIN = 4;        // HC-SR04 Ultrasonic Echo
const int BUZZER_PIN = 8;      // Piezo Buzzer Output
const int RED_LED_PIN = 9;     // Alarm LED Output (Red)
const int GREEN_LED_PIN = 10;  // System Armed LED (Green)
const int ARM_BUTTON_PIN = 12; // Button to Arm/Disarm

// System Parameters
long distanceThresh = 100;     // Intruder distance threshold in cm
volatile bool motionDetected = false;
bool isArmed = false;
bool lastButtonState = HIGH;

void setup() {
  Serial.begin(9600);

  // Pin Configurations
  pinMode(PIR_PIN, INPUT);
  pinMode(TRIGGER_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(ARM_BUTTON_PIN, INPUT_PULLUP);

  // Attach interrupt for real-time motion detection
  attachInterrupt(digitalPinToInterrupt(PIR_PIN), motionISR, RISING);

  // Initialize LEDs
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
  Serial.println("System Initialized. Status: Standby.");
}

void loop() {
  // Read Arming button with simple debounce
  bool buttonState = digitalRead(ARM_BUTTON_PIN);
  if (buttonState == LOW && lastButtonState == HIGH) {
    isArmed = !isArmed;
    motionDetected = false; // Reset alert status on mode change
    digitalWrite(GREEN_LED_PIN, isArmed ? HIGH : LOW);
    digitalWrite(RED_LED_PIN, LOW);
    noTone(BUZZER_PIN);
    
    Serial.print("System State Change: ");
    Serial.println(isArmed ? "ARMED" : "DISARMED");
    delay(200); // Debounce delay
  }
  lastButtonState = buttonState;

  if (isArmed) {
    long currentDistance = getDistance();
    
    // Check intrusion conditions (Ultrasonic range < threshold or PIR motion interrupt)
    if (currentDistance < distanceThresh || motionDetected) {
      triggerSiren();
    } else {
      digitalWrite(RED_LED_PIN, LOW);
      noTone(BUZZER_PIN);
    }
  } else {
    // If disarmed, ensure indicators are off
    digitalWrite(RED_LED_PIN, LOW);
    noTone(BUZZER_PIN);
  }
  
  delay(100);
}

// ISR for PIR sensor trigger
void motionISR() {
  if (isArmed) {
    motionDetected = true;
  }
}

// Function to measure distance using HC-SR04 ultrasonic sensor
long getDistance() {
  digitalWrite(TRIGGER_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIGGER_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIGGER_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout (~5m max range)
  if (duration == 0) return 999;                  // Return safe value if timeout
  
  long distanceCm = duration * 0.034 / 2;         // Calculate distance in cm
  return distanceCm;
}

// Alarm siren tone generator
void triggerSiren() {
  digitalWrite(RED_LED_PIN, HIGH);
  
  // Modulate buzzer frequency (800Hz to 1200Hz) to simulate a real siren
  for (int freq = 800; freq <= 1200; freq += 20) {
    tone(BUZZER_PIN, freq);
    delay(10);
  }
  for (int freq = 1200; freq >= 800; freq -= 20) {
    tone(BUZZER_PIN, freq);
    delay(10);
  }
}
