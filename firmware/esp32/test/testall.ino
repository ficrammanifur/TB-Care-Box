
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>

// =====================================
// MEDICORE - SMART MEDICINE BOX
// PHASE 1: HARDWARE PROTOTYPE
// =====================================

// RFID
#define RFID_SS   5
#define RFID_RST  27

// SPI
#define SPI_SCK   18
#define SPI_MISO  19
#define SPI_MOSI  23

// OLED
#define OLED_SDA  21
#define OLED_SCL  22

// OUTPUT
#define SERVO_PIN  13
#define BUZZER_PIN 25

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

MFRC522 rfid(RFID_SS, RFID_RST);

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  -1
);

Servo doorServo;

// =====================================
// USER DATABASE (TEMPORARY)
// UID TANPA SPASI, HURUF KAPITAL
// =====================================

struct User {
  const char* name;
  const char* uid;
  const char* role;
};

User users[] = {
  {"Andi",  "A37B2119", "Pharmacist"},
  {"Budi",  "11223344", "Nurse"},
  {"Sinta", "AABBCCDD", "Admin"}
};

const int totalUsers = sizeof(users) / sizeof(users[0]);

// =====================================
// SYSTEM VARIABLES
// =====================================

bool doorOpen = false;

unsigned long unlockTime = 0;
const unsigned long unlockDuration = 3000;

// =====================================
// OLED DISPLAY
// =====================================

void showScreen(
  String title,
  String line1,
  String line2
) {
  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 5);
  display.println("MEDICORE SYSTEM");

  display.drawLine(0, 17, 128, 17, SSD1306_WHITE);

  display.setCursor(0, 25);
  display.println(title);

  display.setCursor(0, 39);
  display.println(line1);

  display.setCursor(0, 51);
  display.println(line2);

  display.display();
}

// =====================================
// BUZZER
// =====================================

void beep(int duration) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(duration);
  digitalWrite(BUZZER_PIN, LOW);
}

// =====================================
// RFID UID CONVERSION
// =====================================

String readUID() {
  String uid = "";

  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) {
      uid += "0";
    }

    uid += String(rfid.uid.uidByte[i], HEX);
  }

  uid.toUpperCase();

  return uid;
}

// =====================================
// USER AUTHENTICATION
// =====================================

int authenticateUser(String scannedUID) {

  for (int i = 0; i < totalUsers; i++) {

    if (scannedUID == users[i].uid) {
      return i;
    }

  }

  return -1;
}

// =====================================
// ACCESS GRANTED
// =====================================

void grantAccess(int userIndex) {

  Serial.println("========================");
  Serial.println("ACCESS GRANTED");
  Serial.print("Name: ");
  Serial.println(users[userIndex].name);
  Serial.print("Role: ");
  Serial.println(users[userIndex].role);
  Serial.println("========================");

  showScreen(
    "ACCESS GRANTED",
    String(users[userIndex].name),
    String(users[userIndex].role)
  );

  beep(100);

  doorServo.write(90);

  doorOpen = true;
  unlockTime = millis();
}

// =====================================
// ACCESS DENIED
// =====================================

void denyAccess(String uid) {

  Serial.println("========================");
  Serial.println("ACCESS DENIED");
  Serial.print("Unknown UID: ");
  Serial.println(uid);
  Serial.println("========================");

  showScreen(
    "ACCESS DENIED",
    "Unknown User",
    "Contact Administrator"
  );

  beep(200);
  delay(150);
  beep(200);
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // OLED
  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(
    SSD1306_SWITCHCAPVCC,
    0x3C
  )) {

    Serial.println("OLED ERROR");

    while (true) {
      delay(100);
    }
  }

  // SERVO
  doorServo.setPeriodHertz(50);
  doorServo.attach(SERVO_PIN, 500, 2400);

  // Default locked
  doorServo.write(0);

  // RFID
  SPI.begin(
    SPI_SCK,
    SPI_MISO,
    SPI_MOSI,
    RFID_SS
  );

  rfid.PCD_Init();

  delay(500);

  showScreen(
    "SYSTEM READY",
    "Scan RFID Card",
    "Door: LOCKED"
  );

  Serial.println();
  Serial.println("MEDICORE SMART MEDICINE BOX");
  Serial.println("PHASE 1 INITIALIZED");
  Serial.println("SYSTEM READY");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  // Auto lock after 3 seconds
  if (doorOpen &&
      millis() - unlockTime >= unlockDuration) {

    doorServo.write(0);
    doorOpen = false;

    Serial.println("DOOR LOCKED");

    showScreen(
      "SYSTEM READY",
      "Scan RFID Card",
      "Door: LOCKED"
    );
  }

  // Prevent another access while door is open
  if (doorOpen) {
    return;
  }

  // Check RFID
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  String scannedUID = readUID();

  Serial.print("Scanned UID: ");
  Serial.println(scannedUID);

  int userIndex = authenticateUser(scannedUID);

  if (userIndex >= 0) {

    grantAccess(userIndex);

  } else {

    denyAccess(scannedUID);

    showScreen(
      "SYSTEM READY",
      "Scan RFID Card",
      "Door: LOCKED"
    );

  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  delay(300);
}
