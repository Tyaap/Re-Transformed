#pragma once
#include "cFrontEndScene.h"

class TrackInfo;

class cPartyPlayTrackSelect : public cFrontEndScene
{
public:
	virtual ~cPartyPlayTrackSelect(); // 0x007565D0
	virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0086A550
	virtual void PreUpdate() override; // 0x00868B20
	virtual void Update() override; // 0x00868F30
	virtual void PostUpdate() override; // 0x0086A840
	virtual void ClearData() override; // 0x00872900
	virtual void Finish() override; // 0x008674C0

	int IsTrackSelectable(unsigned int gp, unsigned int track);
	int IsGPSelectable(unsigned int gp);
	void HideAllTrackStuff();  // 0x008783D0
	static unsigned int m_uiSelectedGP;  // 0x00C529C8
	static unsigned int m_uiSelectedGPTrack;  // 0x00C529CC

	cPartyPlayTrackSelect();  // 0x00867480
	void SetTrackNewToFalse();  // 0x008675F0
	static TrackInfo* GetSelectedTrack();  // 0x00867890
	void OverrideTrackTextures(bool gpScene);  // 0x008679B0
	void HideAllGpStuff();  // 0x00868050
	void Navigate(unsigned int direction);  // 0x00868440
	void OverrideTrophyTextures();  // 0x008689A0

	unsigned char m_backToNetType; // +0x1C
	bool m_goBack; // +0x1D
	char m_endGroup[50]; // +0x1E
	float m_idleTime; // +0x50
};
