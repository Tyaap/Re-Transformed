#pragma once
// Types.h: include
// Hand-written. The platform's language (SumoPlatform, SumoUser_Platform; the fields stay int): the type
// name is the original's, the enumerator names are guessed from the uses (ResourceHandlerSumoTool's file
// suffixes, GameManager's Wwise language folders, PcGameSettings' mapping of its own language index 0-4
// to 2-6). 0 and 1 are never used; 7 also gets the "_EN" suffix (guessed US English: GameManager's
// default folder is English(US)).
enum SumoPlatformLanguage
{
	SumoPlatformLanguage_English = 2,
	SumoPlatformLanguage_French = 3,
	SumoPlatformLanguage_German = 4,
	SumoPlatformLanguage_Italian = 5,
	SumoPlatformLanguage_Spanish = 6,
	SumoPlatformLanguage_EnglishUS = 7
};
