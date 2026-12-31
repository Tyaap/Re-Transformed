#include "RaceApp.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/PcDx9/SeApp_Platform.h"
#include "SeCore/Common/SeBaseClass.h"
#include "SeCore/Common/SeMessageManager.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "SlCore/Common/SlDebug.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/GameManager.h"
#include "SlInput/Common/SlInput.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/DriftZoneMarkerManager.h"
#include "SeAnimation/Common/SeAnimatorLocatorManager.h"
#include "SeRender/Common/SeEntityShadowManager.h"
#include "SeWorkspace/Common/SeProjectManager.h"
#include "SeRender/Common/SeSkyManager.h"
#include "SeUtils/Common/SeSpline_Attributes.h"
#include "Libraries/Race/Source/SgNodeVapourTrail.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "SeCore/Common/SeBuildStamp.h"
#include <stdio.h>

class SlThreadCreationParams;

namespace
{
	// the entry of SlThread::ms_pTweakCallback that PreExecute fills
	const unsigned int kOutputHandler_RaceApp = 2;
}

RaceApp g_RaceApp;  // 0x00EA12E8

// Empty.
void RaceApp::ThreadTweakFunc(SlThreadCreationParams& params, const char* name)  // 0x0075B850 folded
{
}

// the application: full screen. Not the original's 1280x720: no size, so that PcGameSettings_ApplyToEngine picks the
// screen mode's default unless the command line or settings.xml gives one
RaceApp::RaceApp()
{
	m_settings.m_width = 0;
	m_settings.m_height = 0;
	m_settings.m_windowed = 0;
	m_settings.m_desktopFullScreen = 0;
}

RaceApp::~RaceApp()
{
}

void RaceApp::PreExecute()
{
	SlThread::ms_pTweakCallback[kOutputHandler_RaceApp] = ThreadTweakFunc;
}

void RaceApp::OnMessage(SeMessageBase* message)
{
	if (message->m_group != 0)
	{
		SeNodeBase::OnMessage(message);
	}
	OnMessage_Platform(message);
}

void RaceApp::OnDelete()
{
	OnDelete_Platform();
}

void RaceApp::OnUpdate()
{
	OnUpdate_Platform();
}

int RaceApp::CloseApplication()
{
	GameStop(0);
	return CloseApplication_Platform();
}

int RaceApp::OpenApplication()
{
	char title[256];
	sprintf(title, "Sonic & All-Stars Racing Transformed - BUILD (%d - %s %s)", SE_BUILD_NUMBER, SE_BUILD_DATE("Jan 15 2014"),
		SE_BUILD_TIME("10:38:42"));
	SetUidName(title, 1);
	SeClockManager::ms_pSE_RTTI_SINGLETON->m_noSync = 1;
	SeApp::ms_pSingleton->CollectAllNodes();
	SlInput::ms_uMasterPowerMask = SlInput::kPower_Default;
	SlInput::RefreshPower();
	SeWindowManager::GetDefaultWindow().Get()->SetWindowFlag(SeWindowNode::WindowFlag_ClearColourRGBA, true);
	GameStart(0);
	if (GameManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
	}
	return OpenApplication_Platform();
}

void RaceApp::OnMessage_Platform(SeMessageBase*)
{
}

void RaceApp::OnDelete_Platform()
{
}

void RaceApp::OnUpdate_Platform()
{
}
