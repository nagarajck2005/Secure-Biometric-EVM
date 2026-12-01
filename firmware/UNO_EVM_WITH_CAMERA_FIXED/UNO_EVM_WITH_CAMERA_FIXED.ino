#include <EEPROM.h>
#include <SoftwareSerial.h>
#include <Adafruit_Fingerprint.h>
#include <LiquidCrystal.h>
#include <Wire.h>

// ============================================================
// SECURE EVM - ARDUINO UNO MASTER
// FOUR REGISTERED VOTERS
// ============================================================

// 1. R307S FINGERPRINT SENSOR
// Yellow TX -> D2
// Green RX  -> D3 through voltage divider

SoftwareSerial fingerSerial(2, 3);
Adafruit_Fingerprint finger(&fingerSerial);

// 2. LCD 16x2
// RS -> D4, E -> D5
// D4 -> D6, D5 -> D7, D6 -> D8, D7 -> D9

LiquidCrystal lcd(4, 5, 6, 7, 8, 9);

// 3. PCF8574 KEYPAD
// SDA -> A4, SCL -> A5

byte keypadPCFAddress = 0x20;

const char keyMap[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

// 4. CANDIDATE BUTTONS

#define CANDIDATE_1_PIN 10
#define CANDIDATE_2_PIN 11
#define CANDIDATE_3_PIN 12
#define CANDIDATE_4_PIN 13

// 5. LEDS AND BUZZER

#define GREEN_LED_PIN A0
#define RED_LED_PIN   A1
#define BUZZER_PIN    A2

// 6. ESP32-CAM UART
// UNO D0 RX <- ESP32 GPIO14 TX
// UNO D1 TX -> voltage divider -> ESP32 GPIO15 RX
// Both communicate at 9600 baud.

// 7. EEPROM

#define MAX_VOTERS 4

#define EEPROM_MAGIC_ADDR 0
#define EEPROM_VOTED_START 10

#define EEPROM_CAND1_VOTES 40
#define EEPROM_CAND2_VOTES 42
#define EEPROM_CAND3_VOTES 44
#define EEPROM_CAND4_VOTES 46

#define EEPROM_MAGIC 0x5A

#define EEPROM_TX_MARKER_ADDR 60
#define EEPROM_TX_VOTER_ADDR 61
#define EEPROM_TX_CAND_ADDR 62
#define EEPROM_TX_COUNT_ADDR 63
#define EEPROM_TX_CHECK_ADDR 65
#define EEPROM_TX_MARKER 0xC7

uint16_t candidateVotes[4] = {0, 0, 0, 0};

// 8. ADMIN PIN

const char ADMIN_PIN[] = "SET_LOCAL_PIN";

// 9. VOTER DETAILS
// Fingerprint IDs: 1, 2, 3, 4
// Camera face IDs: 0, 1, 2, 3

const char* voterNames[MAX_VOTERS + 1] = {
  "UNREGISTERED",
  "DEMO VOTER 1",
  "DEMO VOTER 2",
  "DEMO VOTER 3",
  "DEMO VOTER 4"
};

const char* getVoterName(int id) {
  if (id < 1 || id > MAX_VOTERS) return "UNKNOWN";
  return voterNames[id];
}

// FUNCTION DECLARATIONS

bool findKeypadPCF8574();
void pcfWrite(byte value);
byte pcfRead();
char getKeypadKey();
bool keyIsPressed();

void initializeEEPROM();
void loadCandidateCounts();
void recoverPendingVote();

void showWelcome();
int getVoterID();
bool isValidVoterID(int id);
bool hasAlreadyVoted(int id);

bool verifyVoterFingerprint(int voterID);
bool verifyFaceWithESP32(int voterID);

void votingProcess(int voterID);
void confirmVote(byte candidate, int voterID);
void recordVote(byte candidate, int voterID);

void adminMenu();
void resetVotingStatus();

void waitButtonRelease(byte pin);
void authorized();
void unauthorized();
void beepOnce();
void allIndicatorsOff();

// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(9600);
  Wire.begin();

  lcd.begin(16, 2);

  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(CANDIDATE_1_PIN, INPUT_PULLUP);
  pinMode(CANDIDATE_2_PIN, INPUT_PULLUP);
  pinMode(CANDIDATE_3_PIN, INPUT_PULLUP);
  pinMode(CANDIDATE_4_PIN, INPUT_PULLUP);

  allIndicatorsOff();

  lcd.clear();
  lcd.print("SECURE EVM");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  delay(1500);

  // CHECK KEYPAD

  lcd.clear();
  lcd.print("CHECK KEYPAD");

  if (!findKeypadPCF8574()) {
    lcd.clear();
    lcd.print("PCF8574 ERROR");
    lcd.setCursor(0, 1);
    lcd.print("CHECK WIRING");

    while (true) delay(100);
  }

  // CHECK FINGERPRINT

  finger.begin(57600);

  lcd.clear();
  lcd.print("CHECKING R307");
  delay(1000);

  if (finger.verifyPassword()) {
    lcd.clear();
    lcd.print("R307 READY");
    delay(1000);
  } else {
    lcd.clear();
    lcd.print("R307 ERROR");
    lcd.setCursor(0, 1);
    lcd.print("CHECK WIRING");

    digitalWrite(RED_LED_PIN, HIGH);

    while (true) delay(100);
  }

  // EEPROM

  initializeEEPROM();

  lcd.clear();
  lcd.print("SYSTEM READY");
  lcd.setCursor(0, 1);
  lcd.print("READY TO VOTE");

  delay(1500);
}

// ============================================================
// MAIN LOOP
// ============================================================

void loop() {

  allIndicatorsOff();
  showWelcome();

  int voterID = getVoterID();

  if (voterID == 0) return;

  if (voterID == -1) {
    adminMenu();
    return;
  }

  if (!isValidVoterID(voterID)) {
    unauthorized();

    lcd.clear();
    lcd.print("INVALID ID");
    lcd.setCursor(0, 1);
    lcd.print("ACCESS DENIED");

    delay(2000);
    return;
  }

  // DISPLAY VOTER NAME

  lcd.clear();
  lcd.print("VOTER: ");
  lcd.print(voterID);
  lcd.setCursor(0, 1);
  lcd.print(getVoterName(voterID));

  delay(1800);

  // FINGERPRINT

  lcd.clear();
  lcd.print("VOTER ID: ");
  lcd.print(voterID);
  lcd.setCursor(0, 1);
  lcd.print("PLACE FINGER");

  if (!verifyVoterFingerprint(voterID)) {
    unauthorized();

    lcd.clear();
    lcd.print("WRONG FINGER");
    lcd.setCursor(0, 1);
    lcd.print("ACCESS DENIED");

    delay(2000);
    return;
  }

  lcd.clear();
  lcd.print("FINGER VERIFIED");
  delay(1000);

  // ALREADY VOTED CHECK

  if (hasAlreadyVoted(voterID)) {
    unauthorized();

    lcd.clear();
    lcd.print("ALREADY VOTED");
    lcd.setCursor(0, 1);
    lcd.print("ACCESS DENIED");

    delay(2000);
    return;
  }

  // FACE VERIFICATION

  lcd.clear();
  lcd.print("FACE VERIFY");
  lcd.setCursor(0, 1);
  lcd.print("LOOK AT CAMERA");

  if (!verifyFaceWithESP32(voterID)) {
    unauthorized();

    lcd.clear();
    lcd.print("FACE NOT MATCH");
    lcd.setCursor(0, 1);
    lcd.print("ACCESS DENIED");

    delay(2000);
    return;
  }

  // BOTH BIOMETRICS SUCCESSFUL

  authorized();

  lcd.clear();
  lcd.print("AUTHORIZED");
  lcd.setCursor(0, 1);
  lcd.print("CAST YOUR VOTE");

  delay(1500);

  votingProcess(voterID);
}

// ============================================================
// WELCOME SCREEN
// ============================================================

void showWelcome() {
  lcd.clear();
  lcd.print("WELCOME TO EVM");
  lcd.setCursor(0, 1);
  lcd.print("ID + # A=ADMIN");
}

// ============================================================
// GET VOTER ID
// ============================================================

int getVoterID() {

  int voterID = 0;
  byte digits = 0;

  lcd.clear();
  lcd.print("ENTER VOTER ID:");
  lcd.setCursor(0, 1);

  while (true) {

    char key = getKeypadKey();

    if (key == 0) continue;

    if (key >= '0' && key <= '9') {

      if (digits < 2) {
        voterID = (voterID * 10) + (key - '0');
        lcd.print(key);
        digits++;
      }
    }

    else if (key == '#') {
      if (digits > 0) return voterID;
    }

    else if (key == '*') {
      lcd.clear();
      lcd.print("CANCELLED");
      delay(1000);
      return 0;
    }

    else if (key == 'A') {
      return -1;
    }
  }
}

// ============================================================
// VALIDATE VOTER ID
// ============================================================

bool isValidVoterID(int id) {
  return (id >= 1 && id <= MAX_VOTERS);
}

// ============================================================
// ALREADY VOTED CHECK
// ============================================================

bool hasAlreadyVoted(int id) {

  byte status = EEPROM.read(EEPROM_VOTED_START + id);

  return (status == 1);
}

// ============================================================
// FINGERPRINT VERIFICATION
// ============================================================

bool verifyVoterFingerprint(int voterID) {

  int p;
  unsigned long fingerStart = millis();

  // WAIT FOR FINGER

  while (millis() - fingerStart < 15000UL) {

    p = finger.getImage();

    if (p == FINGERPRINT_OK) break;

    if (p == FINGERPRINT_PACKETRECIEVEERR) return false;

    if (p != FINGERPRINT_NOFINGER &&
        p != FINGERPRINT_IMAGEFAIL) {
      return false;
    }

    delay(100);
  }

  if (p != FINGERPRINT_OK) return false;

  // CONVERT IMAGE

  p = finger.image2Tz();

  if (p != FINGERPRINT_OK) return false;

  // SEARCH DATABASE

  p = finger.fingerSearch();

  if (p == FINGERPRINT_OK) {
    return finger.fingerID == voterID;
  }

  return false;
}

// ============================================================
// ESP32-CAM FACE VERIFICATION
// Camera replies:
// FACE_ID=0, FACE_ID=1, etc.
// ============================================================

bool verifyFaceWithESP32(int voterID) {

  while (Serial.available()) {
    Serial.read();
  }

  Serial.println('C');

  unsigned long startTime = millis();
  String response = "";

  while (millis() - startTime < 20000UL) {

    while (Serial.available()) {

      char c = (char)Serial.read();

      if (c == '\n') {

        response.trim();

        if (response.startsWith("FACE_ID=")) {

          String idText = response.substring(8);
          idText.trim();

          if (idText.length() == 0) {
            response = "";
            continue;
          }

          bool validDigits = true;

          for (unsigned int i = 0; i < idText.length(); i++) {
            if (!isDigit(idText[i])) {
              validDigits = false;
            }
          }

          if (!validDigits) {
            response = "";
            continue;
          }

          int faceID = idText.toInt();

          // Voter 1 -> face 0
          // Voter 2 -> face 1
          // Voter 3 -> face 2
          // Voter 4 -> face 3

          return faceID == (voterID - 1);
        }

        if (response == "NO_FACE" ||
            response == "FACE_NOT_RECOGNIZED" ||
            response == "ENROLL_FAILED") {
          return false;
        }

        response = "";

      } else if (c != '\r') {

        response += c;

        if (response.length() > 48) {
          response = "";
        }
      }
    }

    delay(2);
  }

  return false;
}

// ============================================================
// CANDIDATE SELECTION
// ============================================================

void votingProcess(int voterID) {

  lcd.clear();
  lcd.print("SELECT CANDIDATE");
  lcd.setCursor(0, 1);
  lcd.print("BUTTON 1-4");

  while (true) {

    if (digitalRead(CANDIDATE_1_PIN) == LOW) {
      waitButtonRelease(CANDIDATE_1_PIN);
      confirmVote(1, voterID);
      return;
    }

    if (digitalRead(CANDIDATE_2_PIN) == LOW) {
      waitButtonRelease(CANDIDATE_2_PIN);
      confirmVote(2, voterID);
      return;
    }

    if (digitalRead(CANDIDATE_3_PIN) == LOW) {
      waitButtonRelease(CANDIDATE_3_PIN);
      confirmVote(3, voterID);
      return;
    }

    if (digitalRead(CANDIDATE_4_PIN) == LOW) {
      waitButtonRelease(CANDIDATE_4_PIN);
      confirmVote(4, voterID);
      return;
    }

    delay(10);
  }
}

// ============================================================
// CONFIRM VOTE
// ============================================================

void confirmVote(byte candidate, int voterID) {

  lcd.clear();
  lcd.print("CANDIDATE ");
  lcd.print(candidate);
  lcd.setCursor(0, 1);
  lcd.print("1=YES *=CANCEL");

  while (true) {

    char key = getKeypadKey();

    if (key == 0) continue;

    if (key == '1') {
      recordVote(candidate, voterID);
      return;
    }

    if (key == '*') {
      lcd.clear();
      lcd.print("VOTE CANCELLED");

      allIndicatorsOff();
      delay(2000);
      return;
    }
  }
}

// ============================================================
// RECORD VOTE WITH EEPROM JOURNAL
// ============================================================

void recordVote(byte candidate, int voterID) {

  if (candidate < 1 || candidate > 4 ||
      voterID < 1 || voterID > MAX_VOTERS ||
      hasAlreadyVoted(voterID)) {

    unauthorized();

    lcd.clear();
    lcd.print("VOTE NOT SAVED");
    lcd.setCursor(0, 1);
    lcd.print("CHECK STATUS");

    delay(2000);
    return;
  }

  int countAddress =
    EEPROM_CAND1_VOTES + ((candidate - 1) * 2);

  uint16_t oldCount = 0;
  EEPROM.get(countAddress, oldCount);

  uint16_t newCount = (uint16_t)(oldCount + 1);

  byte checksum = (byte)(
    voterID ^ candidate ^
    (byte)newCount ^
    (byte)(newCount >> 8) ^ 0x5A
  );

  // WRITE JOURNAL DATA FIRST

  EEPROM.update(EEPROM_TX_MARKER_ADDR, 0);
  EEPROM.update(EEPROM_TX_VOTER_ADDR, (byte)voterID);
  EEPROM.update(EEPROM_TX_CAND_ADDR, candidate);
  EEPROM.put(EEPROM_TX_COUNT_ADDR, newCount);
  EEPROM.update(EEPROM_TX_CHECK_ADDR, checksum);

  // COMMIT MARKER

  EEPROM.update(EEPROM_TX_MARKER_ADDR, EEPROM_TX_MARKER);

  recoverPendingVote();
  loadCandidateCounts();

  lcd.clear();
  lcd.print("VOTE RECORDED");
  lcd.setCursor(0, 1);
  lcd.print("THANK YOU");

  beepOnce();
  delay(3000);

  allIndicatorsOff();
}

// ============================================================
// ADMIN MENU
// ============================================================

void adminMenu() {

  lcd.clear();
  lcd.print("ADMIN ACCESS");
  lcd.setCursor(0, 1);
  lcd.print("ENTER PIN");

  delay(1000);

  String enteredPIN = "";

  while (enteredPIN.length() < 4) {

    char key = getKeypadKey();

    if (key == 0) continue;

    if (key >= '0' && key <= '9') {

      enteredPIN += key;

      lcd.setCursor(enteredPIN.length() - 1, 1);
      lcd.print('*');
    }

    if (key == '*') {
      lcd.clear();
      lcd.print("ADMIN CANCELLED");
      delay(1500);
      return;
    }
  }

  if (enteredPIN != ADMIN_PIN) {

    unauthorized();

    lcd.clear();
    lcd.print("WRONG ADMIN PIN");
    lcd.setCursor(0, 1);
    lcd.print("ACCESS DENIED");

    delay(2500);
    return;
  }

  lcd.clear();
  lcd.print("ADMIN MENU");
  lcd.setCursor(0, 1);
  lcd.print("1=RESET 2=EXIT");

  while (true) {

    char key = getKeypadKey();

    if (key == 0) continue;

    if (key == '1') {
      resetVotingStatus();
      return;
    }

    if (key == '2' || key == '*') {
      lcd.clear();
      lcd.print("ADMIN EXIT");
      delay(1500);
      return;
    }
  }
}

// ============================================================
// RESET VOTING STATUS
// ============================================================

void resetVotingStatus() {

  lcd.clear();
  lcd.print("RESET ALL?");
  lcd.setCursor(0, 1);
  lcd.print("1=YES *=NO");

  while (true) {

    char key = getKeypadKey();

    if (key == 0) continue;

    if (key == '1') {

      lcd.clear();
      lcd.print("RESETTING...");

      EEPROM.update(EEPROM_TX_MARKER_ADDR, 0);

      for (int i = 1; i <= MAX_VOTERS; i++) {
        EEPROM.update(EEPROM_VOTED_START + i, 0);
      }

      for (byte i = 0; i < 4; i++) {

        candidateVotes[i] = 0;

        int address = EEPROM_CAND1_VOTES + (i * 2);

        EEPROM.put(address, (uint16_t)0);
      }

      loadCandidateCounts();

      lcd.clear();
      lcd.print("RESET COMPLETE");
      lcd.setCursor(0, 1);
      lcd.print("ALL VOTERS CLEAR");

      delay(2500);
      return;
    }

    if (key == '*') {
      lcd.clear();
      lcd.print("RESET CANCELLED");
      delay(1500);
      return;
    }
  }
}

// ============================================================
// EEPROM INITIALIZATION
// ============================================================

void initializeEEPROM() {

  byte magic = EEPROM.read(EEPROM_MAGIC_ADDR);

  if (magic != EEPROM_MAGIC) {

    for (int i = 1; i <= MAX_VOTERS; i++) {
      EEPROM.update(EEPROM_VOTED_START + i, 0);
    }

    for (byte i = 0; i < 4; i++) {
      EEPROM.put(
        EEPROM_CAND1_VOTES + (i * 2),
        (uint16_t)0
      );
    }

    EEPROM.update(EEPROM_TX_MARKER_ADDR, 0);
    EEPROM.update(EEPROM_MAGIC_ADDR, EEPROM_MAGIC);
  }

  loadCandidateCounts();
  recoverPendingVote();
  loadCandidateCounts();
}

void loadCandidateCounts() {

  for (byte i = 0; i < 4; i++) {
    EEPROM.get(
      EEPROM_CAND1_VOTES + (i * 2),
      candidateVotes[i]
    );
  }
}

// ============================================================
// EEPROM JOURNAL RECOVERY
// ============================================================

void recoverPendingVote() {

  if (EEPROM.read(EEPROM_TX_MARKER_ADDR) != EEPROM_TX_MARKER) {
    return;
  }

  byte voterID = EEPROM.read(EEPROM_TX_VOTER_ADDR);
  byte candidate = EEPROM.read(EEPROM_TX_CAND_ADDR);

  uint16_t newCount = 0;
  EEPROM.get(EEPROM_TX_COUNT_ADDR, newCount);

  byte storedChecksum = EEPROM.read(EEPROM_TX_CHECK_ADDR);

  byte expectedChecksum = (byte)(
    voterID ^ candidate ^
    (byte)newCount ^
    (byte)(newCount >> 8) ^ 0x5A
  );

  if (voterID < 1 || voterID > MAX_VOTERS ||
      candidate < 1 || candidate > 4 ||
      storedChecksum != expectedChecksum) {

    EEPROM.update(EEPROM_TX_MARKER_ADDR, 0);
    return;
  }

  // APPLY ABSOLUTE VALUES, NOT ANOTHER INCREMENT

  EEPROM.put(
    EEPROM_CAND1_VOTES + ((candidate - 1) * 2),
    newCount
  );

  EEPROM.update(EEPROM_VOTED_START + voterID, 1);

  EEPROM.update(EEPROM_TX_MARKER_ADDR, 0);
}

// ============================================================
// PCF8574 ADDRESS DETECTION
// ============================================================

bool findKeypadPCF8574() {

  for (byte address = 0x20; address <= 0x27; address++) {

    Wire.beginTransmission(address);

    if (Wire.endTransmission() == 0) {
      keypadPCFAddress = address;
      return true;
    }
  }

  for (byte address = 0x38; address <= 0x3F; address++) {

    Wire.beginTransmission(address);

    if (Wire.endTransmission() == 0) {
      keypadPCFAddress = address;
      return true;
    }
  }

  return false;
}

// ============================================================
// PCF8574 WRITE
// ============================================================

void pcfWrite(byte value) {

  Wire.beginTransmission(keypadPCFAddress);
  Wire.write(value);
  Wire.endTransmission();
}

// ============================================================
// PCF8574 READ
// ============================================================

byte pcfRead() {

  byte value = 0xFF;

  Wire.requestFrom((int)keypadPCFAddress, 1);

  if (Wire.available()) {
    value = Wire.read();
  }

  return value;
}

// ============================================================
// GET KEYPAD KEY
// ============================================================

char getKeypadKey() {

  for (byte row = 0; row < 4; row++) {

    byte output = 0xFF;

    output &= ~(1 << row);
    output |= 0xF0;

    pcfWrite(output);

    delayMicroseconds(100);

    byte input = pcfRead();

    for (byte col = 0; col < 4; col++) {

      if ((input & (1 << (col + 4))) == 0) {

        char key = keyMap[row][col];

        while (keyIsPressed()) {
          delay(10);
        }

        pcfWrite(0xFF);

        return key;
      }
    }
  }

  pcfWrite(0xFF);

  return 0;
}

// ============================================================
// KEY PRESSED CHECK
// ============================================================

bool keyIsPressed() {

  for (byte row = 0; row < 4; row++) {

    byte output = 0xFF;

    output &= ~(1 << row);

    pcfWrite(output);

    delayMicroseconds(50);

    byte input = pcfRead();

    if ((input & 0xF0) != 0xF0) {
      return true;
    }
  }

  pcfWrite(0xFF);

  return false;
}

// ============================================================
// BUTTON RELEASE
// ============================================================

void waitButtonRelease(byte pin) {

  delay(50);

  while (digitalRead(pin) == LOW) {
    delay(10);
  }
}

// ============================================================
// AUTHORIZED INDICATION
// ============================================================

void authorized() {

  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, HIGH);
}

// ============================================================
// UNAUTHORIZED INDICATION
// ============================================================

void unauthorized() {

  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, HIGH);

  // TWO BEEPS

  digitalWrite(BUZZER_PIN, HIGH);
  delay(150);
  digitalWrite(BUZZER_PIN, LOW);

  delay(100);

  digitalWrite(BUZZER_PIN, HIGH);
  delay(150);
  digitalWrite(BUZZER_PIN, LOW);

  delay(500);

  digitalWrite(RED_LED_PIN, LOW);
}

// ============================================================
// SINGLE BEEP
// ============================================================

void beepOnce() {

  digitalWrite(BUZZER_PIN, HIGH);
  delay(120);
  digitalWrite(BUZZER_PIN, LOW);
}

// ============================================================
// TURN OFF ALL INDICATORS
// ============================================================

void allIndicatorsOff() {

  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
}