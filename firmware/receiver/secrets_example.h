// secrets_example.h
// Copy this file to "secrets.h" in the same folder and put your own keys in it.
// secrets.h is listed in .gitignore, so your real keys are never uploaded to GitHub.
//
// ESP-NOW encryption (AES-128) needs two 16-byte keys:
//  - PMK (Primary Master Key): set with esp_now_set_pmk()
//  - LMK (Local Master Key):   set per peer in peer.lmk
// The sender and the receiver MUST use exactly the same PMK and LMK.

#pragma once
#include <stdint.h>

uint8_t PMK_KEY[16] = {
  0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00
};

uint8_t LMK_KEY[16] = {
  0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00
};
