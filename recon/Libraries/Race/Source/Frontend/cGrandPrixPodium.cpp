// The grand prix podium shown after the last round: the three winners stand on the podium for up to 35
// seconds (or until accept), then the grand prix selection opens. Twelve character records of 0x28 bytes
// (the resource name, then the model node SePtr).
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cGrandPrixPodium.h"
#include "cGrandPrixSelect.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/GameManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/RacingGame/cCharacterLoader.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeWorkspace/Common/SeProject.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/Race/Source/GrandPrixTournament.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUser_Platform.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <stdio.h>
#include <string.h>

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the first frame (the island camera off), the podium scene
	// and characters loading started, waiting for them, the 3d scene set up, the transition finished and the parts on.
	enum
	{
		kPreStep_Begin = 0,
		kPreStep_Load = 1,
		kPreStep_Loading = 2,
		kPreStep_Setup = 3,
		kPreStep_Open = 4
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const float kShowTime = 35.0f;

	const char* gCharacterNodeName = "%s.mb:se_entity_%s.model";       // 0x00B7DB10
	const char* gCarNodeName = "%s_car.mb:";                        // 0x00B7DB14
	const char* gApplauseAnimationName = "applause";                           // 0x00B7DB18

	const char* gPodiumWinAnimationName = "podium_win";                              // 0x00B7DB1C
	const char* gPodiumLoseAnimationName = "podium_lose";                            // 0x00B7DB20
	const char* gLocators[10] = {
		"se_locator_firstplace", "se_locator_secondplace", "se_locator_thirdplace", "se_locator_forthplace",
		"se_locator_fifthplace", "se_locator_sixthplace", "se_locator_seventhplace", "se_locator_eighthplace",
		"se_locator_ninthplace", "se_locator_tenthplace"
	};  // 0x00B7DB24
}

const char* gPodiumFileName = "frontend\\podium\\podium";  // 0x00B7DB08  "frontend\\podium\\podium"
const char* gResourceFileName = "fecharacters\\%s_fe\\%s_fe";  // 0x00B7DB0C  "fecharacters\\%s_fe\\%s_fe"

cGrandPrixPodium::Character::Character()
{
}

cGrandPrixPodium::Character::~Character()
{
}

void cGrandPrixPodium::Update()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	m_timer += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if (m_timer >= kShowTime || (buttons & cFrontEndManager::Button_Accept) != 0)
	{
		EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, 1.0f, eFaderOptions_OverEverything);
		NextState();
	}
}

void cGrandPrixPodium::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		if (GameManager::ms_pSE_RTTI_SINGLETON->m_tournamentRound < 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		}
		m_postUpdateStep = kPostStep_Closing;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished() && EmSumoToolNode::IsFadeActive() == 0)
	{
		EmSumoToolNode::FadeScreen(0, 0, 0, 0, 1.0f, eFaderOptions_OverEverything);
		NextState();
	}
}

void cGrandPrixPodium::Finish()
{
	cGrandPrixSelect* const select = new cGrandPrixSelect();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cGrandPrixSelect", select, 3);
}

// starts loading a racer's front-end model and keeps its resource name in the character
void cGrandPrixPodium::LoadCharacter(cGrandPrixPodium::Character& character, const char* racer)
{
	char name[64];
	sprintf_s(name, sizeof(name), gResourceFileName, racer, racer);
	g_pResourceManager->LoadResource(SlStringT<char>(name), eResourceType_SumoEngine, false);
	character.m_resourceName = name;
}

// unloads the podium and the racers' models
void cGrandPrixPodium::ClearData()
{
	g_pResourceManager->UnloadResource(SlStringT<char>(gPodiumFileName));
	for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
	{
		Character& character = m_characters[i];
		if (character.m_node)
		{
			character.m_node->RemoveFromGraph(1);
		}
		g_pResourceManager->UnloadResource(character.m_resourceName);
	}
	// the front-end lighting is set back
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetLighting(0);
}

cGrandPrixPodium::cGrandPrixPodium()
{
	m_timer = 0.0f;
}

cGrandPrixPodium::~cGrandPrixPodium()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen = 1;
}

// 0x008C7C10 folded into cCharacterLoader::FindDefBySubString on PC (identical code)
SePtr<SeDefinitionNode> cGrandPrixPodium::FindDefBySubString(SeProject* project, const char* text)
{
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&project->m_files.m_count, 0)); ++i)
	{
		SeNodeBase* const node = project->m_files.m_items[i];
		if (node->DerivesFrom(SeDefinitionNode::m_SE_RTTI))
		{
			SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(node);
			if (definition->GetParent() == 0
				&& (node->DerivesFrom(SeDefinitionAnimatorNode::m_SE_RTTI) || node->DerivesFrom(SeDefinitionEntityNode::m_SE_RTTI)))
			{
				const char* const name = node->GetName();
				if (strstr(name, text) != 0)
				{
					return SePtr<SeDefinitionNode>(definition);
				}
			}
		}
	}
	return SePtr<SeDefinitionNode>();
}

// 0x008C7D00 folded into cCharacterLoader::FindDefByTag on PC (identical code)
SePtr<SeDefinitionNode> cGrandPrixPodium::FindDefByTag(SeProject* project, const char* tag)
{
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&project->m_files.m_count, 0)); ++i)
	{
		SeNodeBase* const node = project->m_files.m_items[i];
		if (node->DerivesFrom(SeDefinitionNode::m_SE_RTTI))
		{
			const char* const nodeTag = node->GetTag();
			if (_stricmp(nodeTag, tag) == 0)
			{
				return SePtr<SeDefinitionNode>(static_cast<SeDefinitionNode*>(node));
			}
		}
	}
	return SePtr<SeDefinitionNode>();
}

// A character (or a driver in a car) at its place on the podium, playing an animation of its own
// file: the skeleton entity is hidden, a new stream of the animator starts at full weight.
void cGrandPrixPodium::PlayAnimation(SeProject* project, SeInstanceNode* node, const char* character, const char* animation)
{
	SlStringT<char> skeletonName;
	SlStringT<char> streamName;
	skeletonName.Sprintf("se_entity_%s_skeleton.model", character);
	const SePtr<SeGraphNode> skeleton(node->FindFirstDecendantByPartialName(skeletonName.AsChar()).Get());
	if (skeleton.Get() != 0)
	{
		skeleton.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	streamName.Sprintf("se_anim_stream_%s|%s", character, animation);
	SePtr<SeGraphNode> animator;
	if (node->DerivesFrom(SeInstanceAnimatorNode::m_SE_RTTI) != 0)
	{
		animator = node;
	}
	else
	{
		animator = node->FindFirstDecendantThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI);
	}
	if (animator.Get() == 0)
	{
		return;
	}
	const SePtr<SeDefinitionNode> definition(FindDefByTag(project, streamName.AsChar()).Get());
	if (definition.Get() == 0)
	{
		return;
	}
	const SePtr<SeInstanceNode> instance(definition->Instance(0, static_cast<SeInstanceNode*>(animator.Get()), 1).Get());
	SeInstanceAnimationStreamNode* const stream = static_cast<SeInstanceAnimationStreamNode*>(instance.Get());
	if (stream != 0)
	{
		stream->Stop();
		stream->m_weight = 1.0f;
		stream->m_playLooped = 1;
		stream->OnTrigger();
	}
}

// A car at the locator and, unless told not to, its driver at the driver's locator in it applauding.
void cGrandPrixPodium::AttachCar(int, int, void*, Character* record, const char* driverFile, const char* carName, const char* character, const char* locator,
	const char* driverLocator, int noDriver)
{
	const ResourceData* const resource = g_pResourceManager->GetResource(record->m_resourceName);
	SeProject* const project = resource != 0 ? static_cast<SeProject*>(resource->m_data) : 0;
	if (project == 0)
	{
		return;
	}
	SlStringT<char> carPath;
	carPath.Sprintf(gCarNodeName, carName);
	const SePtr<SeDefinitionNode> carDefinition(FindDefBySubString(project, carPath.AsChar()).Get());
	if (carDefinition.Get() == 0)
	{
		return;
	}
	const SePtr<SeNodeBase> root(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
	const SePtr<SeGraphNode> parent(static_cast<SeGraphNode*>(root.Get())->FindFirstDecendantByPartialName(locator).Get());
	const SePtr<SeInstanceNode> car(carDefinition->Instance(0, static_cast<SeInstanceNode*>(parent.Get()), 1).Get());
	record->m_node = SePtr<SeGraphNode>(car.Get());
	if (car.Get() == 0 || noDriver != 0)
	{
		return;
	}
	SlStringT<char> driverPath;
	driverPath.Sprintf(gCharacterNodeName, driverFile, character);
	const SePtr<SeDefinitionNode> driverDefinition(FindDefBySubString(project, driverPath.AsChar()).Get());
	if (driverDefinition.Get() == 0)
	{
		return;
	}
	const SePtr<SeGraphNode> seat(car->FindFirstDecendantByPartialName(driverLocator).Get());
	if (seat.Get() == 0)
	{
		return;
	}
	const SePtr<SeInstanceNode> driver(driverDefinition->Instance(0, static_cast<SeInstanceNode*>(seat.Get()), 1).Get());
	if (carName != 0)
	{
		PlayAnimation(project, driver.Get(), character, gApplauseAnimationName);
	}
}

// A character at the locator, playing its podium animation.
void cGrandPrixPodium::AttachCharacter(int, int, void*, Character* record, const char* file, const char* entity, const char* character, const char* locator, const char* animation)
{
	const ResourceData* const resource = g_pResourceManager->GetResource(record->m_resourceName);
	SeProject* const project = resource != 0 ? static_cast<SeProject*>(resource->m_data) : 0;
	if (project == 0)
	{
		return;
	}
	SlStringT<char> path;
	path.Sprintf(gCharacterNodeName, file, entity);
	const SePtr<SeDefinitionNode> definition(FindDefBySubString(project, path.AsChar()).Get());
	if (definition.Get() == 0)
	{
		return;
	}
	const SePtr<SeNodeBase> root(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
	const SePtr<SeGraphNode> parent(static_cast<SeGraphNode*>(root.Get())->FindFirstDecendantByPartialName(locator).Get());
	const SePtr<SeInstanceNode> instance(definition->Instance(0, static_cast<SeInstanceNode*>(parent.Get()), 1).Get());
	record->m_node = SePtr<SeGraphNode>(instance.Get());
	if (file != 0)
	{
		PlayAnimation(project, instance.Get(), character, animation);
	}
}

void cGrandPrixPodium::Setup3dScene()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayCameraAnimation("se_entity_podium_cam", "se_animator_podium_cam", "se_camera_podium_cam", "podiumsequence", true);
	char unused[16];
	for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
	{
		const int index = GrandPrixTournament::GetRacerInPosition(i);
		const int driverType = GameManager::m_GameConfig.m_driverTypes[index];
		const RacerInfo* const info = GameManager::m_GameConfig.m_pRacerInfo[index];
		int isUser = 0;
		int userValue = 0;
		if (driverType != EControlType_AI && driverType != EControlType_RemoteAI && driverType != EControlType_Remote)
		{
			isUser = 1;
			userValue = static_cast<int>(SumoPlatform::GetInstance()->m_userManager.GetUser(driverType)->m_pImpl->m_pad);
		}
		const char* file = info->m_pCharacterMayaFile;
		const char* entity = info->m_pCharacterEntity;
		const char* character = entity;
		bool realCharacter = false;
		if (strcmp("reala", file) == 0)
		{
			file = entity = character = "realreala";
			realCharacter = true;
		}
		if (strcmp("nights", file) == 0)
		{
			file = entity = character = "realnights";
			realCharacter = true;
		}
		const int noDriver = strcmp("segabot", file) == 0;
		if (i < 3 || realCharacter)
		{
			if (i == 0)
			{
				AttachCharacter(isUser, userValue, unused, &m_characters[i], file, entity, character, gLocators[i], gPodiumWinAnimationName);
			}
			else
			{
				AttachCharacter(isUser, userValue, unused, &m_characters[i], file, entity, character, gLocators[i], gPodiumLoseAnimationName);
			}
		}
		else
		{
			AttachCar(isUser, userValue, unused, &m_characters[i], info->m_pCharacterMayaFile, info->m_pName, info->m_pCharacterEntity,
				gLocators[i], info->m_pAttachPlayerToCar, noDriver);
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetLighting(61);
}

// The podium and the racers' files load, the scene is set up, then the jingle and the music start
// and the menus listen for the accept.
void cGrandPrixPodium::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Begin)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(true);
		m_preUpdateStep = kPreStep_Load;
	}
	else if (m_preUpdateStep == kPreStep_Load)
	{
		g_pResourceManager->LoadResource(SlStringT<char>(gPodiumFileName), eResourceType_SumoEngine, false);
		for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
		{
			const int index = GrandPrixTournament::GetRacerInPosition(i);
			LoadCharacter(m_characters[i], GameManager::m_GameConfig.m_pRacerInfo[index]->m_pName);
		}
		m_preUpdateStep = kPreStep_Loading;
	}
	else if (m_preUpdateStep == kPreStep_Loading)
	{
		if (g_pResourceManager->IsLoading(SlStringT<char>(gPodiumFileName)) != 0)
		{
			return;
		}
		for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
		{
			if (g_pResourceManager->IsLoading(m_characters[i].m_resourceName) != 0)
			{
				return;
			}
		}
		m_preUpdateStep = kPreStep_Setup;
	}
	else if (m_preUpdateStep == kPreStep_Setup)
	{
		Setup3dScene();
		m_preUpdateStep = kPreStep_Open;
	}
	else if (m_preUpdateStep == kPreStep_Open)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayJingle(SlAudio_Wwise::GetIDFromString("Play_jing_Game_Complete"), OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_MainMenu, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(kFullScreenArea, cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button,
			TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		NextState();
	}
}
