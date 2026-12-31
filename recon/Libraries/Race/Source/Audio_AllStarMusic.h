#pragma once
#include "Audio_DynamicSoundBank.h"

class RacerInfo;

class AllStarBankSetup
{
public:
	AllStarBankSetup();  // 0x0080FD40
	~AllStarBankSetup();  // 0x0080FDC0

	DynamicSoundBank m_bank; // +0x0
	int m_loaded; // +0x2C
	RacerInfo* m_pRacerInfo; // +0x30
};

class Racer;

class AudioAllStarMusic
{
public:
	static int __stdcall CanPlay(Racer* racer);  // 0x00810000
	AudioAllStarMusic();  // 0x0080FEA0
	~AudioAllStarMusic() { Reset(); }
	void Reset();  // 0x0080FD60
	Racer* GetLeadingLocal();  // 0x0080FD70
	void RequestStop(Racer* racer);  // 0x0080FEC0
	void SetNewMusicMaster(Racer* racer);  // 0x00810100
	void RequestStart(Racer* racer);  // 0x00810210
	void Update();  // 0x008103C0

	Racer* m_pMusicRacer; // +0x0
	int m_musicFlag; // +0x4
	float m_takeOverDistance; // +0x8
};

class AllStarSoundBanks
{
public:
	void Reset();  // 0x0080FDD0
	void Update();  // 0x0080FE00
	~AllStarSoundBanks();  // 0x00810070
	AllStarSoundBanks();  // 0x008105A0

	int m_enabled; // +0x0
	AllStarBankSetup m_banks[10]; // +0x4
};
