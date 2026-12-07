#include "MotionFXRumble.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"

#include "Libraries/Race/Source/RacingGame/Message.h"
#include "Libraries/Race/Source/Racer.h"
#include "User.h"
#include "SeCore/Common/SePtr.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Listener_Node.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The rumble events are kept in rows of 21 per event kind.

int MotionFXRumble::GetEventId(int event, int kind)
{
	return kind * 21 + event;
}

// PostRumbleEvent plays the rumble event (row of the kind, 21 a row) on the rumble controller
// while enabled, unless it is already playing. OnMsg: message 0x29 (the pad
// settings changed) disables the rumble when the message says so, else enables it when
// the racer has a user with rumble on.

void MotionFXRumble::PostRumbleEvent(::kRumbleType type, int kind)
{
	if (m_control.Get() == 0 || m_enabled == 0)
	{
		return;
	}
	const int event = kind * 21 + type;
	if (m_control.Get()->IsPlaying(event) == 0)
	{
		m_control.Get()->PlayEvent(event, 0);
	}
}

// stops every sound of the rumble's parameter control (when there is one)
void MotionFXRumble::StopParamControl()
{
	if (m_control.Get() != 0)
	{
		m_control->StopAll();
	}
}

void MotionFXRumble::UpdateService(float)
{
}

void MotionFXRumble::InitialiseService()
{
}

MotionFXRumble::MotionFXRumble()
{
	m_pRacer = 0;
	m_enabled = 1;
	m_control = static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(0);
}

void MotionFXRumble::SetEnabled(unsigned int enabled)
{
	if (m_enabled == 0 || m_pRacer == 0)
	{
		return;
	}
	const int control = m_pRacer->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote ||
		control < 0 || control >= 5)
	{
		return;
	}
	const unsigned int view = m_pRacer->m_view;
	if (view == Racer::kNoView)
	{
		return;
	}
	if (enabled == 0)
	{
		SlAudio_Wwise_RemovePlayerMotionDevice(control);
		const SePtr<SeAudio_Wwise_Listener_InstanceNode> listener(
			static_cast<SeAudio_Wwise_Listener_InstanceNode*>(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(view & 0xFF).Get()));
		if (listener.Get() != 0)
		{
			listener->SetMotionEnabled(0);
		}
	}
	else
	{
		SlAudio_Wwise_AddPlayerMotionDevice(control);
		SlAudio_Wwise_SetMotionPlayerListener(control, static_cast<int>(view));
		const SePtr<SeAudio_Wwise_Listener_InstanceNode> listener(
			static_cast<SeAudio_Wwise_Listener_InstanceNode*>(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(view & 0xFF).Get()));
		if (listener.Get() != 0)
		{
			listener->SetMotionEnabled(1);
			if (m_control.Get() != 0)
			{
				SlAudio_Wwise_SetMotionPlayerVolume(control, 1.0f);
			}
		}
	}
}

// Once the racer is known: "norumble" on the command line turns it all off; a racer with a view gets its own
// instance of the audio manager's rumble control, listening to that view, and rumble as the user's options say.
void MotionFXRumble::Setup()
{
	if (SeApp::ms_pSingleton->FindCommandLineArg("norumble") != 0)
	{
		m_enabled = 0;
	}
	const int controller = m_pRacer->m_control;
	if (controller == EControlType_AI || controller == EControlType_RemoteAI || controller == EControlType_Remote)
	{
		return;
	}
	const int view = m_pRacer->m_view;
	if (view == -1)
	{
		return;
	}
	SeDefinitionNode* const definition = RaceHandler::m_pWorld->m_pAudioManager->m_pRumbleDefinition;
	if (definition != 0)
	{
		m_control = SePtr<SeAudio_Wwise_ParamControl_InstanceNode>(static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(definition->Instance(0, 0, 1).Get()));
		m_control->OnUpdate();
	}
	if (m_control.Get() != 0)
	{
		m_control->SetActiveListeners(1u << view);
	}
	SetEnabled((m_pRacer != 0 && m_pRacer->m_pUser != 0 && m_pRacer->m_pUser->m_controlOptions.m_rumble != 0) ? 1u : 0u);
}

void MotionFXRumble::OnMsg(Message* message)
{
	if (message == 0 || m_pRacer == 0 || message->m_id != MSG_WWISE_PAD_RUMBLE)
	{
		return;
	}
	if (static_cast<int>(message->m_payload[1]) != 0)
	{
		SetEnabled(0);
		return;
	}
	SetEnabled((m_pRacer->m_pUser != 0 && m_pRacer->m_pUser->m_controlOptions.m_rumble != 0) ? 1u : 0u);
}

// switched off and the node let go
MotionFXRumble::~MotionFXRumble()
{
	SetEnabled(0);
	m_control = static_cast<SeAudio_Wwise_ParamControl_InstanceNode*>(0);
}
