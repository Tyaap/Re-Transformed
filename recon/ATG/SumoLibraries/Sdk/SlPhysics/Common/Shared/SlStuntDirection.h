#pragma once

// The direction of a stunt: Racer::HandleInputStunt, RacerStunt::m_direction, SlBarrelRollRamp::m_type.
// Variables holding one stay int, as in the Wii U symbols (Racer::HandleInputStunt(int)). Known: the values
// (the stunt controls BehaviourHuman reads; SlBarrelRoll rolls for left / right, flips for forward / back).
// Guessed: the type and enumerator names.
enum eStuntDirection
{
    eStuntDirection_None = -1,
    eStuntDirection_Left = 0,
    eStuntDirection_Right = 1,
    eStuntDirection_Forward = 2,
    eStuntDirection_Back = 3
};
