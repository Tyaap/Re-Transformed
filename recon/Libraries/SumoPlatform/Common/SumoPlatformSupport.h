#pragma once

// SumoPlatformSupport.cpp: its free functions
int SumoPlatform_ParseInt(const char* text);                 // 0x0048D1C0
int __stdcall SumoPlatform_GetLocaleRegion(int* region);     // 0x0048D270
int __stdcall SumoPlatform_GetSteamLanguage(int* language);  // 0x0048D330
int __stdcall SumoPlatform_GetLocaleCountry(int* country);   // 0x0048D590
