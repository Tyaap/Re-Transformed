#pragma once
#include "cFrontEndScene.h"

class TrackInfo;

class cSingleRaceTrackSelect : public cFrontEndScene
{
public:
	virtual ~cSingleRaceTrackSelect(); // 0x007565D0
	virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0087B920
	virtual void PreUpdate() override; // 0x00879E30
	virtual void Update() override; // 0x0087A290
	virtual void PostUpdate() override; // 0x0087BC20
	virtual void ClearData() override; // 0x00872900
	virtual void Finish() override; // 0x008785A0

	int IsTrackSelectable(unsigned int gp, unsigned int track);
	int IsGPSelectable(unsigned int gp);
	void HideAllTrackStuff();
	static unsigned int m_uiSelectedSR;  // 0x00C53710
	static unsigned int m_uiSelectedSRTrack;  // 0x00C53714

	cSingleRaceTrackSelect();  // 0x00878390
	static TrackInfo* GetSelectedTrack();  // 0x008788A0
	void OverrideTrackTextures(bool gpScene);  // 0x00878A00
	void HideAllGpStuff();  // 0x008790D0
	void SetTrackNewToFalse();  // 0x008794B0
	void AttachIslands(bool forward);  // 0x00879640
	void Setup3dScene();  // 0x008796F0
	void OverrideTrophyTextures();  // 0x00879750
	void Navigate(unsigned int direction);  // 0x008798D0

	bool m_goBack; // +0x1C
	float m_idleTime; // +0x20
	char m_endGroup[50]; // +0x24
	TrackInfo* m_pShownTrack; // +0x58
};
