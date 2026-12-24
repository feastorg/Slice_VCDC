// The readings, and the channel enables on serial: what is refused, and a full
// receive buffer.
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

int main()
{
    hostLevel[6] = HIGH;
    setup();
    CHECK(hostMode[6] == OUTPUT && hostLevel[6] == LOW); // the isolated supply is on

    // 2.5 V is 0 A and 0 V; 40 mV/A and 200.5 V of bus per volt.
    hostAnalog[A0] = 594; // 2.903 V
    hostAnalog[A2] = 573; // 2.801 V
    hostAnalog[A1] = hostAnalog[A3] = 777;
    for (int i = 0; i < 3; i++) // the same on each pass
    {
        run(1);
        CHECK(fabs(channel(0) - 10.08) < 0.01);
        CHECK(fabs(channel(2) - 60.27) < 0.01);
        CHECK(isnan(channel(1)) && isnan(channel(3)));
    }
    Serial.out.clear();
    run(1);
    CHECK(Serial.out == "10.08, nan, 60.27, nan\r\n");
    hostAnalog[A0] = 430; // 2.102 V
    hostAnalog[A2] = 3;   // no isolated supply
    run(1);
    CHECK(fabs(channel(0) + 9.96) < 0.01);
    CHECK(isnan(channel(2)));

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
    return checkReport("test_serial");
}
