#pragma once
// The maths constants (float; the double expressions use static_cast<double>(kX), which VC10 folds to the
// widened constant). Guessed: SlMathsConstants.h (no Wii U symbol names the file).

const float kPi = 3.1415927f;
const float kTwoPi = 6.2831855f;
const float kHalfPi = 1.5707964f;
const float kQuarterPi = 0.7853982f;
const float kDegreesToRadians = 0.017453292f;
const float kRadiansToDegrees = 57.29578f;
const float kMphToMetresPerSecond = 0.44707575f;
const float kMetresPerSecondToMph = 2.2367573f;

// a spherical blend's limit: nearer than this (cosine) the blend is linear
const float kSlerpLimit = 0.999f;

// revolutions per minute in a radian per second (60 / 2 pi)
const float kRadPerSecToRpm = 9.549296f;
// a minute in seconds' terms (1 / 60)
const float kPerMinute = 0.016666668f;
