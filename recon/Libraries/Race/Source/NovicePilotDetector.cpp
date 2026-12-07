#include "NovicePilotDetector.h"

#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/GameManager.h"
#include "PauseHandler.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "User.h"
#include "ServiceList.h"

#include "GameConfig.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

NovicePilotDetectorSetup NovicePilotDetectorSetup::m_defaultSetup = { 60.0f, 20.0f, 50.0f, 50.0f };    // 0x00BB047C

// state 0: waits for the racer to fly
void NovicePilotDetector::WaitForPlane(float)
{
	NovicePilotDetector* const detector = this;
	if (detector->m_pRacer->GetDriveMode(1) != ::eDriveMode_Plane)
	{
		return;
	}
	const State previous = detector->m_prevState;
	detector->m_elapsed = 0;
	detector->m_activeTime = 0;
	if (previous == State_Inactive)
	{
		detector->SwitchState(State_DetectingInvertY);
		return;
	}
	detector->SwitchState(previous);
}

// state 6: finished
void NovicePilotDetector::Finish(float)
{
	NovicePilotDetector* const detector = this;
	detector->m_pRacer->m_pUser->m_novicePilot = 0;
	detector->m_pRacer->m_services.DeactivateService(ServiceHash_NOVICEPILOTDETECTOR);
	detector->SwitchState(State_Inactive);
}

void NovicePilotDetectorSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "NovicePilotDetection", flags, 0);
	SlXML::AccessGap(group, "NovicePilotDetection", flags);
	SlXML::AccessF32(group, "StickInputThreshold", &m_stickInputThreshold, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "InputDetectionDuration", &m_inputDetectionDuration, flags, 0.0f, 60.0f, 1.0f);
	SlXML::AccessF32(group, "PercentThreshold_InvertY", &m_percentThresholdInvertY, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(group, "PercentThreshold_FlightAssist", &m_percentThresholdFlightAssist, flags, 0.0f, 100.0f, 1.0f);
}

void NovicePilotDetector::InitialiseService()
{
	if (m_active == 0 && m_pRacer != 0 && m_pRacer->m_pUser != 0)
	{
		m_active = 1;
	}
	m_flags = 0;
	m_lastTime = 0;
	m_elapsed = 0;
	m_activeTime = 0;
}

// the popup callbacks: yes or no to a question, and the hard difficulty notice seen
void NovicePilotDetectorFuncs::OnDisplayedInvertYChoice(void* data, int button)
{
	static_cast<NovicePilotDetector*>(data)->SetInvertY(button == 0);
}

void NovicePilotDetectorFuncs::OnDisplayedResetYChoice(void* data, int button)
{
	static_cast<NovicePilotDetector*>(data)->SetRevertY(button == 0);
}

void NovicePilotDetectorFuncs::OnDisplayedFlightAssistChoice(void* data, int button)
{
	static_cast<NovicePilotDetector*>(data)->SetFlightAssist(button == 0);
}

void NovicePilotDetectorFuncs::OnDisplayedFlightAssistInfo(void* data, int)
{
	static_cast<NovicePilotDetector*>(data)->SetFlightAssistInfo();
}

// state 2: asks whether to invert the pitch
void NovicePilotDetector::UpdateState_ChooseInvertY(float)
{
	if (m_invertYes || m_invertNo)
	{
		if (m_invertYes)
		{
			UserControlOptions& options = m_pRacer->m_pUser->m_controlOptions;
			options.m_invertFlight = options.m_invertFlight == 0;
		}
		GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.EndPauseImmediately(1, 1);
		SwitchState(NovicePilotDetector::State_ChooseFlightAssist);
		return;
	}
	if (m_invertAsked)
	{
		return;
	}
	m_invertAsked = 1;
	if (RaceHandler::GetNumLocalHumanRacers() == 1)
	{
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kINVERT_Y"), NovicePilotDetectorFuncs::OnDisplayedInvertYChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
	}
	else
	{
		switch (m_pRacer->m_view)
		{
		case 0:
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kINVERT_Y_P1"), NovicePilotDetectorFuncs::OnDisplayedInvertYChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
			break;
		case 1:
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kINVERT_Y_P2"), NovicePilotDetectorFuncs::OnDisplayedInvertYChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
			break;
		case 2:
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kINVERT_Y_P3"), NovicePilotDetectorFuncs::OnDisplayedInvertYChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
			break;
		case 3:
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kINVERT_Y_P4"), NovicePilotDetectorFuncs::OnDisplayedInvertYChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
			break;
		case 4:
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kINVERT_Y_P5"), NovicePilotDetectorFuncs::OnDisplayedInvertYChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
			break;
		}
	}
	GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.StartPause(m_pRacer->m_index, 0, 0);
}

void NovicePilotDetector::UpdateState_ChooseResetY(float)
{
	if (m_resetYes || m_resetNo)
	{
		if (m_resetYes)
		{
			UserControlOptions& options = m_pRacer->m_pUser->m_controlOptions;
			options.m_invertFlight = options.m_invertFlight == 0;
		}
		GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.EndPauseImmediately(1, 1);
		SwitchState(State_ChooseFlightAssist);
		return;
	}
	if (m_resetAsked)
	{
		return;
	}
	m_resetAsked = 1;
	PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kREVERT_Y"), NovicePilotDetectorFuncs::OnDisplayedResetYChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
	GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.StartPause(m_pRacer->m_index, 0, 0);
}

void NovicePilotDetector::UpdateState_ChooseFlightAssist(float)
{
	if (g_GameConfig.m_difficulty != 0 && g_GameConfig.m_difficulty != 1)
	{
		if (!m_hardNoticed)
		{
			if (m_assistAsked)
			{
				return;
			}
			m_assistAsked = 1;
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kFLIGHT_ASSIST_ENABLE_HARD"), NovicePilotDetectorFuncs::OnDisplayedFlightAssistInfo, this, m_pRacer->m_control, 0, 0, -1, 0);
			GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.StartPause(m_pRacer->m_index, 0, 0);
			return;
		}
		GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.EndPauseImmediately(1, 1);
		SwitchState(State_Done);
		return;
	}
	if (m_assistYes || m_assistNo)
	{
		if (m_assistYes)
		{
			m_pRacer->m_pUser->m_controlOptions.m_flightAssist = 1;
		}
		GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.EndPauseImmediately(1, 1);
		SwitchState(State_Done);
		return;
	}
	if (m_assistAsked)
	{
		return;
	}
	m_assistAsked = 1;
	if (RaceHandler::GetNumLocalHumanRacers() == 1)
	{
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kFLIGHT_ASSIST_ENABLE"), NovicePilotDetectorFuncs::OnDisplayedFlightAssistChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
	}
	else
	{
		switch (m_pRacer->m_view)
		{
		case 0:
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kFLIGHT_ASSIST_ENABLE_P1"), NovicePilotDetectorFuncs::OnDisplayedFlightAssistChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
			break;
		case 1:
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kFLIGHT_ASSIST_ENABLE_P2"), NovicePilotDetectorFuncs::OnDisplayedFlightAssistChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
			break;
		case 2:
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kFLIGHT_ASSIST_ENABLE_P3"), NovicePilotDetectorFuncs::OnDisplayedFlightAssistChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
			break;
		case 3:
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kFLIGHT_ASSIST_ENABLE_P4"), NovicePilotDetectorFuncs::OnDisplayedFlightAssistChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
			break;
		case 4:
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kFLIGHT_ASSIST_ENABLE_P5"), NovicePilotDetectorFuncs::OnDisplayedFlightAssistChoice, this, m_pRacer->m_control, 0, 0, -1, 0);
			break;
		}
	}
	GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.StartPause(m_pRacer->m_index, 0, 0);
}

// one measuring window: 0 when it has ended (with whether the stick was past the threshold for
// the share of it and whether that beat the last window), 1 while it runs
int NovicePilotDetector::MeasureWindow(float dt, float share, int& exceeded, int& improved)
{
	NovicePilotDetector* const detector = this;
	improved = 0;
	exceeded = 0;
	float roll;
	float pitch;
	detector->m_pRacer->GetInputFlightStick(roll, pitch);
	if (!(pitch > 0.0f))
	{
		pitch = -pitch;
	}
	const NovicePilotDetectorSetup* const setup = detector->m_pSetup;
	const float threshold = setup->m_stickInputThreshold * 0.01f;
	detector->m_stickActive = threshold < pitch;
	float& activeTime = detector->m_activeTime;
	float& elapsed = detector->m_elapsed;
	float& lastTime = detector->m_lastTime;
	if (detector->m_stickActive)
	{
		activeTime = dt + activeTime;
	}
	elapsed = dt + elapsed;
	if (!(setup->m_inputDetectionDuration <= elapsed))
	{
		return 1;
	}
	const float limit = setup->m_inputDetectionDuration * share;
	if (limit < activeTime)
	{
		exceeded = 1;
	}
	detector->m_stickActive = 0;
	elapsed = 0.0f;
	if (exceeded != 0)
	{
		improved = activeTime < lastTime;
		lastTime = activeTime;
		activeTime = 0.0f;
	}
	return 0;
}

void NovicePilotDetector::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	NovicePilotDetectorSetup::m_defaultSetup.Serialise(parent, flags);
}

NovicePilotDetector::NovicePilotDetector()
{
	m_lastTime = 0;
	m_elapsed = 0;
	m_pRacer = 0;
	m_active = 0;
	m_activeTime = 0;
	m_flags = 0;
	m_pSetup = &NovicePilotDetectorSetup::m_defaultSetup;
}

NovicePilotDetector::~NovicePilotDetector()
{
}

void NovicePilotDetector::SwitchState(State state)
{
	m_prevState = m_state;
	m_state = state;
}

void NovicePilotDetector::SetInvertY(unsigned int yes)
{
	m_invertYes = yes;
	m_invertNo = yes == 0;
}

void NovicePilotDetector::SetRevertY(unsigned int yes)
{
	m_resetYes = yes;
	m_resetNo = yes == 0;
}

void NovicePilotDetector::SetFlightAssist(unsigned int yes)
{
	m_assistYes = yes;
	m_assistNo = yes == 0;
}

void NovicePilotDetector::SetFlightAssistInfo()
{
	m_hardNoticed = 1;
}

// state 1: measures for an inverted pitch
void NovicePilotDetector::DetectInvertY(float dt)
{
	NovicePilotDetector* const detector = this;
	int exceeded;
	int improved;
	if (detector->MeasureWindow(dt, static_cast<float>(detector->m_pSetup->m_percentThresholdInvertY * 0.01f), exceeded, improved) == 0)
	{
		if (exceeded != 0)
		{
			detector->SwitchState(State_ChooseInvertY);
		}
		else
		{
			detector->SwitchState(State_Done);
		}
	}
}

// state 3: measures for flight assist
void NovicePilotDetector::DetectFlightAssist(float dt)
{
	NovicePilotDetector* const detector = this;
	int exceeded;
	int improved;
	if (detector->MeasureWindow(dt, static_cast<float>(detector->m_pSetup->m_percentThresholdFlightAssist * 0.01f), exceeded, improved) == 0 && exceeded != 0)
	{
		detector->SwitchState(State_ChooseFlightAssist);
	}
}

void NovicePilotDetector::UpdateService(float dt)
{
	if (m_active == 0)
	{
		return;
	}
	const State state = m_state;
	if ((state == 1 || state == 3) && m_pRacer->GetDriveMode(1) != ::eDriveMode_Plane)
	{
		SwitchState(State_Inactive);
	}
	switch (m_state)
	{
	case State_Inactive:
		WaitForPlane(dt);
		return;
	case State_DetectingInvertY:
		DetectInvertY(dt);
		return;
	case State_ChooseInvertY:
		UpdateState_ChooseInvertY(dt);
		return;
	case State_DetectingFlightAssist:
		DetectFlightAssist(dt);
		return;
	case State_ChooseResetY:
		UpdateState_ChooseResetY(dt);
		return;
	case State_ChooseFlightAssist:
		UpdateState_ChooseFlightAssist(dt);
		return;
	case State_Done:
		Finish(dt);
		return;
	}
}
