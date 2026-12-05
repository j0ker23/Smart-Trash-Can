#include <Arduino.h>
#include <ESP32Servo.h>
#include <Adafruit_NeoPixel.h>

// Initializing ultrasonic sensor ids
#define FRONT_TRIG 22
#define FRONT_ECHO 23

#define INNER_TRIG 26
#define INNER_ECHO 27

// Initializing LED and Servo ids
#define NEOPIXEL_PIN 25
#define SERVO 13

#define OPEN_THRESHOLD 25

// Angles that servo lifts trash can up to, can change when testing
#define LID_CLOSED_ANGLE 0
#define LID_OPEN_ANGLE 90

// Number of near readings required to open trash can
#define REQUIRED_HITS 2

bool lidOpen = false;
unsigned long previousReadTime = 0;
unsigned long openStartTime = 0;
unsigned long previousCapacityTime = 0;
int closeHits = 0;
float smoothedCapacity = -1;


const unsigned long READ_INTERVAL = 100;
const unsigned long OPEN_DURATION = 3000;
const unsigned long CAPACITY_INTERVAL = 500;

const float EMPTY_DISTANCE = 12.40f;
const float FULL_DISTANCE = 3.0f;

Adafruit_NeoPixel ring = Adafruit_NeoPixel(16, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800); // 16 LEDs

Servo servo;

void setup()
{
    Serial.begin(115200);
    // skip inner sensor for now
    if (INNER_TRIG >= 0 && INNER_ECHO >= 0)
    {
        pinMode(INNER_TRIG, OUTPUT);
        pinMode(INNER_ECHO, INPUT);
        digitalWrite(INNER_TRIG, LOW);
    }

    pinMode(FRONT_TRIG, OUTPUT);
    pinMode(FRONT_ECHO, INPUT);

    servo.write(LID_CLOSED_ANGLE);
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
    if (INNER_TRIG < 0 || INNER_ECHO < 0)
        return -1;

    float distance = readDistance(INNER_TRIG, INNER_ECHO);
    Serial.print("Inner distance: ");
    Serial.print(distance);
    Serial.println(" cm");

    if (distance < 0)
        return -1;

    float percentage = (EMPTY_DISTANCE - distance) / (EMPTY_DISTANCE - FULL_DISTANCE) * 100.0f;

    percentage = constrain(percentage, 0.0f, 100.0f);

    return static_cast<int>(lroundf(percentage));;
}

void updateLEDRing(float capacity)
{
    int numLEDs = round((capacity / 100.0f) * ring.numPixels());
    if (numLEDs < 1)
        numLEDs = 1;
    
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

    ring.show();
}

void updateLid(unsigned long currentTime)
// reads front sensor every 100 ms
// counts number of close readings then opens lid, turn LEDs off, and restarts timer while something is still close to the lid
// closes lid after 3 seconds of not sensing anything close
{
    if (currentTime - previousReadTime >= READ_INTERVAL)
    {
        previousReadTime = currentTime;
        float distance = readDistance(FRONT_TRIG, FRONT_ECHO);
        if (distance > 0 && distance < OPEN_THRESHOLD)
        {
            if (closeHits < REQUIRED_HITS)
                closeHits++;
        }
        else
        {
            closeHits = 0;
        }

        if (closeHits >= REQUIRED_HITS)
        {
            if (!lidOpen)
            {
                servo.write(LID_OPEN_ANGLE);
                lidOpen = true;
                ring.clear();
                ring.show();
                Serial.println("lid opened");
            }

            openStartTime = currentTime; // stay open while someone is there
        }
    }

    if (lidOpen && currentTime - openStartTime >= OPEN_DURATION)
    {
        servo.write(LID_CLOSED_ANGLE);
        lidOpen = false;
        previousCapacityTime = currentTime;
        Serial.println("lid closed");
    }
}

void updateCapacity(unsigned long currentTime)
// does nothing if lid is open or if it is less than half a second since it is last checked/lid is closing
//  calls getCapacity which checks the capacity and converts it to distance
//  if the reading is invalid, it stops there
//  else, it updates LED ring and prints out the percentage of capacity filled
{
    // sensor is not read while the lid is open
    if (lidOpen || currentTime - previousCapacityTime < CAPACITY_INTERVAL)
        return;

    previousCapacityTime = currentTime;
    int capacity = getCapacity();

    if (capacity < 0)
        return; // no valid reading, keep the last LED state

    if (smoothedCapacity < 0)
        smoothedCapacity = capacity;
    else
        smoothedCapacity = 0.7f * smoothedCapacity + 0.3f * capacity;


    updateLEDRing(capacity);

    Serial.print("Trash Capacity: ");
    Serial.print(smoothedCapacity, 0);
    Serial.println("%");
}

void loop()
{
    unsigned long currentTime = millis();
    updateLid(currentTime);
    updateCapacity(currentTime);
}
