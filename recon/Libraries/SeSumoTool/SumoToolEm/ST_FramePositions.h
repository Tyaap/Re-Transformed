#pragma once
// Not in the original: SumoTool objects placed at each display frame (the draw group, SeTickRate::g_hudPerFrame). The
// animations and faders step there by the frame's time (EmSumoToolNode_FrameUpdate, ST_EmSumoToolNode.cpp), and the HUD
// updates there, so what they set is drawn as it is. Here is what the menus, which update at the ticks, move by hand.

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

// around a draw of SumoTool scenes or render lists (the HUD node's, the views' HUD lists, the front end's and the
// versus overlay's): the draw hook's state shown, then the tick's back. A draw inside another keeps the outer one's.
void SumoToolFrame_BeginDraw();
void SumoToolFrame_EndDraw();

// a game's own state to show at the frame's time around the same draws (the front end's mouse cursor, put where the
// mouse is now): called with true as the outermost draw begins, with false as it ends
typedef void (*SumoToolFrame_DrawHook)(bool begin);
void SumoToolFrame_SetDrawHook(SumoToolFrame_DrawHook hook);
