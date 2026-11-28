#include <Arduino.h>
#include <ESP32Servo.h>
#include <Adafruit_NeoPixel.h>

// Initializing ultrasonic sensor ids
#define FRONT_TRIG 12
#define FRONT_ECHO 14

#define INNER_TRIG -1
#define INNER_ECHO -1

// Initializing LED and Servo ids
#define NEOPIXEL_PIN 25
#define SERVO 2

#define OPEN_THRESHOLD 25

Servo servo;

bool lidOpen = false;
unsigned long previousRead = 0;
unsigned long openStartTime = 0;

const unsigned long READ_INTERVAL = 100;
const unsigned long OPEN_DURATION = 3000;

void setup()
{
    Serial.begin(115200);
    pinMode(FRONT_TRIG, OUTPUT);
    pinMode(FRONT_ECHO, INPUT);

    servo.write(0);
    servo.attach(SERVO);
}

// read distance sensor, return in units of centimeters
float readDistance(int trig, int echo)
{
    digitalWrite(trig, LOW);
    delayMicroseconds(2);

    digitalWrite(trig, HIGH);
    delayMicroseconds(10); // 10us pulse to start sensing

    digitalWrite(trig, LOW);

    unsigned long duration = pulseIn(echo, HIGH, 30000UL);

    if (duration == 0)
    {
        return -1;
    }
    return duration * 0.01716f;
}

void loop()
{
    unsigned long currentTime = millis();
    if (currentTime - previousRead >= READ_INTERVAL)
    {
        previousRead = currentTime;
        float distance = readDistance(FRONT_TRIG, FRONT_ECHO);
        Serial.print("Distance: ");
        Serial.println(distance);

        if (distance > 0 && distance < OPEN_THRESHOLD)
        {
            if (!lidOpen)
            {
                servo.write(90);
                lidOpen = true;
                Serial.println("lid opened");
            }

            openStartTime = currentTime;
        }
        else if (currentTime - openStartTime >= OPEN_DURATION && lidOpen)
        {
            servo.write(0);
            lidOpen = false;
            Serial.println("lid closed");
        }
    }
}
