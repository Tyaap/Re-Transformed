#pragma once
// Not in the original: HUD markers drawn at the display frame's time (the uncapped frame rate work).
//
// The HUD sets the screen positions of markers that follow things in the world (name tags, nav arrows) once a 60 Hz
// tick, from the tick's camera and racers, while the cars and the camera are drawn at each display frame's time. A
// marker the HUD code hands to SumoToolFrame_Track (by its object's hash, after it has set the position) is drawn
// moved along its screen velocity between its last two ticks by how far the frame is from the tick
// (SeTickRate::g_frameOffset); a jump between two ticks (a new target, the view's edge) moves nothing. Markers that
// turn or grow (the lock-on ring, the incoming weapon arrows) can have their rotation and scale follow the same way.
// The states are put back after the HUD is drawn. SART_NOHUDFRAME=1 keeps the ticks' states.

// what of the object's state follows the frame's time (only what the HUD code overrides: the rest is the object's
// animation, shown at the frame's time already)
enum SumoToolFrameParts
{
	SumoToolFrame_Position = 1,
	SumoToolFrame_Rotation = 2,
	SumoToolFrame_Scale = 4
};

// the object's state, as the HUD code has just set it this tick, follows the frame's time
void SumoToolFrame_Track(unsigned int hash, unsigned int parts = SumoToolFrame_Position);
