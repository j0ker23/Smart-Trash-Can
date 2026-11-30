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

bool lidOpen = false;
unsigned long previousReadTime = 0;
unsigned long openStartTime = 0;

const unsigned long READ_INTERVAL = 100;
const unsigned long OPEN_DURATION = 3000;

const float EMPTY_DISTANCE = 30.0f;
const float FULL_DISTANCE = 5.0f;

Adafruit_NeoPixel ring = Adafruit_NeoPixel(16, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800); // 16 LEDs

Servo servo;

void setup()
{
    Serial.begin(115200);
    pinMode(INNER_TRIG, OUTPUT);
    pinMode(INNER_ECHO, INPUT);

    pinMode(FRONT_TRIG, OUTPUT);
    pinMode(FRONT_ECHO, INPUT);

    digitalWrite(INNER_TRIG, LOW);

    servo.write(0);

    servo.attach(SERVO);
    ring.begin();
    ring.setBrightness(5);
    ring.clear();
    ring.show();
}

// read distance sensor, return in units of centimeters
float readDistance(int trig, int echo)
{
    const int NUM_READINGS = 3;
    float total_distance = 0;
    int valid_readings = 0;

    for (int i = 0; i < NUM_READINGS; i++)
    {
        digitalWrite(trig, LOW);
        delayMicroseconds(2);

        digitalWrite(trig, HIGH);
        delayMicroseconds(10); // 10us pulse to start sensing

        digitalWrite(trig, LOW);

        unsigned long duration = pulseIn(echo, HIGH, 30000UL);

        if (duration > 0)
        {
            total_distance += duration * 0.01716f;
            valid_readings++;
        }
    }

    if (valid_readings == 0)
    {
        return -1;
    }
    return total_distance / valid_readings;
}

int getCapacity()
{
    float distance = readDistance(INNER_TRIG, INNER_ECHO);

    if (distance < 0)
        return -1;

    float percentage = (EMPTY_DISTANCE - distance) / (EMPTY_DISTANCE - FULL_DISTANCE) * 100.0f;

    percentage = constrain(percentage, 0.0f, 100.0f);

    return static_cast<int>(percentage);
}

void updateLEDRing(float capacity)
{
    int numLEDs = round((capacity / 100.0f) * ring.numPixels());

    uint8_t red = 0;
    uint8_t green = 0;

    // sets to green
    if (capacity <= 30)
    {
        red = 0;
        green = 255;
    }
    // sets to yellow
    else if (capacity <= 65)
    {
        red = 200;
        green = 160;
    }
    // sets to orange
    else if (capacity <= 90)
    {
        red = 255;
        green = 90;
    }
    // sets to red
    else
    {
        red = 255;
        green = 0;
    }

    for (int i = 0; i < ring.numPixels(); i++)
    {
        if (i < numLEDs)
            ring.setPixelColor(i, ring.Color(red, green, 0));
        else
            ring.setPixelColor(i, 0);
    }
}

void loop()
{
    unsigned long currentTime = millis();
    if (currentTime - previousReadTime >= READ_INTERVAL)
    {
        previousReadTime = currentTime;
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
    }
    if (currentTime - openStartTime >= OPEN_DURATION && lidOpen)
    {
        servo.write(0);
        lidOpen = false;
        Serial.println("lid closed");
    }
    int capacity = getCapacity();
    updateLEDRing(capacity);

    Serial.print("Trash Capacity: ");
    Serial.print(capacity);
    Serial.println("%");

    delay(500);
}
