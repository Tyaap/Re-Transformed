#include "AnimSequenceManager.h"
#include "Animator.h"
#include "Driver.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerAudio.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "ServiceList.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include <string.h>
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "World.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/Race/Source/RacingGame/RacerTransformService.h"
#include "AudioGameSyncs.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include <stdio.h>

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "Finisher.h"
#include "SeRender/Common/SeEntity.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeRender/Common/SeWindow.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeAnimation/Common/SeAnimationManager.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeRender/Common/SeCamera.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "RacerEffects.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "GameEffect.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Runs the end of race "podium" sequence: the camera animation node, a timer, the
// sequence state, "entered" and the racer indices of the up to five racers shown
//.
//
// g_AnimSequence_StartDelay is a descriptive name.

namespace
{
	const int kNumRacers = 5;

	const unsigned int kNumShown = 5;
	const int kVoice_Loser = 0x44;
	const unsigned int kVoiceId_Loser = 5000;

	const char* kPodiumLocators[5] = { "Land_First", "Land_Second", "Land_Third", 0, 0 };
	const char* kPodiumLocatorsWorldTour[5] = { "Land_FirstWT", "Land_SecondWT", "Land_ThirdWT", "Land_FourthWT", "Land_FifthWT" };

	const char* kCarCameraAssets[3] =     // 0x00B791AC
	{
		"assets/default/characters/%s/scenes/%s.mb:se_entity_%s_camera.model",
		"assets/default/characters/%s/scenes/%s_car_anims.mb:%s_car_anims|se_anim_stream_%s_camera|raceendanim.anim",
		"assets/default/characters/%s/scenes/%s_car_anims.mb:%s_car_anims|se_anim_stream_%s_camera|raceendidle.anim"
	};
	const char* kRealCameraAssets[3] =    // 0x00B79274
	{
		"assets/default/characters/%s/scenes/real%s.mb:se_entity_real%s_camera.model",
		"assets/default/characters/%s/scenes/real%s_anims.mb:real%s_anims|se_anim_stream_real%s_camera|raceendanim.anim",
		"assets/default/characters/%s/scenes/real%s_anims.mb:real%s_anims|se_anim_stream_real%s_camera|raceendidle.anim"
	};
}

// The asset paths of the winner's camera. A character with its own "real" animations has the camera
// there, the others in their car's. Team Fortress's assets are all the pyro's.

char g_WinnerCameraModel[256];      // 0x00BDEBF0
char g_WinnerCameraEndAnim[256];    // 0x00BDECF0
char g_WinnerCameraIdleAnim[256];   // 0x00BDEDF0

float g_AnimSequence_StartDelay = 15.0f;                              // 0x00B79310

// the one sequence manager the race-end game states drive
AnimSequenceManager g_AnimSequence;                                // 0x00B79340

// NoWinnerToShow: the losers' animations play (the condition SetupWinnerAnimations tests): no
// game mode and no winner from the game type's slot 63, or the ApprovalsViewer event (0x1D31179F).
bool AnimSequenceManager::NoWinnerToShow()
{
	if (GetGameMode() == eGameMode_WorldTour && RaceHandler::m_pGameType->Succeeded(-1) == 0)
	{
		return true;
	}
	if (GameConfig_IsApprovalsViewerEvent())
	{
		return true;
	}
	return false;
}

// The racers the sequence shows. In any game mode but the first, the first three finishers; otherwise
// up to five racers people drive, the one who finished highest first.

void AnimSequenceManager::ChooseShownRacers()
{
	const int kMaxRacers = 5;
	const int kShownFinishers = 3;
	const int kNoFinisher = 0xFF;
	const int kNoPosition = 999;

	for (unsigned int i = 0; i < kMaxRacers; ++i)
	{
		m_racers[i] = -1;
	}
	if (GetGameMode() != eGameMode_WorldTour)
	{
		m_racerCount = kShownFinishers;
		for (unsigned int i = 0; i < static_cast<unsigned int>(m_racerCount); ++i)
		{
			if (i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers))
			{
				m_racers[i] = RaceHandler::m_FinalPositions[i].m_racer;
				if (m_racers[i] == kNoFinisher)
				{
					m_racers[i] = -1;
				}
			}
		}
		return;
	}
	int bestPosition = kNoPosition;
	int bestRacer = kNoPosition;
	unsigned int count = 0;
	for (unsigned int racer = 0; racer < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++racer)
	{
		if (RaceHandler::GetCar(racer)->IsUnderAiControl())
		{
			continue;
		}
		const int position = RaceHandler::GetFinalPositionForRacer(racer);
		if (position < bestPosition)
		{
			bestPosition = position;
			bestRacer = racer;
		}
		if (count < kMaxRacers)
		{
			m_racers[count] = racer;
			++count;
		}
	}
	for (unsigned int i = 1; i < count; ++i)
	{
		if (m_racers[i] == bestRacer)
		{
			const int first = m_racers[0];
			m_racers[0] = m_racers[i];
			m_racers[i] = first;
			break;
		}
	}
	m_racerCount = count;
}

void AnimSequenceManager::SetupWinnerVehicles()
{
	const int mode = m_mode;
	for (int i = 0; i < 5; ++i)
	{
		const int index = m_racers[i];
		Racer* const racer = index >= 0 ? RaceHandler::GetCar(index) : 0;
		if (racer != 0)
		{
			if (racer->GetRacerTransformService() != 0)
			{
				racer->GetRacerTransformService()->ClearQueuedTransforms();
			}
			racer->ForceVehicleTransform(static_cast<::eDriveMode>(mode), 0);
			racer->SetIsAlternateVersion(1, 0);
		}
	}
}

void AnimSequenceManager::UpdateRacerAnimations()
{
	for (int slot = 0; slot < kNumRacers; ++slot)
	{
		const int index = m_racers[slot];
		Racer* const racer = index >= 0 ? RaceHandler::GetCar(index) : 0;
		if (racer != 0)
		{
			Animator* const animator = racer->GetVehicleAnimator();
			if (animator != 0)
			{
				animator->Update(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
				if (racer->m_pDriver != 0)
				{
					racer->m_pDriver->UpdateAnimations();
				}
			}
		}
	}
}

void AnimSequenceManager::DisableLosingRacers()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		bool shown = false;
		for (unsigned int k = 0; k < kNumShown; ++k)
		{
			if (i == m_racers[k])
			{
				shown = true;
				break;
			}
		}
		if (shown)
		{
			continue;
		}
		Racer* const racer = RaceHandler::GetCar(i);
		racer->GetVehicleModel(::eVehicleType_Car)->Disable(1, 1);
		racer->GetVehicleModel(::eVehicleType_Boat)->Disable(1, 1);
		racer->GetVehicleModel(::eVehicleType_Plane)->Disable(1, 1);
		racer->GetVehicleModel(::eVehicleType_Transform)->Disable(1, 1);
	}
}

void AnimSequenceManager::SetupWinnerCameraAnims()
{
	if (m_racers[0] < 0)
	{
		return;
	}
	const Racer* const racer = RaceHandler::GetCar(m_racers[0]);
	const bool hasRealAnims = strcmp(racer->m_pRacerInfo->m_pRealAnimationFilePrefix, "(none)") != 0;
	const char* const name = racer->m_characterName.AsChar();
	const char* const* const assets = hasRealAnims ? kRealCameraAssets : kCarCameraAssets;
	SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\AnimSequenceManager.cpp", 0x4C);
	SlDebugPrintf(SlDebugLevel_Info, "AnimSequenceManager::SetupWinnerCameraAnims - %s", name);
	const char* last;
	if (strcmp(name, "teamfortress") == 0)
	{
		sprintf(g_WinnerCameraModel, assets[0], name, "pyro", "pyro");
		sprintf(g_WinnerCameraEndAnim, assets[1], name, name, name, "pyro");
		last = "pyro";
	}
	else
	{
		sprintf(g_WinnerCameraModel, assets[0], name, name, name);
		sprintf(g_WinnerCameraEndAnim, assets[1], name, name, name, name);
		last = name;
	}
	sprintf(g_WinnerCameraIdleAnim, assets[2], name, name, name, last);
}

// ResetSequenceNode: one of the sequence's streams stops, resets and loses its weight.
void AnimSequenceManager::ResetSequenceNode(int index)
{
	if (m_streams[index] != 0)
	{
		m_streams[index]->OnStopTrigger();
		m_streams[index]->OnReset();
		m_streams[index]->m_weight = 0.0f;
	}
}

// The given stream takes over from the current one, at full weight.
void AnimSequenceManager::SwitchToStream(int index)
{
	if (m_streams[index] != 0)
	{
		if (m_pCurrentStream != 0)
		{
			m_pCurrentStream->OnStopTrigger();
			m_pCurrentStream->OnReset();
			m_pCurrentStream->m_weight = 0.0f;
		}
		m_streams[index]->m_weight = 1.0f;
		m_streams[index]->OnTrigger();
		m_pCurrentStream = m_streams[index];
	}
}

void AnimSequenceManager::SetupLoserAnimations()
{
	for (unsigned int k = 0; k < kNumShown; ++k)
	{
		Racer* const racer = RaceHandler::GetCar(m_racers[k]);
		if (racer == 0)
		{
			continue;
		}
		GenHashTable_AnimationHashes anim;
		anim = static_cast<GenHashTable_AnimationHashes>((strcmp(racer->m_characterName.AsChar(), "nights") == 0 || strcmp(racer->m_characterName.AsChar(), "reala") == 0) ? HASH_Anim_Startline_Idle : HASH_AnimStateRaceEndLose);
		Driver* const driver = racer->m_pDriver;
		Animator* animator = racer->GetVehicleAnimator();
		if (animator != 0)
		{
			animator->RequestAnimState(anim, false, true);
		}
		if (driver != 0)
		{
			Driver* const owner = racer->m_pDriver;
			animator = 0;
			if (racer->m_isAlternateVersion == 0)
			{
				animator = owner->GetMyAnimator();
			}
			else if (owner->m_altModel.m_model.Get() != 0)
			{
				animator = &owner->m_altModel.m_animator;
			}
			if (animator != 0)
			{
				animator->RequestAnimState(anim, false, true);
			}
		}
		if (k == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(racer, kVoice_Loser, kVoiceId_Loser, 0x80, 15000);
		}
	}
}

// SetupWinnerAnimations: when the race had a winner (a game mode, or the game type's slot 63 with
// -1) and the event is not the ApprovalsViewer (0x1D31179F), each racer shown plays the winner's animation (the first)
// or the runners-up' on its vehicle and driver (the plane animator for planes), and the winner
// cheers (voice event 0x45, 5000); otherwise the losers' animations play.
void AnimSequenceManager::SetupWinnerAnimations()
{
	if ((GetGameMode() == eGameMode_WorldTour && RaceHandler::m_pGameType->Succeeded(-1) == 0) || (g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer))
	{
		SetupLoserAnimations();
		return;
	}
	for (unsigned int k = 0; k < kNumShown; ++k)
	{
		Racer* const racer = RaceHandler::GetCar(m_racers[k]);
		if (racer == 0)
		{
			continue;
		}
		Animator* const vehicle = racer->GetVehicleAnimator();
		Driver* const driver = racer->m_pDriver;
		Animator* animator = 0;
		if (driver != 0)
		{
			if (racer->m_isAlternateVersion != 0)
			{
				if (driver->m_altModel.m_model.Get() != 0)
				{
					animator = &driver->m_altModel.m_animator;
				}
				else
				{
					animator = 0;
				}
			}
			else
			{
				animator = driver->GetMyAnimator();
			}
		}
		GenHashTable_AnimationHashes anim = HASH_AnimStateRaceEnd;
		if (k > 0)
		{
			anim = HASH_AnimStateRaceEndApplause;
		}
		if (vehicle != 0)
		{
			vehicle->RequestAnimState(anim, false, true);
		}
		if (animator != 0)
		{
			animator->RequestAnimState(anim, false, true);
		}
		if (k == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(racer, 0x45, 5000, 0x80, 15000);
		}
	}
}

void AnimSequenceManager::SetUpEnginesForPodium()
{
	for (int slot = 0; slot < kNumRacers; ++slot)
	{
		if (m_racers[slot] > -1 && RaceHandler::GetCar(m_racers[slot]) != 0)
		{
			RacerAudio* const audio = static_cast<RacerAudio*>(RaceHandler::GetCar(m_racers[slot])->m_services.GetService(ServiceHash_RACERAUDIO));
			if (audio != 0)
			{
				audio->m_podiumMode = 1;
			}
		}
	}
}

void AnimSequenceManager::SetUpEnginesForRace()
{
	for (int slot = 0; slot < kNumRacers; ++slot)
	{
		if (m_racers[slot] > -1 && RaceHandler::GetCar(m_racers[slot]) != 0)
		{
			RacerAudio* const audio = static_cast<RacerAudio*>(RaceHandler::GetCar(m_racers[slot])->m_services.GetService(ServiceHash_RACERAUDIO));
			if (audio != 0)
			{
				audio->m_podiumMode = 0;
			}
		}
	}
}

void AnimSequenceManager::SetRacerPositions()
{
	for (int i = 0; i < 5; ++i)
	{
		const int index = m_racers[i];
		if (index < 0)
		{
			continue;
		}
		Racer* const racer = (RaceHandler::m_ppCar == 0 || index >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[index];
		SlSimdMath::SlMatrix4A orientation;
		SlSimdMath::SlVector4 position;
		const SlSimdMath::SlMatrix4& transform = m_podiumTransforms[i];
		SlSimdMath::SlVec(transform.row[0]).Store(&orientation.r0.X());
		SlSimdMath::SlVec(transform.row[1]).Store(&orientation.r1.X());
		SlSimdMath::SlVec(transform.row[2]).Store(&orientation.r2.X());
		SlSimdMath::SlVec(transform.row[3]).Store(&orientation.r3.X());
		position = SlSimdMath::SlVector4(SlSimdMath::SlVec(transform.row[3]));
		racer->ResetAtTransform(position, orientation.AsMatrix4(), 0, 1, 0, 0);
		const VehicleModel* const model = racer->GetVehicleModel(static_cast<::eVehicleTypes>(racer->GetVehicleModelType()));
		if (model != 0 && model->m_pBody != 0)
		{
			model->m_pBody->SetActive(false);
		}
	}
}

void AnimSequenceManager::Reset()
{
	if (RaceHandler::m_pWorld != 0)
	{
		CameraManager* const cameras = RaceHandler::m_pWorld->m_pCameraManager;
		cameras->SetMayaCameraForViewport(5, 0, 50.0f, 0, 0);
		RaceHandler::m_pWorld->m_pCameraManager->ResetViewportToDefaultCamera(5);
	}
	if (m_camera.Get() != 0)
	{
		m_camera->RemoveFromGraph(1);
		m_camera = static_cast<SeInstanceNode*>(0);
	}
	m_camera = static_cast<SeInstanceNode*>(0);
	m_pAnimator = 0;
	m_pCurrentStream = 0;
	m_streams[0] = 0;
	m_streams[1] = 0;
	m_streamIndex = 0;
	m_state = StateType_Start;
	m_mode = 0;
	m_entered = 0;
	m_racerCount = 0;
	m_needsUpdate = 1;
}

bool AnimSequenceManager::SetPodiumTransforms()
{
	const char* const* const names = GetGameMode() != eGameMode_WorldTour ? kPodiumLocators : kPodiumLocatorsWorldTour;
	SeManagerBase* const manager = SeLocatorManager::ms_pSE_RTTI_SINGLETON;
	for (unsigned int i = 0; i < 5; ++i)
	{
		if (m_racers[i] < 0)
		{
			continue;
		}
		SlSimdMath::SlMatrix4& transform = m_podiumTransforms[i];
		if (GameConfig_IsApprovalsViewerEvent())
		{
			const float step = static_cast<float>(i);
			SlSimdMath::SlMat::Identity().Store(transform);
			transform.row[3] = SlSimdMath::SlVec(step * 1.5f, 0.0f, step * -1.5f, 1.0f);
		}
		else
		{
			const SePtr<SeInstanceTransformNode> locator = SePtr<SeInstanceTransformNode>(manager->FindInstance(names[i])).Get();
			if (locator.Get() == 0)
			{
				return false;
			}
			transform = locator.Get()->m_world;
		}
	}
	return true;
}

AnimSequenceManager::AnimSequenceManager()
{
	m_streamIndex = 0;
	m_state = StateType_Done;
}

void AnimSequenceManager::OnEnter()
{
	m_timer = g_AnimSequence_StartDelay;
	Reset();
	m_state = StateType_Start;
	m_entered = 1;
}

void AnimSequenceManager::OnExit()
{
	if (m_entered != 0)
	{
		m_entered = 0;
		for (int i = 0; i < 5; ++i)
		{
			const int index = m_racers[i];
			Racer* const racer = index >= 0 ? RaceHandler::GetCar(index) : 0;
			if (racer == 0)
			{
				continue;
			}
			const VehicleModel* const model = racer->GetVehicleModel(static_cast<::eVehicleTypes>(racer->GetVehicleModelType()));
			if (model != 0 && model->m_pBody != 0)
			{
				model->m_pBody->SetActive(true);
			}
		}
		if (RaceHandler::m_pWorld != 0)
		{
			CameraManager* const cameras = RaceHandler::m_pWorld->m_pCameraManager;
			cameras->SetMayaCameraForViewport(5, 0, 50.0f, 0, 0);
			RaceHandler::m_pWorld->m_pCameraManager->ResetViewportToDefaultCamera(5);
		}
		if (m_camera.Get() != 0)
		{
			m_camera->RemoveFromGraph(1);
			m_camera = static_cast<SeInstanceNode*>(0);
		}
	}
	SetUpEnginesForRace();
	Reset();
	const unsigned int state = AudioGameSyncs::GetGameState(AudioState_PostRace);
	SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_MixStates), state);
}

// The winner camera: the camera model is instanced on the first shown racer's node; the camera
// nodes below it are gathered (the list is not used); its animator gets the end and the idle
// animation streams, and the main window's Flip3DWindingEnabled is cleared. False when the model, the
// racer, the camera, the animator or the end animation is missing.

bool AnimSequenceManager::CreateCameraAnim(unsigned int)
{
	const SePtr<SeDefinitionEntityNode > model(SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_WinnerCameraModel));
	if (model.Get() == 0)
	{
		return false;
	}
	const int index = m_racers[0];
	if (index < 0 || RaceHandler::m_ppCar == 0 || index >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppCar[index] == 0)
	{
		return false;
	}
	m_camera = model.Get()->Instance("AnimSequenceCamera", RaceHandler::m_ppCar[index]->GetNode().Get(), 1);
	SeGraphNode* const camera = m_camera.Get();
	if (camera == 0)
	{
		return false;
	}
	Se_TPointerArray<SeGraphNode > cameras;
	SeGraphNodeFindVisitor visitor = { &cameras };
	camera->VisitDecendantsThatDeriveFrom(SeInstanceCameraNode::m_SE_RTTI, visitor, 0);
	const SePtr<SeInstanceAnimatorNode > animator(camera->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI));
	if (animator.Get() == 0)
	{
		return false;
	}
	m_pAnimator = animator.Get();
	SeDefinitionNode* const endAnim = SeAnimationManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_WinnerCameraEndAnim).Get();
	if (endAnim == 0 || m_pAnimator == 0)
	{
		return false;
	}
	m_streams[0] = static_cast<SeInstanceAnimationStreamNode*>(endAnim->Instance(0, m_pAnimator, 1).Get());
	SeDefinitionNode* const idleAnim = SeAnimationManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_WinnerCameraIdleAnim).Get();
	if (idleAnim != 0)
	{
		m_streams[1] = static_cast<SeInstanceAnimationStreamNode*>(idleAnim->Instance(0, m_pAnimator, 1).Get());
	}
	const SePtr<SeWindowNode > window(SeWindowManager::GetDefaultWindow().Get());
	if (window.Get() != 0)
	{
		window.Get()->m_bFlip3DWindingEnabled = 0;
	}
	return true;
}

// The winner camera starts (the camera made first when there is none): with an end stream and a
// camera node below the model, both streams reset, the stream to play chosen by whether there is
// a winner to show, the model and the camera node get node flag 4, the stream starts and the
// camera drives the viewport. False when there is no camera or end stream. The racer is unused.

int AnimSequenceManager::StartCameraAnim(unsigned int, unsigned int viewport)
{
	if (m_camera.Get() == 0 && (!CreateCameraAnim(viewport) || m_camera.Get() == 0))
	{
		return 0;
	}
	if (m_streams[0] == 0)
	{
		return 0;
	}
	Se_TPointerArray<SeGraphNode > cameras;
	SeGraphNodeFindVisitor visitor = { &cameras };
	m_camera.Get()->VisitDecendantsThatDeriveFrom(SeInstanceCameraNode::m_SE_RTTI, visitor, 0);
	if (static_cast<int>(cameras.GetSize()) > 0)
	{
		SeInstanceCameraNode* const camera = static_cast<SeInstanceCameraNode*>(cameras[0]);
		if (camera != 0)
		{
			ResetSequenceNode(0);
			ResetSequenceNode(1);
			m_streamIndex = NoWinnerToShow();
			SeNodeBase* const model = m_camera.Get();
			model->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
			camera->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
			SwitchToStream(m_streamIndex);
			RaceHandler::m_pWorld->m_pCameraManager->SetMayaCameraForViewport(viewport, camera, -1.0f, 0, 0);
		}
	}
	return 1;
}

void AnimSequenceManager::UpdateStart()
{
	const unsigned int state = AudioGameSyncs::GetGameState(AudioState_All_Star);
	SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_MixStates), state);
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		if (racer->GetVehicleModel(::eVehicleType_Car) != 0)
		{
			racer->GetVehicleModel(::eVehicleType_Car)->SetLinVelocity(g_SlVector4_Zero);
		}
		racer->StopAllStarPower(1);
		RacerEffects* const effects = static_cast<RacerEffects*>(racer->m_services.GetService(ServiceHash_RACEREFFECTS));
		if (effects != 0)
		{
			effects->DisableAirEffects();
			effects->DisableAllStarEffects();
			effects->DisableLandEffects();
			effects->DisableWaterEffects();
			effects->ResetBoosteffects();
		}
		racer->ResetHandOfGod();
	}
	if (RaceHandler::m_pWorld != 0)
	{
		GameEffectsManager* const manager = RaceHandler::m_pWorld->m_pEffectsManager;
		for (unsigned int i = 0; i < 0x400; ++i)
		{
			GameEffect* const effect = manager->GetEffectAt(i);
			if (effect != 0)
			{
				effect->Stop();
			}
		}
	}
	ChooseShownRacers();
	m_mode = 0;
	if (!SetPodiumTransforms())
	{
		m_state = StateType_Exit;
		return;
	}
	SetupWinnerCameraAnims();
	SetupWinnerVehicles();
	SetupWinnerAnimations();
	SetRacerPositions();
	m_state = StateType_Playing;
	if (!StartCameraAnim(m_racers[0], 5))
	{
		m_state = StateType_Exit;
	}
	DisableLosingRacers();
	SetUpEnginesForPodium();
}

// Only in the modes that have a podium: the start, then the racers until the first stream ends and the second
// takes over, then the exit.
void AnimSequenceManager::OnUpdate()
{
	if (GetGameMode() != eGameMode_WorldTour && GetGameMode() != eGameMode_TimeAttack)
	{
		const bool viewer = g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer;
		if (viewer != true)
		{
			return;
		}
	}
	switch (m_state)
	{
	case StateType_Start:
		UpdateStart();
		break;
	case StateType_Playing:
		UpdateRacerAnimations();
		if (m_pCurrentStream != 0 && m_pCurrentStream->m_playing == 0 && m_streamIndex == 0)
		{
			SwitchToStream(1);
			m_streamIndex = 1;
		}
		break;
	case StateType_Exit:
		OnExit();
		m_state = StateType_Done;
		break;
	}
}
