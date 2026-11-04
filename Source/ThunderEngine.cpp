// Compile the unmodified upstream DSP through a minimal host adapter.
#include "ThunderEngine.h"
#define __Thunder_H
#define Thunder ThunderEngine
#define VstInt32 int
#include "../third_party/airwindows/ThunderProc.cpp"
#undef VstInt32
#undef Thunder
#undef __Thunder_H
