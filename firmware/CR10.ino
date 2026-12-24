#include <Wire.h>
#include <SPI.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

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


// The channels are the Nano's A0 to A3. A0 is the measured current, the ACS724's
// 2.5 V + 40 mV/A, and A2 the bus voltage, 2.5 V + Vbus/BUS_RATIO. A1 and A3 are not
// connected and read nan. A2 is near 0 V when the isolated side has no supply,
// and then reads nan too. So does a current sensor under CURR_MIN_V or over
// CURR_MAX_V, -52.5 A and 57.5 A. Its range, +-50 A, is 0.5 to 4.5 V, and it
// saturates at about 0.3 V and 4.7 V (VOL and VOH), so it is dead or shorted, or
// the current is far out of range.
#define CURR1 A0
#define VOLT1 A2
#define ISO_DIS 6 //the isolated supply's power-disable input: LOW = on

const double COUNT_V = 5.0/1023; //volts per ADC count, at +5V = 5.0 V
const double CURR_MIN_V = 0.4;
const double CURR_MAX_V = 4.8;

// Volts of bus per volt at the AMC1311, set by RX1-RX6 and RSNS1 (20.0k):
// (6 x 100k + 20.0k) / 20.0k = 31.0. A board with 665k in RX1-RX6, as drawn
// before December 2026, needs 200.5 here.
const double BUS_RATIO = 31.0;

// Bus e-stop, LOW = stop. No internal pull-up: it would hold an open line at
// run. The board drives no outputs, so a stop only shows on the status LED.
bsc::EStop estop(2, bsc::EStop::NoPullUp);
bsc::StatusLed statusLed; // D1 on D5

// requestEvent() reads the values and the enables in the I2C interrupt, so they
// are written with interrupts off, all four together: else a reply could carry
// half of a number, or halves of two readings.
// They read nan until the first reading, as an I2C read can come during the
// boot second.
double CH1 = NAN, CH2 = NAN, CH3 = NAN, CH4 = NAN;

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
  // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
  // wdt_disable() does. Without a bootloader nothing else clears it.
  MCUSR = 0;
  wdt_disable();
  digitalWrite(ISO_DIS, LOW);
  pinMode(ISO_DIS, OUTPUT);
  estop.begin();
  statusLed.begin();
  statusLed.set(bsc::StatusLed::Boot);
  Wire.begin(I2C_ADR);                // join i2c bus with address #8
  //Wire.onReceive(receiveEvent); // register event
  Wire.onRequest(requestEvent); // register event

  Serial.begin(115200);

  while (!Serial) delay(1); // wait for Serial on Leonardo/Zero, etc
  bsc::bootWait(estop, 1000, nullptr);
  wdt_enable(WDTO_1S); // a loop pass takes about 12 ms
}

void loop() {
  wdt_reset();
  estop.poll(millis());
  statusLed.set(bsc::StatusLed::stateFor(estop.asserted(), false));

  pollOverrun();
  if (!rxOverrun) {
    pollSerial();
  }

  //Add some way to read and save 'Zero' current for each channel?
  
  int filterStrength = 50;
  //Read both channels, low-pass 'em
  long currSum = 0, voltSum = 0;
  for(int i=0; i<filterStrength; i++){
    currSum += analogRead(CURR1);
    voltSum += analogRead(VOLT1);
  }

  double volts = voltSum*COUNT_V/filterStrength;
  double currVolts = currSum*COUNT_V/filterStrength;
  double amps = currVolts < CURR_MIN_V || currVolts > CURR_MAX_V ? NAN : (currVolts - 2.5)/0.040;
  double busVolts = volts < 1.25 ? NAN : (volts - 2.5)*BUS_RATIO;
  noInterrupts();
  CH1 = amps;
  CH2 = NAN;
  CH3 = busVolts;
  CH4 = NAN;
  interrupts();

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

  noInterrupts();
  CH1_T = v[0];
  CH2_T = v[1];
  CH3_T = v[2];
  CH4_T = v[3];
  interrupts();
  for (byte i = 0; i < 4; i++) {
    Serial.println("Got it!");
  }
  return true;
}
