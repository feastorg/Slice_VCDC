// The readings, the channel enables on serial (what is refused, and a full
// receive buffer), the e-stop on the status LED and the watchdog.
#include <Arduino.h>
#include "check.h"

// The Arduino builder declares a sketch's functions; these are used before
// they are defined.
void requestEvent();
void pollOverrun();
void pollSerial();
bool handleLine();
#include "../../CR10.ino"

static void run(int ms)
{
    while (ms--)
    {
        hostMs++;
        loop();
    }
}
static std::string send(const std::string &s)
{
    Serial.out.clear();
    Serial.in += s + "\n";
    run(1);
    return Serial.out;
}
static bool printed(const char *s) { return Serial.out.find(s) != std::string::npos; }
static bool enables(int a, int b, int c, int d) { return CH1_T == a && CH2_T == b && CH3_T == c && CH4_T == d; }

static float channel(int i)
{
    float f;
    memcpy(&f, Wire.hostRead().data() + 4 * i, 4);
    return f;
}

static bool led(int r, int g)
{
    return bsc_host_led_frame[0] == g && bsc_host_led_frame[1] == r && bsc_host_led_frame[2] == 0;
}

// An I2C read at any moment gives the last frame that was written with
// interrupts off, so one never sees half of an update.
static std::string published;
static int irqs, torn, updates;
static void onIrq()
{
    irqs++;
    torn += Wire.hostRead() != published;
}
static void onInterrupts()
{
    updates += Wire.hostRead() != published;
    published = Wire.hostRead();
}

static int disables;
static unsigned long enabledAt;
static void onDisable()
{
    disables++;
    CHECK(!hostWdtOn);
    CHECK(hostMode[6] == -1); // before anything else in setup()
}
static void onEnable() { enabledAt = hostMs; }

int main()
{
    hostLevel[6] = HIGH;
    hostLevel[2] = LOW;
    hostWdtOn = true;
    hostOnWdtDisable = onDisable;
    hostOnWdtEnable = onEnable;
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    CHECK(disables == 1);
    CHECK(Wire.address == 17); // slice.yaml, address_default
    CHECK(enabledAt >= 1000 && hostWdtOn && hostWdtTimeout == WDTO_1S && hostWdtResets == 0);

    // Before the first reading an I2C read gives nan, not 0 A and 0 V.
    CHECK(Wire.hostRead().size() == 16);
    for (int i = 0; i < 4; i++)
        CHECK(isnan(channel(i)));

    // A stop held at power-up shows, a release takes 25 ms, one LOW sample is a
    // stop, and readings go on.
    CHECK(hostMode[2] == INPUT);
    run(1);
    CHECK(led(50, 0) && hostWdtResets == 1);
    hostLevel[2] = HIGH;
    run(20);
    CHECK(led(50, 0));
    run(10);
    CHECK(led(0, 25));
    hostLevel[2] = LOW;
    Serial.out.clear();
    run(1);
    CHECK(led(50, 0) && !Serial.out.empty());
    hostLevel[2] = HIGH;
    run(40);
    CHECK(led(0, 25) && hostWdtResets == 72);

    CHECK(hostMode[6] == OUTPUT && hostLevel[6] == LOW); // the isolated supply is on

    // 2.5 V is 0 A and 0 V; 40 mV/A and 31.0 V of bus per volt.
    hostAnalog[A0] = 594; // 2.903 V
    hostAnalog[A2] = 908; // 4.438 V
    hostAnalog[A1] = hostAnalog[A3] = 777;
    for (int i = 0; i < 3; i++) // the same on each pass
    {
        run(1);
        CHECK(fabs(channel(0) - 10.08) < 0.01);
        CHECK(fabs(channel(2) - 60.08) < 0.01);
        CHECK(isnan(channel(1)) && isnan(channel(3)));
    }
    Serial.out.clear();
    run(1);
    CHECK(Serial.out == "10.08, nan, 60.08, nan\r\n");
    hostAnalog[A0] = 430; // 2.102 V
    hostAnalog[A2] = 3;   // no isolated supply
    run(1);
    CHECK(fabs(channel(0) + 9.96) < 0.01);
    CHECK(isnan(channel(2)));

    // A reversed bus reads negative while A2 is over 1.25 V, and nan under it.
    hostAnalog[A2] = 313; // 1.530 V
    run(1);
    CHECK(fabs(channel(2) + 30.08) < 0.01);
    hostAnalog[A2] = 115; // 0.562 V, 60 V reversed if the AMC1311 followed it
    run(1);
    CHECK(isnan(channel(2)));

    // The current sensor's range is 0.5 to 4.5 V, +-50 A. Under 0.4 V and over
    // 4.8 V it is dead, shorted or far out of range.
    hostAnalog[A0] = 102;
    run(1);
    CHECK(fabs(channel(0) + 50.04) < 0.01);
    hostAnalog[A0] = 82; // 0.401 V
    run(1);
    CHECK(fabs(channel(0) + 52.48) < 0.01);
    hostAnalog[A0] = 982; // 4.800 V
    run(1);
    CHECK(fabs(channel(0) - 57.49) < 0.01);
    for (int raw : {81, 0, 983, 1023})
    {
        hostAnalog[A0] = raw;
        Serial.out.clear();
        run(1);
        CHECK(isnan(channel(0)));
        CHECK(Serial.out.substr(0, 5) == "nan, ");
    }

    run(2);
    CHECK(enables(1, 1, 1, 1) && Wire.hostRead().size() == 16);
    CHECK(send("1,0,0,1\r").substr(0, 36) == "Got it!\r\nGot it!\r\nGot it!\r\nGot it!\r\n");
    CHECK(enables(1, 0, 0, 1) && Wire.hostRead().size() == 8);

    for (const char *bad : {"", "1", "1,1,1", "1,1,1,1,1", "1,1,x,1", "1,1,1,1x", "1 1 1 1", "1,,1,1", "1,1,1,40000",
                            "1,1,1,0000000000000000000000000000001"})
    {
        CHECK(send(bad).substr(0, 4) == "ERR:");
        CHECK(!printed("Got it!"));
    }
    CHECK(enables(1, 0, 0, 1));

    // Two lines at once are both taken, one per pass.
    Serial.in = "0,1,0,0\n0,1,1,0\n";
    run(1);
    CHECK(enables(0, 1, 0, 0));
    run(1);
    CHECK(enables(0, 1, 1, 0));

    // 63 bytes fill the buffer, so bytes may be lost: nothing in hand or
    // waiting is used until the line has been idle for 100 ms.
    Serial.in = std::string(62, '1');
    run(1);
    CHECK(!printed("OVERRUN"));
    send("");
    Serial.in = "1,1,"; // half a line in hand
    run(1);
    Serial.out.clear();
    Serial.in = "1,1,1,1\n" + std::string(55, '\n');
    run(1);
    CHECK(printed("ERR: OVERRUN, input dropped\r\n") && Serial.in.empty());
    for (int i = 0; i < 6; i++)
    {
        Serial.in = "1,1,1,1\n";
        run(99);
    }
    CHECK(enables(0, 1, 1, 0));
    run(2);
    CHECK(send("0,1").substr(0, 4) == "ERR:"); // the rest of the half line
    CHECK(enables(0, 1, 1, 0));
    send("1,1,0,1");
    CHECK(enables(1, 1, 0, 1));

    // The values and the enables change only with interrupts off, and in one step.
    send("1,0,1,0");
    published = Wire.hostRead();
    hostOnIrq = onIrq;
    hostOnInterrupts = onInterrupts;
    for (int i = 0; i < 6; i++)
    {
        hostAnalog[A0] = 500 + 20 * i;
        hostAnalog[A2] = 600 - 20 * i;
        updates = 0;
        run(1);
        CHECK(updates == 1); // both values
        updates = 0;
        hostAnalog[A2] += 7;
        send(i % 2 ? "1,0,1,0" : "0,0,1,1");
        CHECK(updates == 2); // the enables, then the values
    }
    CHECK(irqs > 1000 && torn == 0);
    return checkReport("test_serial");
}
