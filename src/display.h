#pragma once
// M5Stack StickS3 user interface: display (135×240 portrait), buttons A/B, battery.
//
//   header       page title, page dots, battery; below a stripe in the status colour
//   3 rows       motorcycle (CCU), TFT (music screen = keys available), WiFi – each with a traffic dot
//   page         System · Motorcycle · Handlebar keys
//   footer       symbols of the physical buttons: power · A (next page) · B (mark)
#include <Arduino.h>

enum UiEvent : uint8_t { UI_NONE, UI_MARK };

void    displayBegin();
bool    displayButtonAHeld();   // raw state of button A (held at power-on = setup hotspot)
UiEvent displayLoop();          // draw + read buttons; call from loop()
void    displayApply();         // apply brightness/rotation/timeout from settings
void    displayMessage(const String& s);  // short overlay message (wakes the display)
// Render a page (-1 = current) off-screen and stream it row by row as RGB888.
// anon = placeholders for WiFi name, IP and device password, sim = simulated motorcycle data (for documentation).
bool    displaySnapshot(int page, bool anon, bool sim, void (*sink)(const uint8_t* rgb, size_t len, void* ctx), void* ctx);
int     displayWidth();
int     displayHeight();

int  batteryLevel();            // smoothed, %
int  batteryMillivolt();
bool batteryCharging();
