#pragma once
// The build stamp: the build number and the compile date and time the engine log, the window title and the tag
// line show. The original took the date and time from each file's compile (__DATE__ / __TIME__: its three files
// carry three times, SeApp.cpp "10:36:12", GameManager.cpp "10:38:10", RaceApp.cpp "10:38:42", all "Jan 15 2014")
// and one build number for the whole build (0x81E4B = 532043 in both the title and the tag line, a changelist).
// Guessed: the file and the macro names.
//
// SART_BUILD_STAMP and SE_BUILD_NUMBER (the property sheet SeCore_PcDx9.props defines both on the compiler command
// line): this build's own stamp. Without them (the analysis build, or MSBuild with /p:SartBuildStamp=false) the
// original's values, so the data compare with the original's.
#ifdef SART_BUILD_STAMP
#define SE_BUILD_DATE(original) __DATE__
#define SE_BUILD_TIME(original) __TIME__
#else
#define SE_BUILD_NUMBER 0x81E4B
#define SE_BUILD_DATE(original) original
#define SE_BUILD_TIME(original) original
#endif
