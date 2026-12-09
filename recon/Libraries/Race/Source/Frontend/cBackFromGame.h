#pragma once
#include "cFrontEndScene.h"

class cBackFromGame : public cFrontEndScene
{
public:
	virtual ~cBackFromGame(); // 0x007565D0
	virtual void PreUpdate() override; // 0x00755170
	virtual void Update() override; // 0x00754DE0
	virtual void PostUpdate() override; // 0x00754DE0
	virtual void Finish() override; // 0x00755FF0

	cBackFromGame();  // 0x00754CE0
	void ClearAllMods();  // 0x00754DF0
	static void SetRandomCharacters();  // 0x00754EB0

	unsigned char m_toTitle; // +0x1C
	float m_fadeTime; // +0x20
	char m_unknown24[0x1];
	unsigned char m_loadingLoaded; // +0x25
	unsigned char m_clearShown; // +0x26
	float m_movieTime; // +0x28
};
