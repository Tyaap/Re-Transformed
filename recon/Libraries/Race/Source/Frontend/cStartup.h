#pragma once
#include "cFrontEndScene.h"

class cStartup : public cFrontEndScene
{
public:
	virtual ~cStartup(); // 0x007565D0
	virtual void PreUpdate() override; // 0x00756610
	virtual void Update() override; // 0x00756860
	virtual void PostUpdate() override; // 0x007564F0
	virtual void Finish() override; // 0x00756530

	cStartup();  // 0x007564C0

	// not in the original: "skipintro" in settings.xml's <settings> (PcGameSettings): no logo or attract movie and no
	// minimum load time, as a test run's SART_SKIPINTRO
	static bool ms_skipIntro;

	float m_timer; // +0x1C

private:
	// not in the original: Start or Accept (the mouse's click too) at any moment skips the part of the intro that is shown
	void Listen();
	void LookForPress();
	bool Skipping() const;
	bool m_listening;
	bool m_skip;
};
