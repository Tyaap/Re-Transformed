#pragma once
// Hand-written. The Wwise state groups and states of the game (AudioGameSyncs::GetGameState:
// the index of AudioGameSyncs::GameStates, the Wwise IDs of these names). Groups: Ambience2D (0) with
// 1-4, Interactive_Music (5) with 6-13, MixStates (14) with 15-24, FE_Music (25) with 26-35.
// GameAudioManager::SetMusicState / SetMixingState / ChangeLevelAmbience take a state of their group.
// Known: the values and names (the Wwise strings).
enum AudioStates
{
	AudioState_Ambience2D = 0,
	AudioState_Exterior_1 = 1,
	AudioState_Exterior_2 = 2,
	AudioState_Exterior_3 = 3,
	AudioState_Interior = 4,
	AudioState_Interactive_Music = 5,
	AudioState_ALLSTAR = 6,
	AudioState_Boat = 7,
	AudioState_Car = 8,
	AudioState_Intro = 9,
	AudioState_Outro = 10,
	AudioState_Plane = 11,
	AudioState_Basic_Looping = 12,
	AudioState_AllStarMusic_Character = 13,
	AudioState_MixStates = 14,
	AudioState_Boost = 15,
	AudioState_Frontend = 16,
	AudioState_Mission = 17,
	AudioState_Normal_DEFAULT = 18,
	AudioState_Paused = 19,
	AudioState_PostRace = 20,
	AudioState_PreRace_Intro = 21,
	AudioState_SplitScreen = 22,
	AudioState_All_Star = 23,
	AudioState_LOADING = 24,
	AudioState_FE_Music = 25,
	AudioState_GP_Battle_Online = 26,
	AudioState_MainMenu = 27,
	AudioState_Options = 28,
	AudioState_TitleScreen = 29,
	AudioState_WorldTour = 30,
	AudioState_Pause = 31,
	AudioState_Loading = 32,
	AudioState_Results = 33,
	AudioState_Credits = 34,
	AudioState_FruitMachine = 35,
};
