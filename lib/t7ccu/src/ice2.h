#pragma once
// ICE2 frames as used by Yamaha Y-Connect over the CCU's Nordic UART service:
//   [start][count]{[id hi][id lo][len][data]}…[counter][checksum = 256 − sum]
#include <Arduino.h>

// Validate a frame and decode it into `veh`. Returns the message id (start byte) or -1 on error.
int ice2Decode(const uint8_t* b, size_t n);

// Frame with a single local
size_t ice2Build(uint8_t start, uint16_t localId, const uint8_t* data, uint8_t len, uint8_t counter, uint8_t* out);
// Frame with several locals: begin, add …, end
size_t ice2Begin(uint8_t start, uint8_t nLocals, uint8_t* out);
size_t ice2Add(uint8_t* out, size_t pos, uint16_t localId, const uint8_t* data, uint8_t len);
size_t ice2End(uint8_t* out, size_t pos, uint8_t counter);
