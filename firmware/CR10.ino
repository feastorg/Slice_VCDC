#include <Wire.h>
#include <SPI.h>
#include <bsc_parse.h>

#define I2C_ADR 18 //Set this however you want

typedef union //Define a float that can be broken up and sent via I2C
{
 float number;
 uint8_t bytes[4];
} FLOATUNION_t;

FLOATUNION_t RX_P1;
FLOATUNION_t RX_P2;
FLOATUNION_t RX_P3;
FLOATUNION_t RX_P4;


#define CURR1 A0
#define CURR2 A1
#define CURR3 A2
#define CURR4 A3

double CH1, CH2, CH3, CH4;

//Default all channels enabled
int CH1_T = 1;
int CH2_T = 1;
int CH3_T = 1;
int CH4_T = 1;

const unsigned long RX_IDLE_MS = 100;
char line[32];           // the serial line in hand
byte lineLen = 0;        // stops at sizeof line, which marks a line too long
bool rxOverrun = false;  // dropping input until the line is idle

void setup() {
  // put your setup code here, to run once:
  Wire.begin(I2C_ADR);                // join i2c bus with address #8
  //Wire.onReceive(receiveEvent); // register event
  Wire.onRequest(requestEvent); // register event

  Serial.begin(115200);

  while (!Serial) delay(1); // wait for Serial on Leonardo/Zero, etc
  delay(500);

}

void loop() {

  pollOverrun();
  if (!rxOverrun) {
    pollSerial();
  }

  //Add some way to read and save 'Zero' current for each channel?
  
  int filterStrength = 50;
  //Read in all current values, low-pass 'em
  for(int i=0; i<filterStrength; i++){
    CH1 += analogRead(CURR1);
    CH2 += analogRead(CURR2);
    CH3 += analogRead(CURR3);
    CH4 += analogRead(CURR4);
  }

  CH1 = ((CH1/filterStrength)*0.0244379275)-12.4;
  CH2 = ((CH2/filterStrength)*0.0244379275)-12.4;
  CH3 = ((CH3/filterStrength)*0.0244379275)-12.4;
  CH4 = ((CH4/filterStrength)*0.0244379275)-12.4;

  //Print em
  Serial.print(CH1); 
  Serial.print(", ");
  Serial.print(CH2); 
  Serial.print(", ");
  Serial.print(CH3);
  Serial.print(", ");
  Serial.println(CH4);

  //test
  //Serial.print(CH1_T); 
  //Serial.print(", ");
  //Serial.print(CH2_T); 
  //Serial.print(", ");
  //Serial.print(CH3_T);
  //Serial.print(", ");
  //Serial.println(CH4_T);



  //delay(1000);
}

void receiveEvent(int howMany) {
  RX_P1.number = 0; RX_P2.number = 0; RX_P3.number = 0; RX_P4.number = 0;
  int ByteCount = 0;
  while (1 <= Wire.available()) { // loop through all but the last
    if (ByteCount == 0)
    {
      RX_P1.bytes[0] = Wire.read(); // receive a byte as character
    }
    else if (ByteCount == 1)
    {
      RX_P2.bytes[0] = Wire.read(); // receive a byte as character
    }
    else if (ByteCount == 2)
    {
      RX_P3.bytes[0] = Wire.read(); // receive a byte as character
    }
    else if (ByteCount == 3)
    {
      RX_P4.bytes[ByteCount] = Wire.read(); // receive a byte as character
    }
    ByteCount++;
  }
  CH1_T = RX_P1.number;
  CH2_T = RX_P2.number;
  CH3_T = RX_P3.number;
  CH4_T = RX_P4.number;

}

void requestEvent() {
  //needs changing
  
  RX_P1.number = CH1;
  RX_P2.number = CH2;
  RX_P3.number = CH3;
  RX_P4.number = CH4;
  
  //Send parameters if set to be requested
  if(CH1_T){
    for (int i = 0; i <=3; i++)
    {
      Wire.write(RX_P1.bytes[i]);
    }
  }

  if(CH2_T){
    for (int i = 0; i <=3; i++)
    {
      Wire.write(RX_P2.bytes[i]);
    }
  }

  if(CH3_T){
    for (int i = 0; i <=3; i++)
    {
      Wire.write(RX_P3.bytes[i]);
    }
  }

  if(CH4_T){
    for (int i = 0; i <=3; i++)
    {
      Wire.write(RX_P4.bytes[i]);
    }
  }
}


// A full receive buffer may have lost bytes, and what is left can join up into
// a line that was never sent. So nothing from before the line has been idle for
// RX_IDLE_MS is used, and the channel enables stay as they are: the sketch
// drives no outputs. The core gives no sign of a loss, but the buffer stays
// full until it is read, so this runs every pass.
void pollOverrun() {
  static unsigned long lastRx = 0;
  if (!rxOverrun) {
    if (Serial.available() < SERIAL_RX_BUFFER_SIZE - 1) {
      return;
    }
    rxOverrun = true;
    lineLen = 0;
    Serial.println(F("ERR: OVERRUN, input dropped"));
    lastRx = millis();
  }
  while (Serial.available()) {
    Serial.read();
    lastRx = millis();
  }
  if (millis() - lastRx >= RX_IDLE_MS) {
    rxOverrun = false;
  }
}

// At most one line per loop pass.
void pollSerial() {
  while (Serial.available()) {
    char inChar = (char)Serial.read();
    if (inChar == '\r') {
      continue;
    }
    if (inChar != '\n') {
      if (lineLen < sizeof line) {
        line[lineLen++] = inChar;
      }
      continue;
    }
    bool fits = lineLen < sizeof line;
    if (fits) {
      line[lineLen] = '\0';
    }
    lineLen = 0;
    if (!fits || !handleLine()) {
      Serial.println(F("ERR: want 1,1,0,1"));
    }
    return;
  }
}

// "1,1,0,1": 0 disables a channel in I2C reads and another number enables it.
// Anything but four whole numbers is refused and changes nothing.
bool handleLine() {
  long v[4];
  char *rest = line;
  for (byte i = 0; i < 4; i++) {
    if (!rest) {
      return false;
    }
    char *field = rest;
    rest = strchr(field, ',');
    if (rest) {
      *rest++ = '\0';
    }
    if (!bsc::parseLong(field, -32768, 32767, &v[i])) {
      return false;
    }
  }
  if (rest) {
    return false;
  }

  CH1_T = v[0];
  Serial.println("Got it!");
  CH2_T = v[1];
  Serial.println("Got it!");
  CH3_T = v[2];
  Serial.println("Got it!");
  CH4_T = v[3];
  Serial.println("Got it!");
  return true;
}
