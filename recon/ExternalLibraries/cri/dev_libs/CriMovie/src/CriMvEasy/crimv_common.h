#pragma once
// CRI Movie: the library state shared by the players (crimv_common.cpp) and its initialization (crimv_initialize.cpp).
class CriError;

namespace CriMv
{
	extern char ErrorMessage[0x100];                                 // 0x00C57D50
	extern CriError ErrorContainer;                                // 0x00C57E50
	extern int cnt_initialize_library;                              // 0x00C57E54
	void Initialize(CriError& err);                                // 0x008F5A10
	void Finalize(CriError& err);                                  // 0x008F5A40
	bool IsLibraryInitialized();                                     // 0x008F5A60
}
