#include <Arduino.h>
#include <LiquidCrystal.h>
#include <Keypad.h>

// ==== LCD (8-bit parallel) ====
// LiquidCrystal(rs, enable, d0, d1, d2, d3, d4, d5, d6, d7)
LiquidCrystal lcd(A15, 50, A14, A13, A12, A11, A10, A9, A8, A7);

// ic
  String enteredCode = "";
  // ==== IC control pins ====
  #define PIN_TX_RECH 42
  #define PIN_RX_VMC  44
  #define PIN_TX_RECH2 36
  #define PIN_EN_KEYPAD 48
  #define PIN_EN_LCD    46
  #define PIN_DIR       38
//

// ==== MDB Commands ====
  #define CMD_RESET        0x08
  #define CMD_SETUP        0x09
  #define CMD_TUBE_STATUS  0x0A
  #define CMD_POLL         0x0B
  #define CMD_COIN_TYPE    0x0C
  #define CMD_DISPENSE     0x0D

  #define MDB_ACK          0x00
  #define MDB_NAK          0xFF
  #define MDB_RX_MAX       128

  static uint8_t mdbRxBuf[MDB_RX_MAX];
  uint8_t rxIndex = 0;
  unsigned long tPrev = 0;
// 

// ==== Keypad Setup ====
  const byte ROWS = 4;
  const byte COLS = 3;
  char keys[ROWS][COLS] = {
    {'1','2','3'},
    {'4','5','6'},
    {'7','8','9'},
    {'0','E','C'}
  };
//

bool EN_LCD = false ; // lcd - 
bool EN_keypad = false ; // 
bool EN_MDB = false ;

byte rowPins[ROWS] = {A0, A1, A2, A3};
byte colPins[COLS] = {A4, A5, A6};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ==== Credit tracking ====
float credit = 0.0;

// ==== Serial print helper ====
void serialPrint(const String &msg) { Serial.print(msg); }
void serialPrintln(const String &msg) { Serial.println(msg); }

void setup() {

// ic
  pinMode(42,OUTPUT);  // tx rech , p  ic 4066b
  pinMode(44,OUTPUT);  // rx VMC , p  ic 4066b
  pinMode(36,OUTPUT);  // tx rech , p , ic 4066b

  digitalWrite(42,1);
  digitalWrite(44,1);
  digitalWrite(36,0);


  pinMode(48,OUTPUT);  // en ic 74ls245 , keypad with VMC OR Recharge , en=0 It means keypad with vmc  
  pinMode(46,OUTPUT);  // en ic 74ls245 , lcd with VMC OR Recharge , en=0 It means lcd with vmc  
  
  digitalWrite(48,1);
  digitalWrite(46,1);

  // DIR HIGH
  pinMode(38,OUTPUT);  // dima HIGH dir ic 74ls245
  digitalWrite(38,1);

//

  Serial.begin(9600);   // USB debug
  Serial1.begin(9600);


  serialPrintln("MDB Bus Sniffer - Listening on Serial1");
  serialPrintln("---");

  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("La recharge ");
  lcd.setCursor(0, 1);
  lcd.print("R_Credit: 0.0 DH");

  // ==== USART1 (CoinAcc -> VMC) ====
  // UCSR1A = 0;
  // UCSR1B = 0;
  // UCSR1C = 0;
  UCSR1C |= (1 << UCSZ10) | (1 << UCSZ11); 
  UCSR1B |= (1 << UCSZ12);
  // UBRR1 = 103; 
  // UCSR1B |= (1 << RXEN1) | (1 << TXEN1);  // enable RX + TX



  lcd.clear();
  // Example: disable LCD
  for (int i = A7; i <= A15; i++) {
    pinMode(i, INPUT);
  }
  pinMode(50, INPUT);
  digitalWrite(46, 0);
  EN_LCD = false;


}

void updateLCD() {

  if(EN_LCD){

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("R_Credit :");
    lcd.setCursor(0, 1);
    lcd.print(credit, 1);
    lcd.print(" DH");

  }

}

// loop
void loop() {
    // Poll MDB every 100ms
  unsigned long now = millis();

  if (EN_MDB && (now - tPrev > 100)) {
    tPrev = millis();
    MDB_poll();
    // readResponse();
  }
  readResponse();

  // ==== CoinAcceptor -> VMC ====
  if(!EN_MDB){
    if (UCSR1A & (1 << RXC1)) {
      uint16_t data = UDR1;
      uint8_t byteValue = data & 0xFF;

      // serialPrint("DATA CoinAcc to VMC  : ");
      // if (byteValue < 0x10) serialPrint("0");
      // serialPrintln(String(byteValue, HEX));

      if (byteValue == 0x51) { credit += 0.5; updateLCD(); }
      if (byteValue == 0x50) { credit += 0.25; updateLCD(); }
      if (byteValue == 0x52) { credit += 1; updateLCD(); }
      if (byteValue == 0x54) { credit += 2.5; updateLCD(); }
    }
  }

  // updateLCD();

  // ==== Keypad handling ====
  // if(EN_keypad){

    digitalWrite(48,1);
    char key = keypad.getKey();
    if (key) {
      Serial.println(key);
      if (key == 'C' || enteredCode.toInt() == 9 ) {
        // Validate entered code
        if (enteredCode.length() > 0) {
          int mode = enteredCode.toInt();  // no need to strip C anymore
          applyICSetting(mode);
        }
        enteredCode = ""; // reset after enter
      } else {
        enteredCode += key;
        lcd.setCursor(0, 1);
        lcd.print("Code: " + enteredCode + "   ");
      }
    }
  if(!EN_keypad){

    digitalWrite(48,0);
    for (int i = A0; i <= A6; i++) {
      pinMode(i, INPUT);
    }
  }
  // }

  delay(5);

}
// end loop 

// void applyICSetting(int code) {

//   if (code == 1) { 
//         // lcd with rech
//         Serial.print("M : 1C LCD- Recharge ");
//         digitalWrite(46, 1);
//         // LCD_rech();

//         LiquidCrystal lcd(A15, 50, A14, A13, A12, A11, A10, A9, A8, A7);
//         lcd.begin(16, 2);

//         lcd.setCursor(0, 0);
//         lcd.print("LCD - REC ");

//         delay(3000); 
//         lcd.clear();

//         EN_LCD = true;

//   } else if (code == 2) {
//         // lcd with VMC
//         Serial.print("M : 2C LCD- VMC ");
//         // LCD_VMC();

//         lcd.clear();
//         lcd.setCursor(0, 0);
//         lcd.print("LCD - VMC ");

//         delay(3000); 

//         lcd.clear();
//         // Example: disable LCD
//         for (int i = A7; i <= A15; i++) {
//           pinMode(i, INPUT);
//         }
//         pinMode(50, INPUT);
//         digitalWrite(46, 0);
//         EN_LCD = false;

//   } else if (code == 3) {
//         // keypad with rech
//         Serial.print("M : 3C");
//         // keypad_rech();

//         digitalWrite(48, 0);
//         EN_keypad = true;

//   } else if (code == 4) {
//         // keypad with VMC
//         Serial.print("M : 4C keypad - VMC & rech ");
//         // keypad_VMC_rech();

//         for (int i = A0; i <= A6; i++) {
//           pinMode(i, INPUT);
//         }
//         digitalWrite(48, 0);
//         EN_keypad = false;
    
//   } else if (code == 5) {
//         Serial.print("M : 5C mdb-vmc");
//         // MDB_VMC();
//           digitalWrite(42,1);
//           digitalWrite(44,1);
//           digitalWrite(36,0);
//           EN_MDB = false ;



//   } else if (code == 6) {
//         Serial.print("M : 6C mdb-rech");
//         // MDB_rech();
//         // add your pin settings here
//           digitalWrite(42,0);
//           digitalWrite(44,0);
//           digitalWrite(36,1);
//           EN_MDB = true ;
//             // MDB init
//           delay(100);

//           // MDB_reset(); delay(200);
//           // MDB_setup(); delay(200);
//           // MDB_coinType(0b0000000000111111, 0b0000000000111111); // enable all coins
//           // delay(1000);


//   } else if (code == 9) {
//     Serial.println("la recharge");

//     Serial.println(" mdb-rech ");
//     Serial.println(" LCD-rech ");
//     Serial.println(" keypad-rech ");

//     // MDB 
//     // LCD 
//     // Keypad 

//   } else {
//     // default
//   }
// }

void applyICSetting(int code) {
  if (code == 1) { // LCD - Recharge
    Serial.println("M: 1 LCD-Recharge");
    LCD_rech();

  } else if (code == 2) { // LCD - VMC
    Serial.println("M: 2 LCD-VMC");
    LCD_VMC();

  } else if (code == 3) { // Keypad - Recharge
    Serial.println("M: 3 Keypad-Recharge");
    keypad_rech();

  } else if (code == 4) { // Keypad - VMC & Recharge
    Serial.println("M: 4 Keypad-VMC+Rech");
    keypad_VMC_rech();

  } else if (code == 5) { // MDB - VMC
    Serial.println("M: 5 MDB-VMC");
    MDB_VMC();

  } else if (code == 6) { // MDB - Recharge
    Serial.println("M: 6 MDB-Recharge");
    MDB_rech();

  } else if (code == 9) { // MDB + LCD + Keypad all with Recharge
    Serial.println("M: 99 FULL Recharge");

    MDB_rech();
    LCD_rech();
    keypad_rech();

    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("La recharge ");
    delay(3000);
    lcd.clear();
    updateLCD();
    
  }
}

// ==== MDB COMMANDS ====
  void MDB_reset() {
    uint8_t cmd[] = { CMD_RESET };
    sendCommand(cmd, 1);
  }
  void MDB_setup() {
    uint8_t cmd[] = { CMD_SETUP };
    sendCommand(cmd, 1);
  }
  void MDB_poll() {
    uint8_t cmd[] = { CMD_POLL };
    sendCommand(cmd, 1);
  }
  void MDB_coinType(uint16_t enable, uint16_t manual) {
    uint8_t cmd[5] = {
      CMD_COIN_TYPE,
      (uint8_t)(enable >> 8), (uint8_t)enable,
      (uint8_t)(manual >> 8), (uint8_t)manual
    };
    sendCommand(cmd, 5);
  }
  void MDB_dispense(uint8_t coin) {
    uint8_t cmd[] = { CMD_DISPENSE, coin };
    sendCommand(cmd, 2);
  }
  // ==== MDB Send ====
  void sendCommand(const uint8_t *cmd, uint8_t len) {
    uint8_t checksum = 0;

    UCSR1B |= (1 << TXB81);
    Serial1.write(cmd[0]);
    UCSR1B &= ~(1 << TXB81);
    checksum += cmd[0];

    for (uint8_t i = 1; i < len; i++) {
      Serial1.write(cmd[i]);
      checksum += cmd[i];
    }
    Serial1.write(checksum & 0xFF);
  }
// 

void readResponse() {
  while (Serial1.available()) {
    uint8_t b = Serial1.read();
    mdbRxBuf[rxIndex++] = b;

    if (rxIndex == 1 && b == MDB_ACK) {
      rxIndex = 0;
      return;
    }

    if (rxIndex > 1) {
      uint8_t checksum = 0;
      for (uint8_t i = 0; i < rxIndex - 1; i++) checksum += mdbRxBuf[i];
      checksum &= 0xFF;

      if (mdbRxBuf[rxIndex - 1] == checksum) {
        Serial1.write(MDB_ACK);
        processEvent(mdbRxBuf[0]);
        rxIndex = 0;
      }
    }
    Serial1.write(MDB_ACK);

  }
}
//
  // void readResponse() {
  //   while (Serial1.available()) {
  //     uint8_t b = Serial1.read();

  //     // protect buffer
  //     if (rxIndex >= MDB_RX_MAX) {
  //       rxIndex = 0; // overflow protection
  //       Serial.println("RX overflow, reset");
  //       continue;
  //     }

  //     mdbRxBuf[rxIndex++] = b;

  //     // ACK only when single-byte ACK received
  //     if (rxIndex == 1 && b == MDB_ACK) {
  //       rxIndex = 0;
  //       return;
  //     }

  //     // if we have at least 2 bytes, check checksum (last byte is checksum)
  //     if (rxIndex > 1) {
  //       uint8_t checksum = 0;
  //       for (uint8_t i = 0; i < rxIndex - 1; i++) checksum += mdbRxBuf[i];
  //       checksum &= 0xFF;

  //       if (mdbRxBuf[rxIndex - 1] == checksum) {
  //         // valid frame
  //         Serial1.write(MDB_ACK);         // single ACK
  //         processEvent(mdbRxBuf[0]);     // process first byte as event code
  //         rxIndex = 0;
  //       }
  //     }
  //   }
  // }

  // void readResponse() {
  //   static unsigned long lastByteTime = 0;

  //   while (Serial1.available()) {
  //     uint8_t b = Serial1.read();
  //     lastByteTime = millis();

  //     if (rxIndex >= MDB_RX_MAX) {
  //       rxIndex = 0; // overflow protection
  //       continue;
  //     }

  //     mdbRxBuf[rxIndex++] = b;

  //     if (rxIndex > 1) {
  //       uint8_t checksum = 0;
  //       for (uint8_t i = 0; i < rxIndex - 1; i++) checksum += mdbRxBuf[i];
  //       checksum &= 0xFF;

  //       if (mdbRxBuf[rxIndex - 1] == checksum) {
  //         Serial1.write(MDB_ACK);   // ✅ ACK only once
  //         processEvent(mdbRxBuf[0]);
  //         rxIndex = 0;
  //       }
  //     }
  //   }

  //   // reset buffer if stuck (timeout 50 ms)
  //   if (rxIndex > 0 && (millis() - lastByteTime > 50)) {
  //     rxIndex = 0;
  //   }
  // }
//

// ==== MDB Events → Update Credit ====
  void processEvent(uint8_t code) {
    switch (code) {
      case 0x50: credit += 0.5; Serial.println("0.5 DH") ;updateLCD(); break;
      case 0x40: credit += 0.5; Serial.println("0.5 DH");updateLCD(); break;
      case 0x51: credit += 1.0; Serial.println("1 DH");updateLCD(); break;
      case 0x41: credit += 1.0; Serial.println("1 DH");updateLCD(); break;
      case 0x42: credit += 2.0; Serial.println("2 DH");updateLCD(); break;
      case 0x52: credit += 2.0; Serial.println("2 DH");updateLCD(); break;
      case 0x54: credit += 5.0; Serial.println("5 DH");updateLCD(); break;
      case 0x44: credit += 5.0; Serial.println("5 DH");updateLCD(); break;
      case 0x48: credit += 10.0; Serial.println("10 DH"); updateLCD(); break;

      // case 0x01: delay(2000); returnChange(credit); break;
    }
  }
//

// ================== MDB CONTROL ==================
  void MDB_rech() {
    digitalWrite(PIN_TX_RECH, LOW);
    digitalWrite(PIN_RX_VMC, LOW);
    digitalWrite(PIN_TX_RECH2, HIGH);
    EN_MDB = true;
  }

  void MDB_VMC() {
    digitalWrite(PIN_TX_RECH, HIGH);
    digitalWrite(PIN_RX_VMC, HIGH);
    digitalWrite(PIN_TX_RECH2, LOW);
    EN_MDB = false;
  }
//

// ================== LCD CONTROL ==================
  void LCD_rech() {
    LiquidCrystal lcd(A15, 50, A14, A13, A12, A11, A10, A9, A8, A7);
    lcd.begin(16, 2);
    digitalWrite(PIN_EN_LCD, HIGH);  // enable LCD to recharge
    EN_LCD = true;

  }

  void LCD_VMC() {
    // disable LCD from recharge
    digitalWrite(PIN_EN_LCD, LOW);
    EN_LCD = false;

    // put LCD pins to INPUT (avoid conflict)
    for (int i = A7; i <= A15; i++) pinMode(i, INPUT);
    pinMode(50, INPUT);
  }

//

// ================== KEYPAD CONTROL ==================
  void keypad_rech() {
    digitalWrite(PIN_EN_KEYPAD, LOW);  // connect keypad → recharge
    EN_keypad = true;
  }

  void keypad_VMC_rech() {
    digitalWrite(PIN_EN_KEYPAD, LOW);  // keypad goes with VMC & recharge
    EN_keypad = false;
    for (int i = A0; i <= A6; i++) pinMode(i, INPUT);
  }
  
//


