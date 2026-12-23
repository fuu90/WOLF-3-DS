// Circle Pad Pro for the Old 3DS (cpp_pad.cpp)
#pragma once
#include <3ds.h>

extern bool cppConnected;
extern int  cppStickX;          // like the C-Stick
extern u32  cppKeys;            // KEY_ZL, KEY_ZR, KEY_R

void CppPoll (void);            // call every frame; never waits

// the 3DS buttons together with the ones on the Circle Pad Pro
static inline u32 PadHeld (void) { return hidKeysHeld () | cppKeys; }
