#pragma once
// Not in the original: HUD markers drawn at the display frame's time (the uncapped frame rate work).
//
// The HUD sets the screen positions of markers that follow things in the world once a 60 Hz tick, from the tick's
// camera and racers, while the cars and the camera are drawn at each display frame's time. (In the draw group,
// SeTickRate::g_hudPerFrame, the HUD updates at each display frame, and the name tags and nav arrows are placed by the
// frame's camera and cars; markers still set from the 60 Hz services' messages are tracked as before.) A
// marker the HUD code hands to SumoToolFrame_Track (by its object's hash, after it has set the position) is drawn
// moved along its screen velocity between its last two ticks by how far the frame is from the tick
// (SeTickRate::g_frameOffset); a jump between two ticks (a new target, the view's edge) moves nothing. Markers that
// turn or grow (the lock-on ring, the incoming weapon arrows) can have their rotation and scale follow the same way.
// The states are put back after the HUD is drawn.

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

// A menu's slide of an object from where it is to a target over length seconds (one at a time), in the draw group: each
// display frame places the object by the slide's time at that frame. The menu starts it, then gives the slide's time
// (seconds from its start) at each of its updates, which places the object for that tick; a slide not given its time in
// the newest tick stands still. EndSlide puts the object on the target.
void SumoToolFrame_StartSlide(unsigned int hash, float targetX, float targetY, float length);
void SumoToolFrame_Slide(float elapsed);
void SumoToolFrame_EndSlide();

// SetObjectKeyframeByHash for a bar or a reel that a menu moves by hand at its updates (t from 0 to 1 between the key
// frames), in the draw group: each display frame holds the object between its last two updates' places. A change of over
// a quarter of the way in an update (a bar that starts again) is a jump.
void SumoToolFrame_HoldBetween(unsigned int hash, unsigned int from, unsigned int to, float t);

// the frame the HUD code has just held the object at this tick (SetObjectKeyframeByHash, a bar or a marker set from a
// value), and the frames of the objects in it, follow the frame's time
void SumoToolFrame_TrackHeld(unsigned int hash);

// around a draw of SumoTool scenes or render lists (the HUD node's, the views' HUD lists, the front end's and the
// versus overlay's): the animations and the tracked markers shown at the frame's time, then the tick's state back.
// A draw inside another keeps the outer one's.
void SumoToolFrame_BeginDraw();
// an object deleted: not shown at the frame's time any more
class CObjectEntry;
void SumoToolAnim_Forget(const CObjectEntry* object);
void SumoToolFrame_EndDraw();

// a game's own state to show at the frame's time around the same draws (the front end's mouse cursor, put where the
// mouse is now): called with true after the frame's state is applied, with false before the tick's comes back
typedef void (*SumoToolFrame_DrawHook)(bool begin);
void SumoToolFrame_SetDrawHook(SumoToolFrame_DrawHook hook);
