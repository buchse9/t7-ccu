#pragma once
// Event log: Serial + ring of the last 40 events in RTC memory (survives crash resets, not power loss).
#include <Arduino.h>

void   logBegin();                 // call once early in setup()
void   logLine(const String& s);   // print and remember
String logJson();                  // last events as JSON array (oldest first)
String logResetReason();           // reason of the last reset, e.g. "power-on", "panic"
