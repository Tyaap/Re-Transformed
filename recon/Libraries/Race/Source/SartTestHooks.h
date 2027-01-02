#pragma once
// Not in the original game: switches for automated test runs (tests\run_game_tests.ps1), read from the
// environment once. All are off unless set, and then the game behaves as the original.
//   SART_SKIPINTRO   nonzero: no logo or attract movie and no minimum load time
//   SART_INTROPRESS  "seconds,seconds,...", from the game's start: Start is pressed once at each, to skip the intro's parts as a
//                    player does
//   SART_AUTORACE    nonzero: from the title screen straight into a single race of AI cars, without the
//                    Steam pop-up, the save warning or loading or saving the profile. "cup,track" picks the
//                    race (indexes in the single race select, default 0,0).
//   SART_AUTOEVENT   with SART_AUTORACE: "pp,n" races party play event n (its mode, track and tuning; a pad 0 car with no input, the rest AI),
//                    "wt,n" World Tour event n (one car at pad 0 with no input, as the event wants a player, and
//                    the event's AI cars) instead of the single race
//   SART_EVENTLIST   a file the grand prix tracks and the party play and World Tour events are listed to when the
//                    test race starts (for tests\run_campaign.ps1)
//   SART_SEED        nonzero: the game's random numbers start from this seed (the same field and choices every
//                    run, for benchmarks) instead of the tick count
//   SART_CAR0        with SART_AUTORACE: car 0's character by name (e.g. "winter"); unset or not found, random as usual
//   SART_RACERS      with SART_AUTOEVENT: "name,name,...", the characters of cars 0, 1, ... (locked and DLC ones too; the
//                    names are in SART_EVENTLIST's list); the rest are random as usual
//   SART_AUTOMENU    nonzero: from the title screen to the main menu as SART_AUTORACE goes to its race (no Steam
//                    pop-up, save warning or profile), where the presses of SART_MENUKEYS are made, one every
//                    SART_AUTOMENU updates (1: every 90) once the menus are still for as long
//   SART_MENUKEYS    with SART_AUTOMENU: the presses, e.g. "L3 A R3 A | R2 L2": U D L R up / down / left /
//                    right, A accept, B back, X, Y, S start, LS / RS shoulders, LT / RT triggers, W a step without
//                    a press, a count repeats; after "|" the rest repeats. Unset: "| R3 L3" (the main menu tour)
//                    They go on in the loading screen's fruit machine and the screens after a race.
//                    While a pop-up is shown its pad is read directly, so a press then goes to it (U D A B).
//                    A leading 2 to 4 presses with the pad after the master's ("2S": player 2 presses Start and joins
//                    the party for a local game; the party menu then polls all four pads, with or without a device)
//   SART_TITLEWAIT   seconds, with SART_AUTOMENU or SART_AUTORACE: the title screen animates in and out as for a player, and
//                    start is pressed after that long on it (unset: passed at once, cutting its animations short)
//   SART_SAVEFILE    with SART_AUTOMENU or SART_AUTORACE: a copy of the save (ast_save.bin) that the profile is loaded
//                    from and saved to in place of the Steam cloud's (which a test run never touches); with Steam off
//                    too (the guest loads it), so a race with the profile pushes no stats
//   SART_MENULOG     with SART_AUTOMENU: a file the presses are listed to ("<seconds since the start> <key> <scenes>")
//   SART_KEYTAPS     nonzero, with SART_AUTOMENU: from 12 s on, short down / up arrow taps made at the keyboard's
//                    read (SlKeyboard_Platform::ProcessKeys) and counted with the menu presses taken from them
//                    (cFrontEndManager.cpp: cFrontEndManager_KeyTapsTaken; "keytaps <taps> <taken>" in SART_MENULOG)
//   SART_RESPOT      "seconds,seconds,...": the first car is respotted 6 m back at those times after racing
//                    starts (a jump under the interpolation's automatic snap distance, for the snap tests)
//   SART_ALLSTAR     "seconds,seconds,...": the first car is given the all star power at those times after racing
//                    starts (as an all star medal would; with SART_CAR0, one character's all star effects)
//   SART_MACHINEGUN  nonzero, with SART_AUTORACE: while the first car flies it holds the machine gun (a weapon the
//                    game never hands out) and fires it, its tracers' sweeps counted ("# marks" in SART_SELFTEST;
//                    RaceHandler.cpp)
//   SART_WEAPON      "type,type,...", with SART_AUTORACE: the first car fires these weapons (WeaponType's numbers) in turn,
//                    one every four racing seconds, and every weapon in the race is written to the file SART_WEAPONLOG
//                    at each tick, for comparing their flight at two tick rates (tests\compare_weapons.py)
//   SART_STUNTTEST   nonzero, with SART_AUTORACE: the first car's stunts come from a keyboard key held by a timed
//                    pattern and read as a player's stunt stick is (RaceHandler.cpp: RaceHandler_StuntTest), its AI's
//                    stunt choices dropped; each stunt's start is timed from the press ("# stuntin" in the self-test log)
//   SART_VIEWS       "seconds,seconds,...", with SART_AUTORACE: the track's intro is not skipped, and that long after the race
//                    is set up the game stands still and is drawn without and with ray tracing, SART_VIEWSECONDS each, and
//                    captured (SeApp.cpp: SeSelfTest_StillViews). SART_STILLFRAMES: that many pictures of each, a tick apart
//   SART_PATH        "metres,metres,...", with SART_AUTORACE: the game stands still in the track's intro and the camera moves
//                    along the racing line at the planes' top speed, the same way each run, without and with ray tracing; both are
//                    captured, SART_PATHFRAMES pictures of each distance (SeApp.cpp: SeSelfTest_Path). SART_PATHRAYS 1: only
//                    with it. SART_PATHSTEP: metres a frame while it captures, next to nothing to see what flickers.
//                    SART_PATHHOLD: frames it stands at each distance before the picture, to compare two builds
//   SART_PAUSETEST   nonzero, with SART_AUTORACE and SART_AUTOHUD: from 6 s into racing a key is tapped every 2.5 s,
//                    at a random time within 1/60 s: in turn Escape (the racer pad's Start), pausing, and Space
//                    (the pause menu's Start), resuming;
//                    the pauses, the resumes and the press-to-pause times are counted
//                    ("# pause" in the self-test log; GamePause.cpp: PauseHandler_PauseTest)
//   SART_DLC         nonzero, with SART_AUTORACE or SART_AUTOMENU: the downloaded characters and tracks without asking
//                    Steam. Only in a self-test run (SART_SELFTEST_LOG) that ends by itself within ten minutes
//                    (SART_SELFTEST_SECONDS): for tests, not a way to play them
#include "SeCore/Common/SeTickRate.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

namespace SartTestHooks
{
	inline int ReadEnv(const char* name, int fallback)
	{
		// the variables are set before the game starts, so the CRT's copy of the environment has them
		const char* const text = getenv(name);
		return text != 0 && text[0] != 0 ? atoi(text) : fallback;
	}

	inline bool SkipIntro()
	{
		static int s_value = -1;
		if (s_value < 0)
		{
			s_value = ReadEnv("SART_SKIPINTRO", 0) != 0 ? 1 : 0;
		}
		return s_value != 0;
	}

	// the random seed asked for, or 0
	inline unsigned int Seed()
	{
		return static_cast<unsigned int>(ReadEnv("SART_SEED", 0));
	}

	inline bool AutoRace()
	{
		static int s_value = -1;
		if (s_value < 0)
		{
			// nonzero, or a "cup,track" choice ("0,0" reads as zero)
			const char* const text = getenv("SART_AUTORACE");
			s_value = ReadEnv("SART_AUTORACE", 0) != 0 || (text != 0 && strchr(text, ',') != 0) ? 1 : 0;
		}
		return s_value != 0;
	}

	// SART_AUTOMENU: the main menu tour's step, in sixtieths of a second (0: no tour)
	inline unsigned int AutoMenu()
	{
		static int s_value = -1;
		if (s_value < 0)
		{
			const int value = ReadEnv("SART_AUTOMENU", 0);
			s_value = value <= 0 ? 0 : (value == 1 ? 90 : value);
		}
		return static_cast<unsigned int>(s_value);
	}

	// SART_DLC: a test run with all the downloaded content (see above)
	inline bool AllDlc()
	{
		const char* const log = getenv("SART_SELFTEST_LOG");
		const int seconds = ReadEnv("SART_SELFTEST_SECONDS", 0);
		return ReadEnv("SART_DLC", 0) != 0 && (AutoRace() || AutoMenu() != 0) && log != 0 && log[0] != 0 && seconds > 0 && seconds <= 600;
	}

	// SART_MENUKEYS: the menu presses of a test run (see above); the main menu tour when unset
	inline const char* MenuKeys()
	{
		const char* const text = getenv("SART_MENUKEYS");
		return text != 0 && text[0] != 0 ? text : "| R3 L3";
	}

	// SART_SAVEFILE: the test run's copy of the save (see above), or 0
	inline const char* SaveFile()
	{
		const char* const text = getenv("SART_SAVEFILE");
		return text != 0 && text[0] != 0 ? text : 0;
	}

	// SART_MENUKEYS' press for the shown pop-up (cFrontEndManager's button bits), until the pop-up reads it
	inline unsigned int& PopupPress()
	{
		static unsigned int s_press = 0;
		return s_press;
	}

	// a test run passes the title screen on its own (SART_AUTORACE or SART_AUTOMENU)
	inline bool AutoTitle()
	{
		return AutoRace() || AutoMenu() != 0;
	}

	// SART_TITLEWAIT: the seconds a test run stays on the title screen (0: passed at once)
	inline int TitleWait()
	{
		static int s_value = -1;
		if (s_value < 0)
		{
			const int value = ReadEnv("SART_TITLEWAIT", 0);
			s_value = value < 0 ? 0 : value;
		}
		return s_value;
	}

	// the test run does not wait for the title screen's animations
	inline bool CutTitle()
	{
		return AutoTitle() && TitleWait() == 0;
	}

	// SART_INTROPRESS: whether Start goes down in this update of the front end, once for each time
	inline bool IntroPress()
	{
		static const char* s_next = getenv("SART_INTROPRESS");
		if (s_next == 0 || clock() < static_cast<clock_t>(atof(s_next) * CLOCKS_PER_SEC))
		{
			return false;
		}
		s_next = strchr(s_next, ',');
		s_next = s_next != 0 ? s_next + 1 : 0;
		return true;
	}

	// SART_AUTOHUD=1: the test run's single race has car 0 as a human car with no input (the game's idle takeover
	// hands it to the AI, as in the events), so the race has a player's HUD and camera; 2 to 4: cars 0 to N-1 are, on
	// pads 0 to N-1, a split screen race (the events of SART_AUTOEVENT too)
	inline unsigned int AutoPlayers()
	{
		static int s_value = -1;
		if (s_value < 0)
		{
			const int value = ReadEnv("SART_AUTOHUD", 0);
			s_value = value < 0 ? 0 : (value > 4 ? 4 : value);
		}
		return static_cast<unsigned int>(s_value);
	}

	// SART_SELFTEST_LOG: the self-test log is written (its lines that only it reads are made only then)
	inline bool SelfTestLog()
	{
		static int s_value = -1;
		if (s_value < 0)
		{
			const char* const text = getenv("SART_SELFTEST_LOG");
			s_value = text != 0 && text[0] != 0 ? 1 : 0;
		}
		return s_value != 0;
	}

	// whether one of the times in the variable 'name' ("seconds,seconds,...") is due at racing tick 'tick' (counted from
	// the racing start)
	inline bool RacingTimeDue(const char* name, unsigned int tick)
	{
		const char* text = getenv(name);
		while (text != 0 && *text != 0)
		{
			const double seconds = atof(text);
			if (seconds > 0.0 && static_cast<unsigned int>(seconds * SeTickRate::g_rate + 0.5) == tick)
			{
				return true;
			}
			text = strchr(text, ',');
			if (text != 0)
			{
				++text;
			}
		}
		return false;
	}

	// SART_RESPOT: whether a respot is due at racing tick 'tick'
	inline bool RespotDue(unsigned int tick)
	{
		return RacingTimeDue("SART_RESPOT", tick);
	}

	// SART_ALLSTAR: whether the first car is given the all star power at racing tick 'tick'
	inline bool AllStarDue(unsigned int tick)
	{
		return RacingTimeDue("SART_ALLSTAR", tick);
	}

	// SART_STUNTTEST: the first car's stunts from a timed key
	inline bool StuntTest()
	{
		static int s_value = -1;
		if (s_value < 0)
		{
			s_value = ReadEnv("SART_STUNTTEST", 0) != 0 ? 1 : 0;
		}
		return s_value != 0;
	}

	// SART_PAUSETEST: the pause key tapped
	inline bool PauseTest()
	{
		static int s_value = -1;
		if (s_value < 0)
		{
			s_value = ReadEnv("SART_PAUSETEST", 0) != 0 ? 1 : 0;
		}
		return s_value != 0;
	}

	// SART_CAR0: car 0's character name, or 0
	inline const char* Car0()
	{
		const char* const text = getenv("SART_CAR0");
		return text != 0 && text[0] != 0 ? text : 0;
	}

	// SART_RACERS: the character name for a car; false when it has none
	inline bool RacerName(unsigned int car, char* name, unsigned int size)
	{
		const char* text = getenv("SART_RACERS");
		for (; text != 0 && car != 0; --car)
		{
			text = strchr(text, ',');
			text = text != 0 ? text + 1 : 0;
		}
		if (text == 0)
		{
			return false;
		}
		const size_t length = strcspn(text, ",");
		if (length == 0 || length >= size)
		{
			return false;
		}
		memcpy(name, text, length);
		name[length] = 0;
		return true;
	}

	// the race SART_AUTORACE asks for: "cup,track" (a bare "1" is cup 0, track 0)
	inline void AutoRaceChoice(unsigned int* cup, unsigned int* track)
	{
		*cup = 0;
		*track = 0;
		const char* const text = getenv("SART_AUTORACE");
		if (text == 0)
		{
			return;
		}
		const char* const comma = strchr(text, ',');
		if (comma != 0)
		{
			*cup = static_cast<unsigned int>(atoi(text));
			*track = static_cast<unsigned int>(atoi(comma + 1));
		}
	}

	// SART_AUTOEVENT: 0 none, 1 party play, 2 World Tour, with the event's index
	inline int AutoEvent(unsigned int* index)
	{
		*index = 0;
		const char* const text = getenv("SART_AUTOEVENT");
		if (text == 0 || text[0] == 0)
		{
			return 0;
		}
		const char* const comma = strchr(text, ',');
		if (comma == 0)
		{
			return 0;
		}
		*index = static_cast<unsigned int>(atoi(comma + 1));
		if (strncmp(text, "pp", 2) == 0)
		{
			return 1;
		}
		if (strncmp(text, "wt", 2) == 0)
		{
			return 2;
		}
		return 0;
	}
}
