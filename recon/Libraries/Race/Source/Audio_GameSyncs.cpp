// Each function maps a game-side enum value to a Wwise id (the callers pass the results
// straight to SlAudio_Wwise::SetState / SetSwitch / SetRTPCValue / ResolveDialogueEvent, which
// take unsigned int ids), returning 0 for an index past the end of the table.
//
// The four tables are this file's statics GameSyncs, GameStates, Dialogue and uRTCPS (the original's
// names), each id worked out from its Wwise name at start-up.
//
// The k*Count constants and the parameter names are descriptive.
#include "SlMemory/Common/SlMemory.h"
#include "AudioGameSyncs.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"

namespace
{
	const int kGameSyncCount = 0x4B;
	const int kGameStateCount = 0x24;
	const int kDialogueArgCount = 0x53;
	const int kRTCPCount = 0x3A;
}

static unsigned int GameSyncs[75] =
{
	SlAudio_Wwise::GetIDFromString("AOE_Surfaces"),
	SlAudio_Wwise::GetIDFromString("Air"),
	SlAudio_Wwise::GetIDFromString("Land"),
	SlAudio_Wwise::GetIDFromString("Liquid"),
	SlAudio_Wwise::GetIDFromString("Boost_Level"),
	SlAudio_Wwise::GetIDFromString("level_1"),
	SlAudio_Wwise::GetIDFromString("level_2"),
	SlAudio_Wwise::GetIDFromString("level_3"),
	SlAudio_Wwise::GetIDFromString("Charge_Attack_Charge_Level"),
	SlAudio_Wwise::GetIDFromString("Level_2"),
	SlAudio_Wwise::GetIDFromString("Level_1"),
	SlAudio_Wwise::GetIDFromString("Level_3"),
	SlAudio_Wwise::GetIDFromString("Force"),
	SlAudio_Wwise::GetIDFromString("Hard"),
	SlAudio_Wwise::GetIDFromString("Medium"),
	SlAudio_Wwise::GetIDFromString("Soft"),
	SlAudio_Wwise::GetIDFromString("Liquid_Type"),
	SlAudio_Wwise::GetIDFromString("Chili_and_Chilli"),
	SlAudio_Wwise::GetIDFromString("Lava"),
	SlAudio_Wwise::GetIDFromString("Slime"),
	SlAudio_Wwise::GetIDFromString("Water"),
	SlAudio_Wwise::GetIDFromString("Material"),
	SlAudio_Wwise::GetIDFromString("Cobbles"),
	SlAudio_Wwise::GetIDFromString("Concrete"),
	SlAudio_Wwise::GetIDFromString("Deep_Grass"),
	SlAudio_Wwise::GetIDFromString("Dirt"),
	SlAudio_Wwise::GetIDFromString("DirtGravel"),
	SlAudio_Wwise::GetIDFromString("Glass"),
	SlAudio_Wwise::GetIDFromString("Grass"),
	SlAudio_Wwise::GetIDFromString("Ice"),
	SlAudio_Wwise::GetIDFromString("Metal"),
	SlAudio_Wwise::GetIDFromString("Metal_Grating"),
	SlAudio_Wwise::GetIDFromString("Mud"),
	SlAudio_Wwise::GetIDFromString("Rock"),
	SlAudio_Wwise::GetIDFromString("Seabed"),
	SlAudio_Wwise::GetIDFromString("Slate"),
	SlAudio_Wwise::GetIDFromString("Snow"),
	SlAudio_Wwise::GetIDFromString("SpaceRoad"),
	SlAudio_Wwise::GetIDFromString("Stairs"),
	SlAudio_Wwise::GetIDFromString("Tarmac"),
	SlAudio_Wwise::GetIDFromString("Wood"),
	SlAudio_Wwise::GetIDFromString("Mine_Surface"),
	SlAudio_Wwise::GetIDFromString("land"),
	SlAudio_Wwise::GetIDFromString("sea"),
	SlAudio_Wwise::GetIDFromString("air"),
	SlAudio_Wwise::GetIDFromString("ScreenClean"),
	SlAudio_Wwise::GetIDFromString("Fast"),
	SlAudio_Wwise::GetIDFromString("Med"),
	SlAudio_Wwise::GetIDFromString("Slow"),
	SlAudio_Wwise::GetIDFromString("Swoosh_Side_Overhang_Size"),
	SlAudio_Wwise::GetIDFromString("Big"),
	SlAudio_Wwise::GetIDFromString("Med"),
	SlAudio_Wwise::GetIDFromString("Small"),
	SlAudio_Wwise::GetIDFromString("Swoosh_Tunnels"),
	SlAudio_Wwise::GetIDFromString("Enter"),
	SlAudio_Wwise::GetIDFromString("Exit"),
	SlAudio_Wwise::GetIDFromString("TRANSFORMS"),
	SlAudio_Wwise::GetIDFromString("Air2Land"),
	SlAudio_Wwise::GetIDFromString("Air2Water"),
	SlAudio_Wwise::GetIDFromString("Land2Air"),
	SlAudio_Wwise::GetIDFromString("Land2Water"),
	SlAudio_Wwise::GetIDFromString("Water2Air"),
	SlAudio_Wwise::GetIDFromString("Water2Land"),
	SlAudio_Wwise::GetIDFromString("Vehicle_Mode"),
	SlAudio_Wwise::GetIDFromString("Boat"),
	SlAudio_Wwise::GetIDFromString("Car"),
	SlAudio_Wwise::GetIDFromString("Plane"),
	SlAudio_Wwise::GetIDFromString("WaterImpacts"),
	SlAudio_Wwise::GetIDFromString("BigSplash"),
	SlAudio_Wwise::GetIDFromString("MediumSplash"),
	SlAudio_Wwise::GetIDFromString("SmallSplash"),
	SlAudio_Wwise::GetIDFromString("WaterSurfaceTypes"),
	SlAudio_Wwise::GetIDFromString("CalmWater"),
	SlAudio_Wwise::GetIDFromString("Rapids"),
	SlAudio_Wwise::GetIDFromString("Underwater")
};      // 0x00BD0FF8
static unsigned int GameStates[36] =
{
	SlAudio_Wwise::GetIDFromString("Ambience2D"),
	SlAudio_Wwise::GetIDFromString("Exterior_1"),
	SlAudio_Wwise::GetIDFromString("Exterior_2"),
	SlAudio_Wwise::GetIDFromString("Exterior_3"),
	SlAudio_Wwise::GetIDFromString("Interior"),
	SlAudio_Wwise::GetIDFromString("Interactive_Music"),
	SlAudio_Wwise::GetIDFromString("ALLSTAR"),
	SlAudio_Wwise::GetIDFromString("Boat"),
	SlAudio_Wwise::GetIDFromString("Car"),
	SlAudio_Wwise::GetIDFromString("Intro"),
	SlAudio_Wwise::GetIDFromString("Outro"),
	SlAudio_Wwise::GetIDFromString("Plane"),
	SlAudio_Wwise::GetIDFromString("Basic_Looping"),
	SlAudio_Wwise::GetIDFromString("AllStarMusic_Character"),
	SlAudio_Wwise::GetIDFromString("MixStates"),
	SlAudio_Wwise::GetIDFromString("Boost"),
	SlAudio_Wwise::GetIDFromString("Frontend"),
	SlAudio_Wwise::GetIDFromString("Mission"),
	SlAudio_Wwise::GetIDFromString("Normal_DEFAULT"),
	SlAudio_Wwise::GetIDFromString("Paused"),
	SlAudio_Wwise::GetIDFromString("PostRace"),
	SlAudio_Wwise::GetIDFromString("PreRace_Intro"),
	SlAudio_Wwise::GetIDFromString("SplitScreen"),
	SlAudio_Wwise::GetIDFromString("All_Star"),
	SlAudio_Wwise::GetIDFromString("LOADING"),
	SlAudio_Wwise::GetIDFromString("FE_Music"),
	SlAudio_Wwise::GetIDFromString("GP_Battle_Online"),
	SlAudio_Wwise::GetIDFromString("MainMenu"),
	SlAudio_Wwise::GetIDFromString("Options"),
	SlAudio_Wwise::GetIDFromString("TitleScreen"),
	SlAudio_Wwise::GetIDFromString("WorldTour"),
	SlAudio_Wwise::GetIDFromString("Pause"),
	SlAudio_Wwise::GetIDFromString("Loading"),
	SlAudio_Wwise::GetIDFromString("Results"),
	SlAudio_Wwise::GetIDFromString("Credits"),
	SlAudio_Wwise::GetIDFromString("FruitMachine")
};      // 0x00BD1128
static unsigned int Dialogue[83] =
{
	SlAudio_Wwise::GetIDFromString("AN_Attract"),
	SlAudio_Wwise::GetIDFromString("Attract"),
	SlAudio_Wwise::GetIDFromString("Boat"),
	SlAudio_Wwise::GetIDFromString("Car"),
	SlAudio_Wwise::GetIDFromString("Enter"),
	SlAudio_Wwise::GetIDFromString("Plane"),
	SlAudio_Wwise::GetIDFromString("AN_Fe_Char_Select"),
	SlAudio_Wwise::GetIDFromString("Char_Amigo"),
	SlAudio_Wwise::GetIDFromString("Char_Amy"),
	SlAudio_Wwise::GetIDFromString("Char_BDJoe"),
	SlAudio_Wwise::GetIDFromString("Char_Beat"),
	SlAudio_Wwise::GetIDFromString("Char_Eggman"),
	SlAudio_Wwise::GetIDFromString("Char_Gilius"),
	SlAudio_Wwise::GetIDFromString("Char_Knuckles"),
	SlAudio_Wwise::GetIDFromString("Char_Select"),
	SlAudio_Wwise::GetIDFromString("Char_Sonic"),
	SlAudio_Wwise::GetIDFromString("Char_Tails"),
	SlAudio_Wwise::GetIDFromString("Char_Vyse"),
	SlAudio_Wwise::GetIDFromString("Char_AiAi"),
	SlAudio_Wwise::GetIDFromString("Char_JoeM"),
	SlAudio_Wwise::GetIDFromString("Char_Shadow"),
	SlAudio_Wwise::GetIDFromString("AN_FE_Main"),
	SlAudio_Wwise::GetIDFromString("FE_Title"),
	SlAudio_Wwise::GetIDFromString("Lets_Race"),
	SlAudio_Wwise::GetIDFromString("AN_fe_mp_modes"),
	SlAudio_Wwise::GetIDFromString("MP_ModeName"),
	SlAudio_Wwise::GetIDFromString("Player_Joined"),
	SlAudio_Wwise::GetIDFromString("Seconds_1"),
	SlAudio_Wwise::GetIDFromString("Seconds_2"),
	SlAudio_Wwise::GetIDFromString("Seconds_3"),
	SlAudio_Wwise::GetIDFromString("Seconds_4"),
	SlAudio_Wwise::GetIDFromString("Seconds_5"),
	SlAudio_Wwise::GetIDFromString("Seconds_10"),
	SlAudio_Wwise::GetIDFromString("Track_Vote"),
	SlAudio_Wwise::GetIDFromString("Waiting_For_Players"),
	SlAudio_Wwise::GetIDFromString("AN_Game_Mode"),
	SlAudio_Wwise::GetIDFromString("Multiplayer"),
	SlAudio_Wwise::GetIDFromString("Select_Difficulty"),
	SlAudio_Wwise::GetIDFromString("Select_Track"),
	SlAudio_Wwise::GetIDFromString("Singleplayer"),
	SlAudio_Wwise::GetIDFromString("AN_GenRace"),
	SlAudio_Wwise::GetIDFromString("Count_1"),
	SlAudio_Wwise::GetIDFromString("Count_2"),
	SlAudio_Wwise::GetIDFromString("Count_3"),
	SlAudio_Wwise::GetIDFromString("Count_Go"),
	SlAudio_Wwise::GetIDFromString("End_Race"),
	SlAudio_Wwise::GetIDFromString("Lap_2"),
	SlAudio_Wwise::GetIDFromString("Lap_3"),
	SlAudio_Wwise::GetIDFromString("Race_Results"),
	SlAudio_Wwise::GetIDFromString("AN_HUDVO_NEW"),
	SlAudio_Wwise::GetIDFromString("Super_Pickup"),
	SlAudio_Wwise::GetIDFromString("WeaponCaught"),
	SlAudio_Wwise::GetIDFromString("AN_Scoring"),
	SlAudio_Wwise::GetIDFromString("Gen_Encourage"),
	SlAudio_Wwise::GetIDFromString("Level_2_Scoring_Move"),
	SlAudio_Wwise::GetIDFromString("Level_3_Scoring_Move"),
	SlAudio_Wwise::GetIDFromString("AN_WepBarks"),
	SlAudio_Wwise::GetIDFromString("wep_1stplace"),
	SlAudio_Wwise::GetIDFromString("wep_boost"),
	SlAudio_Wwise::GetIDFromString("wep_charge"),
	SlAudio_Wwise::GetIDFromString("wep_homing"),
	SlAudio_Wwise::GetIDFromString("wep_ice"),
	SlAudio_Wwise::GetIDFromString("wep_mine"),
	SlAudio_Wwise::GetIDFromString("wep_shield"),
	SlAudio_Wwise::GetIDFromString("wep_warp"),
	SlAudio_Wwise::GetIDFromString("wep_tnt"),
	SlAudio_Wwise::GetIDFromString("Bark_Type"),
	SlAudio_Wwise::GetIDFromString("Overtake"),
	SlAudio_Wwise::GetIDFromString("Race_Lose"),
	SlAudio_Wwise::GetIDFromString("Race_Win"),
	SlAudio_Wwise::GetIDFromString("React_Negative"),
	SlAudio_Wwise::GetIDFromString("React_Postitive"),
	SlAudio_Wwise::GetIDFromString("Taunt"),
	SlAudio_Wwise::GetIDFromString("Car"),
	SlAudio_Wwise::GetIDFromString("Boat"),
	SlAudio_Wwise::GetIDFromString("Plane"),
	SlAudio_Wwise::GetIDFromString("AN_Fe_Track_Select"),
	SlAudio_Wwise::GetIDFromString("Track_GoldenAxe"),
	SlAudio_Wwise::GetIDFromString("Track_JSR"),
	SlAudio_Wwise::GetIDFromString("Track_Monkeyball"),
	SlAudio_Wwise::GetIDFromString("Track_Panzer"),
	SlAudio_Wwise::GetIDFromString("Female"),
	SlAudio_Wwise::GetIDFromString("Male")
};      // 0x00BD11B8
static unsigned int uRTCPS[58] =
{
	SlAudio_Wwise::GetIDFromString("CarEngineRPM"),
	SlAudio_Wwise::GetIDFromString("CarEngineLoad"),
	SlAudio_Wwise::GetIDFromString("RoadSkidTractionLoss"),
	SlAudio_Wwise::GetIDFromString("RoadSkidLockAmount"),
	SlAudio_Wwise::GetIDFromString("WaterDriftAmount"),
	SlAudio_Wwise::GetIDFromString("BoatEngineRPM"),
	SlAudio_Wwise::GetIDFromString("BoatEngineLoad"),
	SlAudio_Wwise::GetIDFromString("VehicleSpeed"),
	SlAudio_Wwise::GetIDFromString("PlaneTailsEngineLoad"),
	SlAudio_Wwise::GetIDFromString("PlaneTailsEngineRPM"),
	SlAudio_Wwise::GetIDFromString("PlaneJetEngineLoad"),
	SlAudio_Wwise::GetIDFromString("PlaneJetEngineRPM"),
	SlAudio_Wwise::GetIDFromString("PlaneThrustEngineRPM"),
	SlAudio_Wwise::GetIDFromString("PlaneThrustEngineLoad"),
	SlAudio_Wwise::GetIDFromString("PlaneSpeederEngineLoad"),
	SlAudio_Wwise::GetIDFromString("PlaneSpeederEngineRPM"),
	SlAudio_Wwise::GetIDFromString("Axis_X_Rotation_Speed"),
	SlAudio_Wwise::GetIDFromString("Axis_Y_Rotation_Speed"),
	SlAudio_Wwise::GetIDFromString("Axis_Z_Rotation_Speed"),
	SlAudio_Wwise::GetIDFromString("ScrapeVolume"),
	SlAudio_Wwise::GetIDFromString("WaveHeight"),
	SlAudio_Wwise::GetIDFromString("WaveVolume"),
	SlAudio_Wwise::GetIDFromString("Doppler"),
	SlAudio_Wwise::GetIDFromString("AirTime"),
	SlAudio_Wwise::GetIDFromString("ScreenSplatterClean"),
	SlAudio_Wwise::GetIDFromString("Air_FREEFALL_Tag"),
	SlAudio_Wwise::GetIDFromString("Air_RPM_Tag"),
	SlAudio_Wwise::GetIDFromString("Air_Fear_TAG"),
	SlAudio_Wwise::GetIDFromString("Charge_Attack_Charge_Level"),
	SlAudio_Wwise::GetIDFromString("Air_Pressure_Change"),
	SlAudio_Wwise::GetIDFromString("Swoosh_Pan"),
	SlAudio_Wwise::GetIDFromString("Swoosh_Speed"),
	SlAudio_Wwise::GetIDFromString("Character_Voice_Volume"),
	SlAudio_Wwise::GetIDFromString("Frontend_SFX_Volume"),
	SlAudio_Wwise::GetIDFromString("Global_Ambience_Volume"),
	SlAudio_Wwise::GetIDFromString("Local_Ambience_Volume"),
	SlAudio_Wwise::GetIDFromString("Music_Volume"),
	SlAudio_Wwise::GetIDFromString("Surfaces_Volume"),
	SlAudio_Wwise::GetIDFromString("TrackFurniture_Volume"),
	SlAudio_Wwise::GetIDFromString("Vehicle_Volume"),
	SlAudio_Wwise::GetIDFromString("Weapons_Volume"),
	SlAudio_Wwise::GetIDFromString("SS_Air_Fear"),
	SlAudio_Wwise::GetIDFromString("SS_Air_Freefall"),
	SlAudio_Wwise::GetIDFromString("SS_Air_Size"),
	SlAudio_Wwise::GetIDFromString("SS_Air_RPM"),
	SlAudio_Wwise::GetIDFromString("SS_Air_Turbulence"),
	SlAudio_Wwise::GetIDFromString("zMix_VoiceVolume"),
	SlAudio_Wwise::GetIDFromString("zMix_Transform"),
	SlAudio_Wwise::GetIDFromString("zMix_Explosions"),
	SlAudio_Wwise::GetIDFromString("zMix_SetPieces"),
	SlAudio_Wwise::GetIDFromString("zMix_wepFireExpire"),
	SlAudio_Wwise::GetIDFromString("zMix_wepflight_duck_surfaces_Engines"),
	SlAudio_Wwise::GetIDFromString("zMix_HUD"),
	SlAudio_Wwise::GetIDFromString("zMix_HUD_SuperMusicDuck"),
	SlAudio_Wwise::GetIDFromString("zMix_HoverFan_Chopper"),
	SlAudio_Wwise::GetIDFromString("zMix_Audience"),
	SlAudio_Wwise::GetIDFromString("MonkeyBallRollSpeed"),
	SlAudio_Wwise::GetIDFromString("Trigger_Position_Gamepad")
};      // 0x00BD1308

unsigned int AudioGameSyncs::GetGameSync(int gameSync)
{
	if (gameSync >= kGameSyncCount)
	{
		return 0;
	}
	return GameSyncs[gameSync];
}

unsigned int AudioGameSyncs::GetGameState(int gameState)
{
	if (gameState >= kGameStateCount)
	{
		return 0;
	}
	return GameStates[gameState];
}

unsigned int AudioGameSyncs::GetDialogueArg(int dialogueArg)
{
	if (dialogueArg >= kDialogueArgCount)
	{
		return 0;
	}
	return Dialogue[dialogueArg];
}

unsigned int AudioGameSyncs::GetRTCP(int rtcp)
{
	if (rtcp >= kRTCPCount)
	{
		return 0;
	}
	return uRTCPS[rtcp];
}
