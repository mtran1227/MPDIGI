#include <Arduino.h>
#include <Wire.h>

// MPDIGI Pro Mini control firmware
// I2C slave interface for the ESP32-CAM.
// NOTE: Verify the five control pin definitions against the final physical wiring.

#define PRO_MINI_ADDRESS 0x21

#define SHUTTER_PIN       4
#define MODE_PIN          5
#define ENCODER_CLK_PIN   2
#define ENCODER_DT_PIN    3
#define ENCODER_SW_PIN    6

// Event bits - must match the ESP32-CAM firmware.
#define SHUTTER_EVENT   0x01
#define MODE_EVENT      0x02
#define ENCODER_LEFT    0x04
#define ENCODER_RIGHT   0x08
#define SELECT_EVENT    0x10
#define TRANSFER_EVENT  0x20

volatile uint8_t pendingEvents = 0;

const unsigned long DEBOUNCE_TIME = 40;
const unsigned long LONG_PRESS_TIME = 1200;

bool lastShutterState = HIGH;
bool lastSelectState = HIGH;
bool lastModeState = HIGH;
int lastEncoderCLK = HIGH;

unsigned long lastShutterTime = 0;
unsigned long lastSelectTime = 0;
unsigned long modePressStart = 0;
unsigned long lastEncoderTime = 0;

bool modeLongPressSent = false;

void onI2CRequest()
{
  uint8_t events;

  noInterrupts();
  events = pendingEvents;
  pendingEvents = 0;
  interrupts();

  Wire.write(events);
}

void setEvent(uint8_t event)
{
  noInterrupts();
  pendingEvents |= event;
  interrupts();
}

void checkShutter()
{
  bool state = digitalRead(SHUTTER_PIN);

  if (lastShutterState == HIGH && state == LOW)
  {
    unsigned long now = millis();

    if (now - lastShutterTime > DEBOUNCE_TIME)
    {
      setEvent(SHUTTER_EVENT);
      lastShutterTime = now;
    }
  }

  lastShutterState = state;
}

void checkModeButton()
{
  bool state = digitalRead(MODE_PIN);
  unsigned long now = millis();

  // Button pressed.
  if (lastModeState == HIGH && state == LOW)
  {
    modePressStart = now;
    modeLongPressSent = false;
  }

  // Long hold: Camera/Music -> Wi-Fi transfer.
  if (state == LOW && !modeLongPressSent)
  {
    if (now - modePressStart >= LONG_PRESS_TIME)
    {
      setEvent(TRANSFER_EVENT);
      modeLongPressSent = true;
    }
  }

  // Release after a short press: Camera <-> Music.
  if (lastModeState == LOW && state == HIGH)
  {
    unsigned long pressTime = now - modePressStart;

    if (!modeLongPressSent && pressTime >= DEBOUNCE_TIME)
    {
      setEvent(MODE_EVENT);
    }
  }

  lastModeState = state;
}

void checkSelectButton()
{
  bool state = digitalRead(ENCODER_SW_PIN);

  if (lastSelectState == HIGH && state == LOW)
  {
    unsigned long now = millis();

    if (now - lastSelectTime > DEBOUNCE_TIME)
    {
      setEvent(SELECT_EVENT);
      lastSelectTime = now;
    }
  }

  lastSelectState = state;
}

void checkEncoder()
{
  int clk = digitalRead(ENCODER_CLK_PIN);

  if (lastEncoderCLK == HIGH && clk == LOW)
  {
    unsigned long now = millis();

    if (now - lastEncoderTime > 3)
    {
      int dt = digitalRead(ENCODER_DT_PIN);

      if (dt != clk)
        setEvent(ENCODER_RIGHT);
      else
        setEvent(ENCODER_LEFT);

      lastEncoderTime = now;
    }
  }

  lastEncoderCLK = clk;
}

void setup()
{
  pinMode(SHUTTER_PIN, INPUT_PULLUP);
  pinMode(MODE_PIN, INPUT_PULLUP);
  pinMode(ENCODER_SW_PIN, INPUT_PULLUP);

  pinMode(ENCODER_CLK_PIN, INPUT_PULLUP);
  pinMode(ENCODER_DT_PIN, INPUT_PULLUP);

  lastEncoderCLK = digitalRead(ENCODER_CLK_PIN);

  Wire.begin(PRO_MINI_ADDRESS);
  Wire.onRequest(onI2CRequest);
}

void loop()
{
  checkShutter();
  checkModeButton();
  checkSelectButton();
  checkEncoder();

  delay(1);
}
