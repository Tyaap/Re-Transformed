#pragma once

// The difficulty (speed) class of a race: C, B, A and All-Star (needs g_ASNProfile->m_allStarClass).
// Known: the classes and their values (the HIGHLIGHT_GP_CCLASS .. HIGHLIGHT_GP_ASCLASS strings, the announcer
// shouts Difficulty_C / B / A / Sclass, WTEventInfo m_targetScoreC / B / A / AS). Guessed: the type name and
// the kClass_ spelling of C / B / A. Variables holding a class stay unsigned int, as in the Wii U symbols
// (PauseHandler::SetDifficulty(unsigned int, bool), Network_SetDifficulty(unsigned int)).
enum eDifficultyClass
{
    kClass_C = 0,
    kClass_B = 1,
    kClass_A = 2,
    kClass_AllStar = 3
};
