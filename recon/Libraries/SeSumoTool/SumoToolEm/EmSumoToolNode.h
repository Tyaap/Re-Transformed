#pragma once
#include "SeCore/Common/SeTArray.h"
#include "SeCore/Common/SePtr.h"
#include "SumoToolFile.h"
#include "eFaderOptions.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

union FaderColour;

class EmSumoToolNode : public SeInstanceNode
{
public:
	virtual ~EmSumoToolNode(); // 0x0049D640
	virtual int OnCreate() override; // 0x0049D7F0
	virtual void OnRender() override; // 0x0049DC80
	virtual void OnUpdate() override; // 0x0049D8F0
	virtual int HaveGlobalsBeenLoaded() const; // 0x0049D4E0
	virtual void OnRenderDeferred(); // 0x0075B850

	void UnloadFile(SumoToolFile* file);  // 0x0049D860

	EmSumoToolNode();  // 0x0049D4F0
	static void FadeScreen(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha, float time, eFaderOptions fader);  // 0x0049D990
	static void SetCurrentFadeState(unsigned int colour, unsigned int fader);  // 0x0049D9F0
	static void ResetFade();  // 0x0049DA30
	static int IsFadeActive();  // 0x0049DA50
	void UpdateFader(float time);  // 0x0049DA70
	void RenderFader(eFaderOptions fader);  // 0x0049DC40

	Se_TPointerArray<SumoToolFile> m_files; // +0x80
	float m_unknown98; // +0x98
	int m_renders; // +0x9C
	int m_globalsLoaded; // +0xA0
	SePtr<SeNodeBase> m_renderTarget; // +0xA4
	static EmSumoToolNode* s_pSumoToolNode;  // 0x00E9A98C
	static int m_bFadeActive[2];  // 0x00E9A974
	static float m_fFadeDuration[2];  // 0x00E9A97C
	static float m_fCurrentFadeTime[2];  // 0x00E9A984
	static unsigned int m_StartFadeColour[2];  // 0x00EC1F68
	static FaderColour m_EndFadeColor[2];  // 0x00EC1F60
	static FaderColour m_CurrentFadeColour[2];  // 0x00EC1F58
};
