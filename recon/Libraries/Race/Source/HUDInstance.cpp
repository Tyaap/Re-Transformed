#include "HUDInstance.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "EControlTypes.h"
#include "CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/SeSumoTool/SumoToolEm/SiffRenderer.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_FramePositions.h"
#include "World.h"
#include "DisplayListNode.h"
#include "HUDManager.h"
#include "HUDObject.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlCore/Common/SlColour.h"
#include "SmoVector2.h"
#include "WarningIndicatorParams.h"
#include "ToolSceneManager.h"
#include "HUDObject_GMBadnickHealth.h"
#include "HUDObject_GMBattle.h"
#include "HUDObject_GMCentralTextString.h"
#include "HUDObject_GMChao.h"
#include "HUDObject_GMChickenLegBoost.h"
#include "HUDObject_GMChickenLegHealth.h"
#include "HUDObject_GMDRCReticule.h"
#include "HUDObject_GMDriftScore.h"
#include "HUDObject_GMEliminated.h"
#include "HUDObject_GMHealthBar.h"
#include "HUDObject_GMPlayerHealth.h"
#include "HUDObject_GMRevive.h"
#include "HUDObject_GMRingRace.h"
#include "HUDObject_GMShinobi.h"
#include "HUDObject_GMTimeAttack.h"
#include "HUDObject_GMTimeAttackWT.h"
#include "HUDObject_GMTimer.h"
#include "HUDObject_GMVersusBar.h"
#include "HUDObject_GMVersusScore.h"
#include "HUDObject_HomingBoltReticule.h"
#include "HUDObject_HomingReticule.h"
#include "HUDObject_NameTagGroup.h"
#include "HUDObject_NavTagGroup.h"
#include "HUDObject_PlaceholderText.h"
#include "HUDObject_Position.h"
#include "HUDObject_PowerUp.h"
#include "HUDObject_Reticule.h"
#include "HUDObject_ScoringMoveText.h"
#include "HUDObject_StarBar.h"
#include "HUDObject_SuperSnazzyText.h"
#include "HUDObject_Tutorial.h"
#include "HUDObject_WarningIndicator.h"
#include "TabletObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Racer.h"
#include "User.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "TabletSetup.h"
#include "HUDSetup.h"
#include "GameDatabase.h"
#include "HUDObject_LetterBox.h"
#include "HUDObject_MiniMap.h"
#include "HUDObject_TabletPause.h"
#include "HUDObject_TabletWeaponBack.h"
#include "HUDObject_TabletWeaponForward.h"
#include "SeCore/Common/SePtrBase.h"
#include "SeCore/Common/SeCreateNode.h"
#include "HUD_functions.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "CarRaceStats.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "GenHashTable_HUDHashes.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlRender/Common/SlRendererStatics.h"
#include "VehicleAudioTweaks.h"
#include <math.h>
#include <string.h>
#include <float.h>

namespace
{
	// the states (m_mode); Guessed: the names, from Update / Reset / OnTransform
	enum HudState
	{
		kHudState_TransitionIn,
		kHudState_Transforming,
		kHudState_Hidden,
		kHudState_Running
	};
	const float kNoTimer = FLT_MAX;

	const int kSndCat_Hud = 7;              // the sound category of the lap jingles
}

extern const unsigned int g_HUD_ElementFlags[HUD::HUDElement_Count] = {
	HUD::HUDElementFlag_Position, HUD::HUDElementFlag_MiniMap, HUD::HUDElementFlag_PowerUp,
	HUD::HUDElementFlag_StarBar, HUD::HUDElementFlag_AirReticules, HUD::HUDElementFlag_LaserReticule,
	HUD::HUDElementFlag_Reticule, HUD::HUDElementFlag_HomingReticule, HUD::HUDElementFlag_HomingBolt,
	HUD::HUDElementFlag_SmallAirReticule, HUD::HUDElementFlag_WarningIndicator, HUD::HUDElementFlag_NameTags,
	HUD::HUDElementFlag_NavTags, HUD::HUDElementFlag_PlaceholderText, HUD::HUDElementFlag_ModeElements,
	HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements,
	HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements,
	HUD::HUDElementFlag_CentralText, HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements,
	HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements,
	HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements,
	HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements,
	HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements,
	HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_ModeElements, HUD::HUDElementFlag_TabletControls,
	HUD::HUDElementFlag_TabletControls, HUD::HUDElementFlag_TabletRearView, HUD::HUDElementFlag_TouchControls,
	HUD::HUDElementFlag_TabletControls, HUD::HUDElementFlag_TouchControls, HUD::HUDElementFlag_TiltControls,
	HUD::HUDElementFlag_TiltControls
};  // 0x009F9350  each HUD element's flag

int HUD::HUDManager::EnableTransforms;  // 0x00BD0BA4

SE_RTTI* HUD::DisplayListNode::GetSE_RTTI() const
{
	return &HUD::DisplayListNode::m_SE_RTTI;
}

SE_RTTI* HUD::DisplayListNode::GetSE_RTTIPtr() const
{
	return &HUD::DisplayListNode::m_SE_RTTI;
}

int HUD::DisplayListNode::GetManagerListVisible()
{
	return HUD::DisplayListNode::m_SE_RTTI.m_managerListVisible;
}

unsigned int HUD::DisplayListNode::GetMetaFileSerialise() const
{
	return HUD::DisplayListNode::m_SE_RTTI.m_metaFileSerialise;
}

void HUD::DisplayListNode::SetMetaFileSerialise(unsigned int serialise)
{
	HUD::DisplayListNode::m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* HUD::DisplayListNode::GetManager() const
{
	SeManagerBase** const handle = HUD::DisplayListNode::m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

void HUD::HUDInstance::Show() const
{
	const unsigned int scene = m_sceneHash;
	ToolSceneManager()->ShowScene(scene);
}

void HUD::HUDInstance::Hide() const
{
	const unsigned int scene = m_sceneHash;
	ToolSceneManager()->HideScene(scene);
}

// back to the constructor's state (no transition, no racer, the default layout) and every element reset
void HUD::HUDInstance::Reset()
{
	m_transitionTimer = FLT_MAX;
	m_mode = kHudState_Hidden;
	m_pRacer = 0;
	m_driveModeLayout = 0;
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		if (m_elements[i] != 0)
		{
			m_elements[i]->Reset();
		}
	}
}

// the active elements are shown
void HUD::HUDInstance::Setup(unsigned int)
{
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		HUD::HUDObject* const element = m_elements[i];
		if (element != 0 && element->m_on != 0)
		{
			element->Show(1);
		}
	}
}

void HUD::HUDInstance::HideElements(unsigned int mask)
{
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		HUD::HUDObject* const element = m_elements[i];
		if ((g_HUD_ElementFlags[i] & mask) != 0 && element != 0 && element->m_on != 0)
		{
			element->Hide(1);
		}
	}
}

void HUD::HUDInstance::ShowElements(unsigned int mask)
{
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		HUD::HUDObject* const element = m_elements[i];
		if ((g_HUD_ElementFlags[i] & mask) != 0 && element != 0 && element->m_on != 0)
		{
			element->Show(1);
		}
	}
}

void HUD::HUDInstance::EnableElements(unsigned int mask)
{
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		HUD::HUDObject* const element = m_elements[i];
		if ((g_HUD_ElementFlags[i] & mask) != 0 && element != 0)
		{
			element->Enable();
		}
	}
}

void HUD::HUDInstance::DisableElements(unsigned int mask)
{
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		HUD::HUDObject* const element = m_elements[i];
		if ((g_HUD_ElementFlags[i] & mask) != 0 && element != 0)
		{
			element->Disable();
		}
	}
}

// deletes every element
void HUD::HUDInstance::OnDestroyCleanup(SlRenderContext&, void*)
{
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		delete m_elements[i];
		m_elements[i] = 0;
	}
}

void HUD::HUDInstance::StartTransition(unsigned int transition)
{
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		HUD::HUDObject* const element = m_elements[i];
		if (element != 0 && element->m_on != 0)
		{
			element->StartTransition(transition);
		}
	}
}

int HUD::HUDInstance::IsTransitionActive() const
{
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		const HUD::HUDObject* const element = m_elements[i];
		if (element != 0 && element->m_on != 0 && element->IsTransitionActive() != 0)
		{
			return 1;
		}
	}
	return 0;
}

void HUD::DisplayListNode::RemoveDisplayList()
{
	RemoveFromGraph(1);
	ToolSceneManager()->RemoveRenderList(m_renderList);
}

HUD::DisplayListNode::~DisplayListNode()
{
}

// The HUD object table helpers: each takes a viewport and a HUD object row and works on that
// row's scene object hash in the object name table (HUDObjectNames.h, a hash per HUD scene).
bool HUD_SetObjectKeyframe(unsigned int viewport, unsigned int object, unsigned int keyA, unsigned int keyB, float time)
{
	const unsigned int hash = g_HUDObjectNames[object].m_hashes[viewport];
	return ToolSceneManager()->SetObjectKeyframeByHash(hash, keyA, keyB, time, true);
}

bool HUD_SetObjectOverrideType(unsigned int viewport, unsigned int object, unsigned int type)
{
	const unsigned int hash = g_HUDObjectNames[object].m_hashes[viewport];
	return ToolSceneManager()->SetOverrideType(hash, static_cast<OverrideType>(type));
}

CurrentKeyFrameState* HUD_GetObjectState(unsigned int viewport, unsigned int object)
{
	const unsigned int hash = g_HUDObjectNames[object].m_hashes[viewport];
	return ToolSceneManager()->GetObjectState(hash);
}

CObjectEntry* HUD_GetSumoObject(unsigned int viewport, unsigned int object)
{
	const unsigned int hash = g_HUDObjectNames[object].m_hashes[viewport];
	return ToolSceneManager()->GetSumoObject(hash);
}

// scales a position given in thousandths by the size of the racer's viewport
void HUD_ScaleToRacerViewport(unsigned int, float* x, float* y, const Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	const SePtr<SeWindowNode> viewport(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(racer).Get());
	const SeWindowNode* const window = viewport.Get();
	if (window != 0)
	{
		const float width = window->m_rect.m_width / 1000.0f;
		const float height = window->m_rect.m_height / 1000.0f;
		// (not in the original: in the units of the view's part of the HUD's 16:9 area)
		const SiffScreenFit::Fit fit = SiffScreenFit::ForView(width, height);
		*x = SiffScreenFit::FromScreen(*x * width, fit.m_x);
		*y = SiffScreenFit::FromScreen(*y * height, fit.m_y);
	}
}

// sets the texture of a row's scene object and returns the scene manager's result
int HUD::SetObjectTextureByRow(unsigned int viewport, unsigned int object, unsigned int texture)
{
	const unsigned int hash = g_HUDObjectNames[object].m_hashes[viewport];
	return EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetNewTexture(hash, texture);
}

int HUD::DisplayListNode::OnCreatedObjectFromFile()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	return 1;
}

void HUD::DisplayListNode::CreateDisplayList(const char* name, unsigned int viewport, unsigned int atHead)
{
	SlStringT<char> text;
	text.Sprintf("%s%u", name, viewport);
	const unsigned int list = Hash(text.AsChar());
	m_renderList = list;
	text.Sprintf("%s_%u_%u", name, viewport, list);
	static_cast<SeNodeBase*>(this)->SetUidName(text.AsChar(), 1);
	const bool onTop = g_SlDisplay_isWidescreen != 1;
	ToolSceneManager()->AddRenderList(m_renderList, 0.0f, 0.0f, false, onTop);
	m_viewportMask = 1u << viewport;
	const SePtr<SeGraphNode> node(this);
	if (atHead == 0)
	{
		static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get())->AddChildTail(node);
	}
	else
	{
		static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get())->AddChildHead(node);
	}
}

// every active element hears StartTransition(0) and the instance waits for the
// racer's transform.
void HUD::HUDInstance::OnTransform(Racer& racer)
{
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		HUD::HUDObject* const element = m_elements[i];
		if (element != 0 && element->m_on != 0)
		{
			element->StartTransition(0);
		}
	}
	m_mode = kHudState_Transforming;
	m_pRacer = &racer;
}

// the final lap / next lap animation and sound, and the lap number for the instance's lap display (HUD message 2)
void HUD::HUDInstance::OnLapComplete(Racer& racer)
{
	RacerStats* const stats = racer.m_pRacerStats;
	if (stats == 0 || (racer.m_statusController.m_activeStatusMask & status_Ghost) != 0)
	{
		return;
	}
	if (stats->m_numLaps <= stats->m_currentLap)
	{
		return;
	}
	if (stats->m_currentLap == stats->m_numLaps - 1)
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_LAP_FINAL].m_hashes[m_viewport],
		HUDHash_ANIM_ON_START, HUDHash_ANIM_OFF_END,
			PLAYBACK_LINEAR, true);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LapFinal, RaceHandler::m_pWorld->m_pAudioManager->Get2DOutputIndexFromRacer(&racer, kSndCat_Hud));
	}
	else if (!RaceHandler::GetIsFinished(racer.m_index))
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_LAPS].m_hashes[m_viewport],
		HUDHash_ANIM_ON_START, HUDHash_ANIM_OFF_END,
			PLAYBACK_LINEAR, true);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Lap, RaceHandler::m_pWorld->m_pAudioManager->Get2DOutputIndexFromRacer(&racer, kSndCat_Hud));
	}
	if (!RaceHandler::GetIsFinished(racer.m_index))
	{
		HUD::MsgParam lap;
		lap.m_int = stats->m_currentLap;
		HandleMessage(HUD::HUD_MSG_LAP_START, &lap, 1);
	}
}

bool HUD_SetObjectText(unsigned int viewport, unsigned int object, unsigned int text)
{
	const unsigned int hash = g_HUDObjectNames[object].m_hashes[viewport];
	return ToolSceneManager()->ChangeTextObjectString(hash, text) != 0;
}

// The display list node draws its render list when the active window's mask has one of its bits.
void HUD::DisplayListNode::OnRender()
{
	if ((m_viewportMask & SeWindowManager::ms_pActiveWindow->m_renderMask) != 0)
	{
		SiffRenderer::BeginFrame(0, false);
		SumoToolFrame_BeginDraw();  // not in the original (ST_FramePositions.h)
		ToolSceneManager()->RenderList(m_renderList, true, true);
		SumoToolFrame_EndDraw();
	}
}

// the instance's scene killed and its display list taken out of the graph and the scene manager
void HUD::HUDInstance::Destroy()
{
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->KillScene(m_sceneHash);
	HUD::DisplayListNode* const node = m_displayList.Get();
	if (node != 0)
	{
		node->RemoveFromGraph(1);
		ToolSceneManager()->RemoveRenderList(node->m_renderList);
		m_displayList = static_cast<HUD::DisplayListNode*>(0);
	}
}

// a viewport's HUD: no elements yet, hidden, the scene hash unset (HUDHash_None)
HUD::HUDInstance::HUDInstance(unsigned int viewport)
{
	m_transitionTimer = FLT_MAX;
	m_viewport = viewport;
	m_transitionDelay = 0.5f;
	m_mode = kHudState_Hidden;
	m_pRacer = 0;
	m_driveModeLayout = 0;
	m_sceneHash = HUDHash_None;
	memset(m_elements, 0, sizeof(m_elements));
}

HUD::HUDInstance::~HUDInstance()
{
}

HUD::DisplayListNode::DisplayListNode()
{
	m_renderList = 0;
	m_viewportMask = 0;
}

void HUD::HUDInstance::HandleMessage(HUD::MsgID id, const HUD::MsgParam* params, unsigned int count)
{
	const int mode = m_mode;
	switch (id)
	{
	case HUD::HUD_MSG_POSITION_SET:
	{
		HUD::HUDObject_Position* const position = static_cast<HUD::HUDObject_Position*>(m_elements[HUDElement_Position]);
		if (position != 0 && position->m_on != 0)
		{
			position->SetPosition(params[0].m_int + 1);
		}
		HUD::HUDObject_GMBattle* const battle = static_cast<HUD::HUDObject_GMBattle*>(m_elements[HUDElement_Battle]);
		if (battle != 0 && battle->m_on != 0)
		{
			battle->SetPosition(params[0].m_int + 1);
		}
		break;
	}
	case HUD::HUD_MSG_LAP_PROGRESS_SET:
	{
		HUD::HUDObject_Position* const position = static_cast<HUD::HUDObject_Position*>(m_elements[HUDElement_Position]);
		if (position != 0 && position->m_on != 0)
		{
			position->SetLapProgress(params[0].m_int + 1, params[1].m_float);
		}
		HUD::HUDObject_GMBattle* const battle = static_cast<HUD::HUDObject_GMBattle*>(m_elements[HUDElement_Battle]);
		if (battle != 0 && battle->m_on != 0)
		{
			battle->SetLap(params[0].m_int + 1);
		}
		break;
	}
	case HUD::HUD_MSG_LAP_START:
	{
		HUD::HUDObject_Position* const position = static_cast<HUD::HUDObject_Position*>(m_elements[HUDElement_Position]);
		if (position != 0 && position->m_on != 0)
		{
			position->StartNewLap(params[0].m_int + 1);
		}
		break;
	}
	case HUD::HUD_MSG_PRIMARY_WEAPON_SET:
	{
		HUD::HUDObject_PowerUp* const powerUp = static_cast<HUD::HUDObject_PowerUp*>(m_elements[HUDElement_PowerUp]);
		if (powerUp != 0 && powerUp->m_on != 0)
		{
			powerUp->SetPrimaryWeapon(params[0].m_int, params[1].m_int, params[2].m_int);
		}
		break;
	}
	case HUD::HUD_MSG_SECONDARY_WEAPON_SET:
	{
		HUD::HUDObject_PowerUp* const powerUp = static_cast<HUD::HUDObject_PowerUp*>(m_elements[HUDElement_PowerUp]);
		if (powerUp != 0 && powerUp->m_on != 0)
		{
			powerUp->SetSecondaryWeapon(params[0].m_int, params[1].m_int);
		}
		break;
	}
	case HUD::HUD_MSG_POWERUP_SHOW:
	{
		HUD::HUDObject* const powerUp = m_elements[HUDElement_PowerUp];
		if (powerUp != 0 && powerUp->m_on != 0)
		{
			powerUp->Show(1);
		}
		break;
	}
	case HUD::HUD_MSG_POWERUP_HIDE:
	{
		HUD::HUDObject* const powerUp = m_elements[HUDElement_PowerUp];
		if (powerUp != 0 && powerUp->m_on != 0)
		{
			powerUp->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_POWERUP_SHOW_ICON:
	{
		HUD::HUDObject_PowerUp* const powerUp = static_cast<HUD::HUDObject_PowerUp*>(m_elements[HUDElement_PowerUp]);
		if (powerUp != 0 && powerUp->m_on != 0)
		{
			powerUp->ShowPowerUP(1);
		}
		break;
	}
	case HUD::HUD_MSG_POWERUP_OVERRIDE_WEAPON:
	{
		HUD::HUDObject_PowerUp* const powerUp = static_cast<HUD::HUDObject_PowerUp*>(m_elements[HUDElement_PowerUp]);
		if (powerUp != 0 && powerUp->m_on != 0)
		{
			powerUp->OverrideWeapon(params[0].m_int, params[1].m_int);
		}
		break;
	}
	case HUD::HUD_MSG_MESSAGE_TEXT:
		// a message line: in the game mode's text (kind 2) or the HUD manager's queue (kind 1)
		if (count == 5)
		{
			if (params[1].m_int == 2)
			{
				Racer* car;
				if (RaceHandler::m_pGameType != 0 && (car = RaceHandler::GetCarForViewport(m_viewport)) != 0)
				{
					SlStringT<char> text(params[2].m_string);
					text.SetToUpper();
					RaceHandler::m_pGameType->ShowMessageText(text.AsChar(), 1.5f, car->m_index, 0, 0, 1);
				}
			}
			else if (params[1].m_int == 1)
			{
				const HUD::MsgParam message[2] = { HUD::MsgParam(params[2].m_string), HUD::MsgParam(1.5f) };
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SCORING_MOVE_QUEUE, m_viewport, message, 2);
			}
		}
		break;
	case HUD::HUD_MSG_STAR_BAR_ENABLE:
	{
		HUD::HUDObject_StarBar* const bar = static_cast<HUD::HUDObject_StarBar*>(m_elements[HUDElement_StarBar]);
		if (bar != 0 && bar->m_on != 0)
		{
			bar->EnableStarPower();
		}
		break;
	}
	case HUD::HUD_MSG_STAR_BAR_ACTIVATE:
	{
		HUD::HUDObject_StarBar* const bar = static_cast<HUD::HUDObject_StarBar*>(m_elements[HUDElement_StarBar]);
		if (bar != 0 && bar->m_on != 0)
		{
			if (count == 1)
			{
				bar->ActivateStarPower(params[0].m_float);
			}
		}
		break;
	}
	case HUD::HUD_MSG_STAR_BAR_DEACTIVATE:
	{
		HUD::HUDObject_StarBar* const bar = static_cast<HUD::HUDObject_StarBar*>(m_elements[HUDElement_StarBar]);
		if (bar != 0 && bar->m_on != 0)
		{
			bar->DeactivateStarPower();
		}
		break;
	}
	case HUD::HUD_MSG_STAR_BAR_FIRE_ALL:
		static_cast<HUD::HUDObject_StarBar*>(m_elements[HUDElement_StarBar])->FireAllStar();
		break;
	case HUD::HUD_MSG_STAR_BAR_RELOAD_ALL:
		static_cast<HUD::HUDObject_StarBar*>(m_elements[HUDElement_StarBar])->ReloadAllStar();
		break;
	case HUD::HUD_MSG_AIR_RETICULE_LOCK_STAGE:
		// the air reticule's charge steps
		if (m_elements[HUDElement_AirReticules] != 0 && m_elements[HUDElement_AirReticules]->m_on != 0)
		{
			switch (params[0].m_int)
			{
			case 1:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_BOOST_BAR].m_hashes[m_viewport], HUDHash_POS_1_START, HUDHash_POS_1_END, PLAYBACK_LINEAR, true);
				break;
			case 2:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_BOOST_BAR].m_hashes[m_viewport], HUDHash_POS_2_START, HUDHash_POS_2_END, PLAYBACK_LINEAR, true);
				break;
			case 3:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_BOOST_BAR].m_hashes[m_viewport], HUDHash_POS_3_START, HUDHash_POS_3_END, PLAYBACK_LINEAR, true);
				break;
			case 4:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_BOOST_BAR].m_hashes[m_viewport], HUDHash_POS_4_START, HUDHash_POS_4_END, PLAYBACK_LINEAR, true);
				break;
			case 5:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_BOOST_BAR].m_hashes[m_viewport], HUDHash_POS_5_START, HUDHash_LOOP_START, HUDHash_LOOP_END, PLAYBACK_LINEAR, -1, true);
				break;
			}
		}
		break;
	case HUD::HUD_MSG_AIR_RETICULE_UNLOCK_STAGE:
		if (m_elements[HUDElement_AirReticules] != 0 && m_elements[HUDElement_AirReticules]->m_on != 0)
		{
			switch (params[0].m_int)
			{
			case 0:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_BOOST_BAR].m_hashes[m_viewport], HUDHash_POS_1_END, HUDHash_KEYFRAME_1, PLAYBACK_LINEAR, true);
				break;
			case 1:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_BOOST_BAR].m_hashes[m_viewport], HUDHash_POS_2_END, HUDHash_POS_1_END, PLAYBACK_LINEAR, true);
				break;
			case 2:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_BOOST_BAR].m_hashes[m_viewport], HUDHash_POS_3_END, HUDHash_POS_2_END, PLAYBACK_LINEAR, true);
				break;
			case 3:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_BOOST_BAR].m_hashes[m_viewport], HUDHash_POS_4_END, HUDHash_POS_3_END, PLAYBACK_LINEAR, true);
				break;
			case 4:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_BOOST_BAR].m_hashes[m_viewport], HUDHash_POS_5_END, HUDHash_POS_4_END, PLAYBACK_LINEAR, true);
				break;
			}
		}
		break;
	case HUD::HUD_MSG_LASER_HEAT_SET:
	{
		// the laser's heat
		const float heat = params[0].m_float;
		if (m_elements[HUDElement_LaserReticule] != 0 && m_elements[HUDElement_LaserReticule]->m_on != 0)
		{
			HUD_SetObjectKeyframe(m_viewport, HUD::HUD_OBJ_AMMO_BAR, HUDHash_BAR_ANIM_START, HUDHash_BAR_ANIM_END,
				heat);
		}
		HUD::HUDObject_Reticule* const reticule = static_cast<HUD::HUDObject_Reticule*>(m_elements[HUDElement_Reticule]);
		if (reticule != 0 && reticule->m_on != 0)
		{
			if (heat == 1.0f)
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_AMMO_BAR].m_hashes[m_viewport],
					HUDHash_BAR_FULL_LOOP_START, HUDHash_BAR_FULL_LOOP_START, HUDHash_BAR_FULL_LOOP_END, PLAYBACK_LINEAR, -1, true);
				static_cast<HUD::HUDObject_Reticule*>(m_elements[HUDElement_Reticule])->SetOverheating(1);
			}
			else
			{
				reticule->SetOverheating(0);
			}
		}
		break;
	}
	case HUD::HUD_MSG_LASER_OVERHEAT:
	{
		if (m_elements[HUDElement_LaserReticule] != 0 && m_elements[HUDElement_LaserReticule]->m_on != 0)
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_AMMO_BAR].m_hashes[m_viewport],
				HUDHash_BAR_FULL_LOOP_START, HUDHash_BAR_FULL_LOOP_START, HUDHash_BAR_FULL_LOOP_END, PLAYBACK_LINEAR, -1, true);
		}
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Laser_Overheat", 0,
			RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(EControlType_None, 20));
		HUD::HUDObject_Reticule* const reticule = static_cast<HUD::HUDObject_Reticule*>(m_elements[HUDElement_Reticule]);
		if (reticule != 0 && reticule->m_on != 0)
		{
			reticule->SetOverheating(1);
		}
		break;
	}
	case HUD::HUD_MSG_SOUND_LASER_DRY_FIRE:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Laser_DryFire", 0, 0);
		break;
	case HUD::HUD_MSG_SOUND_LASER_HIT:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_HUD_LaserHit", 0, 0);
		break;
	case HUD::HUD_MSG_SOUND_AIR_LOCK_LOCKED:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_AirLock_Locked", 0, 0);
		break;
	case HUD::HUD_MSG_SOUND_AIR_LOCK_HIGHLIGHT:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_AirLock_HighLight", 0, 0);
		break;
	case HUD::HUD_MSG_NAME_TAGS_SET_PARAMS:
	{
		HUD::HUDObject_NameTagGroup* const tags = static_cast<HUD::HUDObject_NameTagGroup*>(m_elements[HUDElement_NameTags]);
		if (tags != 0 && tags->m_on != 0)
		{
			if (params != 0 && params[0].m_pNameTag != 0)
			{
				tags->SetParams(params[0].m_pNameTag, params[1].m_int);
			}
		}
		break;
	}
	case HUD::HUD_MSG_NAV_TAGS_SET_PARAMS:
	{
		HUD::HUDObject_NavTagGroup* const tags = static_cast<HUD::HUDObject_NavTagGroup*>(m_elements[HUDElement_NavTags]);
		if (tags != 0 && tags->m_on != 0)
		{
			if (params != 0 && params[0].m_pNavTags != 0)
			{
				tags->SetParams(params[0].m_pNavTags, params[1].m_int);
			}
		}
		break;
	}
	case HUD::HUD_MSG_NAME_TAGS_HIDE:
	{
		HUD::HUDObject* const tags = m_elements[HUDElement_NameTags];
		if (tags != 0 && tags->m_on != 0)
		{
			tags->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_NAV_TAGS_HIDE:
	{
		HUD::HUDObject* const tags = m_elements[HUDElement_NavTags];
		if (tags != 0 && tags->m_on != 0)
		{
			tags->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_NAME_TAGS_SHOW:
	{
		HUD::HUDObject* const tags = m_elements[HUDElement_NameTags];
		if (tags != 0 && tags->m_on != 0)
		{
			tags->Show(1);
		}
		break;
	}
	case HUD::HUD_MSG_NAV_TAGS_SHOW:
	{
		HUD::HUDObject* const tags = m_elements[HUDElement_NavTags];
		if (tags != 0 && tags->m_on != 0)
		{
			tags->Show(1);
		}
		break;
	}
	case HUD::HUD_MSG_WARNING_SET_MARKER:
		// the incoming markers (0x5C-byte blocks) and the lock on
		if (m_elements[HUDElement_WarningIndicator] != 0 && m_elements[HUDElement_WarningIndicator]->m_on != 0)
		{
			const unsigned int markers = static_cast<unsigned int>(params[1].m_int);
			const HUD::WarningIndicatorParams* block = params[0].m_pMarkers;
			for (unsigned int i = 0; i < markers; ++i)
			{
				static_cast<HUD::HUDObject_WarningIndicator*>(m_elements[HUDElement_WarningIndicator])->SetParams(block, static_cast<int>(i));
				++block;
			}
			static_cast<HUD::HUDObject_WarningIndicator*>(m_elements[HUDElement_WarningIndicator])->SetLockOn(params[2].m_int,
				params[3].m_float, params[4].m_float, params[5].m_float, params[6].m_pRacer);
		}
		break;
	case HUD::HUD_MSG_RETICULE_SHOW:
		if (params != 0)
		{
			HUD::HUDObject_Reticule* const reticule = static_cast<HUD::HUDObject_Reticule*>(m_elements[HUDElement_Reticule]);
			if (reticule != 0 && reticule->m_on != 0 && mode == kHudState_Running)
			{
				static_cast<HUD::HUDObject*>(reticule)->Show(1);
				reticule->SetPosition(params[0].m_float, params[1].m_float);
				static_cast<HUD::HUDObject_Reticule*>(m_elements[HUDElement_Reticule])->SetHasTarget(params[2].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_SMALL_AIR_RETICULE_SHOW:
		// the small air reticule over a target (green, or red without a lock)
		if (m_elements[HUDElement_SmallAirReticule] != 0 && m_elements[HUDElement_SmallAirReticule]->m_on != 0 && params != 0 && mode == kHudState_Running)
		{
			const int locked = params[3].m_int;
			float x = params[0].m_float * 0.001f;
			float y = params[1].m_float * 0.001f;
			HUD_ScaleToRacerViewport(m_viewport, &x, &y, params[2].m_pRacer);
			m_elements[HUDElement_SmallAirReticule]->Show(1);
			m_elements[HUDElement_SmallAirReticule]->SetPosition(x, y);
			SumoTool_ShowBesideArea(g_HUDObjectNames[m_elements[HUDElement_SmallAirReticule]->m_eObjectID].m_hashes[m_viewport]);  // not in the original
			CurrentKeyFrameState* const state = HUD_GetObjectState(m_viewport, 23);
			if (state != 0)
			{
				// function-local statics with dynamic init
				const SlColour<0, 1, 2, 3>* colour;
				if (locked != 0)
				{
					static const SlColour<0, 1, 2, 3> k_RED_TARGET(0xFF002AE5u);  // 0x00BC7218
					colour = &k_RED_TARGET;
				}
				else
				{
					static const SlColour<0, 1, 2, 3> s_unlocked(0xFF00FAFAu);  // 0x00BC7214
					colour = &s_unlocked;
				}
				state->m_red = colour->m_v[0];
				state->m_green = colour->m_v[1];
				state->m_blue = colour->m_v[2];
				state->m_scaleX = 1.0f;
				state->m_alpha = colour->m_v[3];
				state->m_scaleY = 1.0f;
				HUD_SetObjectOverrideType(m_viewport, 23, 0xF8);
			}
		}
		break;
	case HUD::HUD_MSG_SMALL_AIR_RETICULE_HIDE:
	{
		HUD::HUDObject* const reticule = m_elements[HUDElement_SmallAirReticule];
		if (reticule != 0 && reticule->m_on != 0)
		{
			reticule->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_RETICULE_HIDE:
	{
		HUD::HUDObject* const reticule = m_elements[HUDElement_Reticule];
		if (reticule != 0 && reticule->m_on != 0)
		{
			reticule->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_HOMING_RETICULE_SET_POSITION:
	{
		HUD::HUDObject_HomingReticule* const reticule = static_cast<HUD::HUDObject_HomingReticule*>(m_elements[HUDElement_HomingReticule]);
		if (reticule != 0 && reticule->m_on != 0)
		{
			if (params != 0 && params[0].m_pReticulePosition != 0 && mode == kHudState_Running)
			{
				reticule->SetPosition(*params[0].m_pReticulePosition);
			}
		}
		break;
	}
	case HUD::HUD_MSG_HOMING_RETICULE_HIDE:
	{
		HUD::HUDObject* const reticule = m_elements[HUDElement_HomingReticule];
		if (reticule != 0 && reticule->m_on != 0)
		{
			reticule->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_HOMING_BOLT_RETICULE_SHOW:
	{
		HUD::HUDObject* const reticule = m_elements[HUDElement_HomingBoltReticule];
		if (reticule != 0 && reticule->m_on != 0)
		{
			const HUD::HomingBoltReticuleParams* const bolt = params != 0 ? params[0].m_pHomingBolt : 0;
			if (bolt != 0)
			{
				reticule->Show(1);
				static_cast<HUD::HUDObject_HomingBoltReticule*>(m_elements[HUDElement_HomingBoltReticule])->SetParams(*bolt);
			}
		}
		break;
	}
	case HUD::HUD_MSG_HOMING_BOLT_RETICULE_HIDE:
	{
		HUD::HUDObject* const reticule = m_elements[HUDElement_HomingBoltReticule];
		if (reticule != 0 && reticule->m_on != 0)
		{
			reticule->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_SOUND_NEW_WEAPON:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_shield_HUD_new_wep", 0, 0);
		break;
	case HUD::HUD_MSG_WRONG_WAY_SHOW:
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_WRONG_WAY].m_hashes[m_viewport],
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
		break;
	case HUD::HUD_MSG_WRONG_WAY_HIDE:
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_WRONG_WAY].m_hashes[m_viewport],
			HUDHash_ANIM_ON_END, HUDHash_ANIM_ON_START, PLAYBACK_LINEAR, true);
		break;
	case HUD::HUD_MSG_WRONG_WAY_RESET:
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_WRONG_WAY].m_hashes[m_viewport],
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_START, PLAYBACK_LINEAR, true);
		break;
	case HUD::HUD_MSG_TUTORIAL_SET_STRING:
		if (params != 0 && m_elements[HUDElement_Tutorial] != 0)
		{
			m_elements[HUDElement_Tutorial]->Enable();
			static_cast<HUD::HUDObject_Tutorial*>(m_elements[HUDElement_Tutorial])->SetString(params[0].m_int, params[1].m_string);
			static_cast<HUD::HUDObject_Tutorial*>(m_elements[HUDElement_Tutorial])->ShowString(params[0].m_int);
			const unsigned int hint = g_HUDObjectNames[HUD::HUD_OBJ_MISSON_POP_UP_ICON].m_hashes[m_viewport];
			ToolSceneManager()->HideObject(hint, true);
		}
		break;
	case HUD::HUD_MSG_TUTORIAL_SHOW_STRING:
		if (params != 0 && count == 1 && m_elements[HUDElement_Tutorial] != 0)
		{
			m_elements[HUDElement_Tutorial]->Enable();
			m_elements[HUDElement_Tutorial]->Show(1);
			static_cast<HUD::HUDObject_Tutorial*>(m_elements[HUDElement_Tutorial])->ShowString(params[0].m_int);
		}
		break;
	case HUD::HUD_MSG_TUTORIAL_HIDE_STRING:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_Tutorial* const tutorial = static_cast<HUD::HUDObject_Tutorial*>(m_elements[HUDElement_Tutorial]);
			if (tutorial != 0 && tutorial->m_on != 0)
			{
				tutorial->HideString(params[0].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_SHOW_ELEMENTS:
		ShowElements(params[0].m_int);
		break;
	case HUD::HUD_MSG_HIDE_ELEMENTS:
		HideElements(params[0].m_int);
		break;
	case HUD::HUD_MSG_ENABLE_ELEMENTS:
		EnableElements(params[0].m_int);
		break;
	case HUD::HUD_MSG_DISABLE_ELEMENTS:
		DisableElements(params[0].m_int);
		break;
	case HUD::HUD_MSG_MODS_ENABLE_GROUP:
		if (static_cast<HUD::HUDObject_ModThing*>(m_elements[HUDElement_Mods]) != 0)
		{
			static_cast<HUD::HUDObject_ModThing*>(m_elements[HUDElement_Mods])->EnableModGroup(params[0].m_int != 0 ? 1u : 0u);
		}
		break;
	case HUD::HUD_MSG_MODS_WAKE_GROUP:
		if (static_cast<HUD::HUDObject_ModThing*>(m_elements[HUDElement_Mods]) != 0)
		{
			static_cast<HUD::HUDObject_ModThing*>(m_elements[HUDElement_Mods])->WakeModGroup(params[0].m_int != 0 ? 1u : 0u);
		}
		break;
	case HUD::HUD_MSG_MODS_SET_GROUP_TEXTURE:
	{
		HUD::HUDObject_ModThing* const mods = static_cast<HUD::HUDObject_ModThing*>(m_elements[HUDElement_Mods]);
		if (mods != 0 && mods->m_on != 0)
		{
			mods->SetModGroupTexture(params[0].m_int);
		}
		break;
	}
	case HUD::HUD_MSG_MODS_SET_ICON_VISIBLE:
	{
		HUD::HUDObject_ModThing* const mods = static_cast<HUD::HUDObject_ModThing*>(m_elements[HUDElement_Mods]);
		if (mods != 0 && mods->m_on != 0)
		{
			mods->SetModIconVisible(params[0].m_int);
		}
		break;
	}
	case HUD::HUD_MSG_SCORING_MOVE_QUEUE:
		if (params != 0 && m_elements[HUDElement_ScoringMoveText] != 0 && count == 2)
		{
			m_elements[HUDElement_ScoringMoveText]->Enable();
			m_elements[HUDElement_ScoringMoveText]->Show(1);
			static_cast<HUD::HUDObject_ScoringMoveText*>(m_elements[HUDElement_ScoringMoveText])->QueueString(params[0].m_string, params[1].m_float);
		}
		break;
	case HUD::HUD_MSG_POPUP_QUEUE_STRING:
		if (params != 0 && count == 4 && m_elements[HUDElement_PlaceholderText] != 0 && m_elements[HUDElement_PlaceholderText]->m_on != 0)
		{
			if (RaceHandler::GetNumLocalHumanRacers() < 2)
			{
				if (m_elements[HUDElement_SuperSnazzyText] != 0)
				{
					m_elements[HUDElement_SuperSnazzyText]->Enable();
					m_elements[HUDElement_SuperSnazzyText]->Show(1);
					static_cast<HUD::HUDObject_SuperSnazzyText*>(m_elements[HUDElement_SuperSnazzyText])->QueueString(params[0].m_string, params[1].m_float,
						params[2].m_pTextCallback, params[3].m_int);
				}
			}
			else
			{
				static_cast<HUD::HUDObject_PlaceholderText*>(m_elements[HUDElement_PlaceholderText])->QueuePopupString(params[0].m_string, params[1].m_float,
					params[2].m_pTextCallback, params[3].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_PLACEHOLDER_TEXT_HIDE:
	{
		HUD::HUDObject* const text = m_elements[HUDElement_PlaceholderText];
		if (text != 0 && text->m_on != 0)
		{
			text->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_HEALTH_BAR_SHOW:
		if (m_elements[HUDElement_HealthBar] != 0)
		{
			m_elements[HUDElement_HealthBar]->Enable();
			m_elements[HUDElement_HealthBar]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_TIMER_MAIN].m_hashes[m_viewport],
				DESC_KEYFRAME_RESET, HUDHash_LASTMANSTANDING_PASSALL_START, PLAYBACK_LINEAR, false);
		}
		break;
	case HUD::HUD_MSG_HEALTH_BAR_HIDE:
	{
		HUD::HUDObject* const bar = m_elements[HUDElement_HealthBar];
		if (bar != 0 && bar->m_on != 0)
		{
			bar->Hide(1);
			m_elements[HUDElement_HealthBar]->Disable();
		}
		break;
	}
	case HUD::HUD_MSG_HEALTH_BAR_SET_SIZE:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMHealthBar* const bar = static_cast<HUD::HUDObject_GMHealthBar*>(m_elements[HUDElement_HealthBar]);
			if (bar != 0 && bar->m_on != 0)
			{
				bar->SetBarSize(params[0].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_HEALTH_BAR_SET_COUNT:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMHealthBar* const bar = static_cast<HUD::HUDObject_GMHealthBar*>(m_elements[HUDElement_HealthBar]);
			if (bar != 0 && bar->m_on != 0)
			{
				bar->SetBarCount(params[0].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_HEALTH_BAR_SET_TEXT:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMHealthBar* const bar = static_cast<HUD::HUDObject_GMHealthBar*>(m_elements[HUDElement_HealthBar]);
			if (bar != 0 && bar->m_on != 0)
			{
				bar->SetText(params[0].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_HEALTH_BAR_SHOW_TEXT:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMHealthBar* const bar = static_cast<HUD::HUDObject_GMHealthBar*>(m_elements[HUDElement_HealthBar]);
			if (bar != 0 && bar->m_on != 0)
			{
				bar->ShowText(params[0].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_HEALTH_BAR_SET_RGB:
		if (params != 0 && count != 0)
		{
			HUD::HUDObject_GMHealthBar* const bar = static_cast<HUD::HUDObject_GMHealthBar*>(m_elements[HUDElement_HealthBar]);
			if (bar != 0 && bar->m_on != 0)
			{
				bar->SetRGB(params[0].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_HEALTH_BAR_SET_CENTERED:
	{
		HUD::HUDObject_GMHealthBar* const bar = static_cast<HUD::HUDObject_GMHealthBar*>(m_elements[HUDElement_HealthBar]);
		if (bar != 0 && bar->m_on != 0)
		{
			bar->SetCentered();
		}
		break;
	}
	case HUD::HUD_MSG_TEXT_RESET:
		// clear every text queue
		m_elements[HUDElement_SuperSnazzyText]->Reset();
		m_elements[HUDElement_PlaceholderText]->Reset();
		m_elements[HUDElement_ScoringMoveText]->Reset();
		break;
	case HUD::HUD_MSG_PLAYER_HEALTH_SHOW:
		if (m_elements[HUDElement_PlayerHealth] != 0)
		{
			m_elements[HUDElement_PlayerHealth]->Enable();
			m_elements[HUDElement_PlayerHealth]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_PLAYER_LIFE_BAR].m_hashes[m_viewport], HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, false);
		}
		break;
	case HUD::HUD_MSG_PLAYER_HEALTH_HIDE:
	{
		HUD::HUDObject* const health = m_elements[HUDElement_PlayerHealth];
		if (health != 0 && health->m_on != 0)
		{
			health->Hide(1);
			m_elements[HUDElement_PlayerHealth]->Disable();
		}
		break;
	}
	case HUD::HUD_MSG_PLAYER_HEALTH_SET_SIZE:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMPlayerHealth* const health = static_cast<HUD::HUDObject_GMPlayerHealth*>(m_elements[HUDElement_PlayerHealth]);
			if (health != 0 && health->m_on != 0)
			{
				health->SetBarSize(params[0].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_PLAYER_HEALTH_SET_ICON:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMPlayerHealth* const health = static_cast<HUD::HUDObject_GMPlayerHealth*>(m_elements[HUDElement_PlayerHealth]);
			if (health != 0 && health->m_on != 0)
			{
				health->SetIcon(params[0].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_BADNIK_HEALTH_SHOW:
		if (m_elements[HUDElement_BadnikHealth] != 0)
		{
			m_elements[HUDElement_BadnikHealth]->Enable();
			m_elements[HUDElement_BadnikHealth]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_ENEMY_HEALTH_02].m_hashes[m_viewport], HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, false);
		}
		break;
	case HUD::HUD_MSG_BADNIK_HEALTH_HIDE:
	{
		HUD::HUDObject* const health = m_elements[HUDElement_BadnikHealth];
		if (health != 0 && health->m_on != 0)
		{
			health->Hide(1);
			m_elements[HUDElement_BadnikHealth]->Disable();
		}
		break;
	}
	case HUD::HUD_MSG_BADNIK_HEALTH_SET_SIZE:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMBadnickHealth* const health = static_cast<HUD::HUDObject_GMBadnickHealth*>(m_elements[HUDElement_BadnikHealth]);
			if (health != 0 && health->m_on != 0)
			{
				health->SetBarSize(params[0].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_BADNIK_HEALTH_SET_ICON:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMBadnickHealth* const health = static_cast<HUD::HUDObject_GMBadnickHealth*>(m_elements[HUDElement_BadnikHealth]);
			if (health != 0 && health->m_on != 0)
			{
				health->SetIcon(params[0].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_BADNIK_HEALTH_SET_RGB:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMBadnickHealth* const health = static_cast<HUD::HUDObject_GMBadnickHealth*>(m_elements[HUDElement_BadnikHealth]);
			if (health != 0 && health->m_on != 0)
			{
				health->SetRgb(params[0].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_CHICKEN_LEG_HEALTH_SHOW:
		if (m_elements[HUDElement_ChickenLegHealth] != 0)
		{
			m_elements[HUDElement_ChickenLegHealth]->Enable();
			m_elements[HUDElement_ChickenLegHealth]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_TIMER_CENTRAL_GOLDEN_AXE].m_hashes[m_viewport], DESC_KEYFRAME_RESET, HUDHash_LASTMANSTANDING_PASSALL_START, PLAYBACK_LINEAR, false);
		}
		break;
	case HUD::HUD_MSG_CHICKEN_LEG_HEALTH_HIDE:
	{
		HUD::HUDObject* const bar = m_elements[HUDElement_ChickenLegHealth];
		if (bar != 0 && bar->m_on != 0)
		{
			bar->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_CHICKEN_LEG_HEALTH_SET_VALUE:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMChickenLegHealth* const bar = static_cast<HUD::HUDObject_GMChickenLegHealth*>(m_elements[HUDElement_ChickenLegHealth]);
			if (bar != 0 && bar->m_on != 0)
			{
				bar->SetBarSize(params[0].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_CHICKEN_LEG_BOOST_SHOW:
		if (m_elements[HUDElement_ChickenLegBoost] != 0)
		{
			m_elements[HUDElement_ChickenLegBoost]->Enable();
			m_elements[HUDElement_ChickenLegBoost]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_TIMER_CENTRAL_GOLDEN_AXE_2].m_hashes[m_viewport], DESC_KEYFRAME_RESET, HUDHash_LASTMANSTANDING_PASSALL_START, PLAYBACK_LINEAR, false);
		}
		break;
	case HUD::HUD_MSG_CHICKEN_LEG_BOOST_HIDE:
	{
		HUD::HUDObject* const bar = m_elements[HUDElement_ChickenLegBoost];
		if (bar != 0 && bar->m_on != 0)
		{
			bar->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_CHICKEN_LEG_BOOST_SET_VALUE:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMChickenLegBoost* const bar = static_cast<HUD::HUDObject_GMChickenLegBoost*>(m_elements[HUDElement_ChickenLegBoost]);
			if (bar != 0 && bar->m_on != 0)
			{
				bar->SetBarSize(params[0].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_TIMER_HIDE_TEXT:
		if (static_cast<HUD::HUDObject_GMTimer*>(m_elements[HUDElement_Timer]) != 0)
		{
			static_cast<HUD::HUDObject_GMTimer*>(m_elements[HUDElement_Timer])->ShowText(0);
		}
		break;
	case HUD::HUD_MSG_TIMER_SHOW_TEXT:
		if (static_cast<HUD::HUDObject_GMTimer*>(m_elements[HUDElement_Timer]) != 0)
		{
			static_cast<HUD::HUDObject_GMTimer*>(m_elements[HUDElement_Timer])->ShowText(1);
		}
		break;
	case HUD::HUD_MSG_TIMER_SHOW:
		if (m_elements[HUDElement_Timer] != 0)
		{
			m_elements[HUDElement_Timer]->Enable();
			m_elements[HUDElement_Timer]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_TIMER_CENTRAL].m_hashes[m_viewport], DESC_KEYFRAME_RESET, HUDHash_LASTMANSTANDING_PASSALL_START, PLAYBACK_LINEAR, false);
		}
		break;
	case HUD::HUD_MSG_TIMER_HIDE:
	{
		HUD::HUDObject* const timer = m_elements[HUDElement_Timer];
		if (timer != 0 && timer->m_on != 0)
		{
			timer->Hide(1);
			m_elements[HUDElement_Timer]->Disable();
		}
		break;
	}
	case HUD::HUD_MSG_TIMER_SET_SIZE:
		if (params != 0 && 2 < count)
		{
			HUD::HUDObject_GMTimer* const timer = static_cast<HUD::HUDObject_GMTimer*>(m_elements[HUDElement_Timer]);
			if (timer != 0 && timer->m_on != 0)
			{
				const unsigned int last = count == 4 ? params[3].m_int : params[2].m_int;
				timer->SetBarSize(params[0].m_float, params[1].m_float, params[2].m_int, last);
			}
		}
		break;
	case HUD::HUD_MSG_TIMER_SET_RGB:
		if (params != 0 && count != 0)
		{
			HUD::HUDObject_GMTimer* const timer = static_cast<HUD::HUDObject_GMTimer*>(m_elements[HUDElement_Timer]);
			if (timer != 0 && timer->m_on != 0)
			{
				timer->SetRGB(params[0].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_TIMER_PULSE:
		if (m_elements[HUDElement_Timer] != 0 && m_elements[HUDElement_Timer]->m_on != 0)
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_OUTER_CENTRAL_PULSE].m_hashes[m_viewport], HUDHash_PULSE_LOOP_ANIM_START, HUDHash_PULSE_LOOP_ANIM_END, PLAYBACK_LINEAR, true);
		}
		break;
	case HUD::HUD_MSG_TIMER_FLASH:
	{
		HUD::HUDObject_GMTimer* const timer = static_cast<HUD::HUDObject_GMTimer*>(m_elements[HUDElement_Timer]);
		if (timer != 0 && timer->m_on != 0)
		{
			timer->FlashTimer();
		}
		break;
	}
	case HUD::HUD_MSG_DRIFT_SCORE_SHOW:
		if (m_elements[HUDElement_DriftScore] != 0)
		{
			m_elements[HUDElement_DriftScore]->Enable();
			m_elements[HUDElement_DriftScore]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_DRIFT_TIMER].m_hashes[m_viewport],
				HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
		}
		break;
	case HUD::HUD_MSG_DRIFT_SCORE_ANIM_OFF:
		if (m_elements[HUDElement_DriftScore] != 0 && m_elements[HUDElement_DriftScore]->m_on != 0)
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_DRIFT_TIMER].m_hashes[m_viewport],
				HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
		}
		break;
	case HUD::HUD_MSG_DRIFT_SCORE_HIDE:
	{
		HUD::HUDObject* const score = m_elements[HUDElement_DriftScore];
		if (score != 0 && score->m_on != 0)
		{
			score->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_DRIFT_SCORE_SET:
		if (params != 0 && count == 2)
		{
			HUD::HUDObject_GMDriftScore* const score = static_cast<HUD::HUDObject_GMDriftScore*>(m_elements[HUDElement_DriftScore]);
			if (score != 0 && score->m_on != 0)
			{
				score->SetBarSize(params[0].m_float, params[1].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_DRIFT_SCORE_SET_TIMER:
		m_elements[HUDElement_DriftScore]->Enable();
		m_elements[HUDElement_DriftScore]->Show(1);
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_DRIFT_TIMER].m_hashes[m_viewport],
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
		if (params != 0 && count == 2)
		{
			static_cast<HUD::HUDObject_GMDriftScore*>(m_elements[HUDElement_DriftScore])->SetTimer(params[0].m_float, params[1].m_float);
		}
		break;
	case HUD::HUD_MSG_VERSUS_SCORE_SHOW:
		if (m_elements[HUDElement_VersusScore] != 0)
		{
			m_elements[HUDElement_VersusScore]->Enable();
			m_elements[HUDElement_VersusScore]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_VERSES_NUMBERS].m_hashes[m_viewport], HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
		}
		break;
	case HUD::HUD_MSG_VERSUS_SCORE_HIDE:
	{
		HUD::HUDObject* const score = m_elements[HUDElement_VersusScore];
		if (score != 0 && score->m_on != 0)
		{
			score->Disable();
			m_elements[HUDElement_VersusScore]->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_VERSUS_SCORE_SET_OPPONENT:
		if (params != 0 && count == 2)
		{
			HUD::HUDObject_GMVersusScore* const score = static_cast<HUD::HUDObject_GMVersusScore*>(m_elements[HUDElement_VersusScore]);
			if (score != 0 && score->m_on != 0)
			{
				score->SetOpponent(params[0].m_int, params[1].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_VERSUS_SCORE_SET_LIVES:
		if (params != 0 && count == 2)
		{
			HUD::HUDObject_GMVersusScore* const score = static_cast<HUD::HUDObject_GMVersusScore*>(m_elements[HUDElement_VersusScore]);
			if (score != 0 && score->m_on != 0)
			{
				score->SetLives(params[0].m_int, params[1].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_VERSUS_BAR_SHOW:
		if (m_elements[HUDElement_VersusBar] != 0)
		{
			m_elements[HUDElement_VersusBar]->Enable();
			m_elements[HUDElement_VersusBar]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_VERSUS_GAUGE].m_hashes[m_viewport],
				HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
		}
		break;
	case HUD::HUD_MSG_VERSUS_BAR_HIDE:
	{
		HUD::HUDObject* const bar = m_elements[HUDElement_VersusBar];
		if (bar != 0 && bar->m_on != 0)
		{
			bar->Disable();
			m_elements[HUDElement_VersusBar]->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_VERSUS_BAR_SET_RACER_INFO:
		if (params != 0 && count == 3)
		{
			HUD::HUDObject_GMVersusBar* const bar = static_cast<HUD::HUDObject_GMVersusBar*>(m_elements[HUDElement_VersusBar]);
			if (bar != 0 && bar->m_on != 0)
			{
				bar->SetRacerInfo(params[0].m_int, params[1].m_int, params[2].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_TIME_ATTACK_SHOW:
		if (m_elements[HUDElement_TimeAttack] != 0)
		{
			m_elements[HUDElement_TimeAttack]->Enable();
			m_elements[HUDElement_TimeAttack]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK].m_hashes[m_viewport],
				HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, false);
		}
		break;
	case HUD::HUD_MSG_TIME_ATTACK_SET_TIMES:
		if (params != 0 && count == 4)
		{
			HUD::HUDObject_GMTimeAttack* const attack = static_cast<HUD::HUDObject_GMTimeAttack*>(m_elements[HUDElement_TimeAttack]);
			if (attack != 0 && attack->m_on != 0)
			{
				attack->SetTimes(params[0].m_float, params[1].m_float, params[2].m_float, params[3].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_TIME_ATTACK_SET_TEXT:
		if (params != 0 && count == 3)
		{
			HUD::HUDObject_GMTimeAttack* const attack = static_cast<HUD::HUDObject_GMTimeAttack*>(m_elements[HUDElement_TimeAttack]);
			if (attack != 0 && attack->m_on != 0)
			{
				attack->SetText(params[0].m_float, params[1].m_float, params[2].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_TIME_ATTACK_WT_SHOW:
		if (m_elements[HUDElement_TimeAttackWT] != 0)
		{
			m_elements[HUDElement_TimeAttackWT]->Enable();
			m_elements[HUDElement_TimeAttackWT]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_WT].m_hashes[m_viewport], HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, false);
		}
		break;
	case HUD::HUD_MSG_TIME_ATTACK_WT_SET_TIMES:
		if (params != 0 && count == 4)
		{
			HUD::HUDObject_GMTimeAttackWT* const attack = static_cast<HUD::HUDObject_GMTimeAttackWT*>(m_elements[HUDElement_TimeAttackWT]);
			if (attack != 0 && attack->m_on != 0)
			{
				attack->SetTimes(params[0].m_float, params[1].m_float, params[2].m_float, params[3].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_TIME_ATTACK_WT_SET_TEXT:
		if (params != 0 && count == 3)
		{
			HUD::HUDObject_GMTimeAttackWT* const attack = static_cast<HUD::HUDObject_GMTimeAttackWT*>(m_elements[HUDElement_TimeAttackWT]);
			if (attack != 0 && attack->m_on != 0)
			{
				attack->SetText(params[0].m_float, params[1].m_float, params[2].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_TIME_ATTACK_WT_SET_ICONS:
		if (params != 0 && count == 2)
		{
			HUD::HUDObject_GMTimeAttackWT* const attack = static_cast<HUD::HUDObject_GMTimeAttackWT*>(m_elements[HUDElement_TimeAttackWT]);
			if (attack != 0 && attack->m_on != 0)
			{
				attack->SetIcons(params[0].m_int, params[1].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_RING_RACE_SHOW:
		if (m_elements[HUDElement_RingRace] != 0)
		{
			m_elements[HUDElement_RingRace]->Enable();
			m_elements[HUDElement_RingRace]->Show(1);
			const unsigned int colour = m_elements[HUDElement_RingRace]->GetViewportColour().m_packed;
			HUD_SetObjectColour(m_viewport, 463, SlColour<0, 1, 2, 3>(colour));
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_RING_RACE].m_hashes[m_viewport],
				HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, false);
		}
		break;
	case HUD::HUD_MSG_RING_RACE_SET_LIVES:
		if (params != 0 && count == 2)
		{
			HUD::HUDObject_GMRingRace* const rings = static_cast<HUD::HUDObject_GMRingRace*>(m_elements[HUDElement_RingRace]);
			if (rings != 0 && rings->m_on != 0)
			{
				rings->SetLives(params[0].m_int, params[1].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_SHINOBI_SHOW:
	case HUD::HUD_MSG_CHAO_SHOW:
	{
		// the shinobi / chao panels share the opening animation
		HUD::HUDObject* const panel = m_elements[static_cast<int>(id) == 113 ? HUDElement_Shinobi : HUDElement_Chao];
		if (panel != 0)
		{
			panel->Enable();
			m_elements[static_cast<int>(id) == 113 ? HUDElement_Shinobi : HUDElement_Chao]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_CAPTURE_THE_CHAO].m_hashes[m_viewport], HUDHash_ANIM_ON_START, DESC_CHAO_PANEL_ON_END, PLAYBACK_LINEAR, true);
		}
		break;
	}
	case HUD::HUD_MSG_SHINOBI_HIDE:
	{
		HUD::HUDObject* const panel = m_elements[HUDElement_Shinobi];
		if (panel != 0 && panel->m_on != 0)
		{
			panel->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_SHINOBI_SET_IDS:
		if (params != 0 && count == 2)
		{
			HUD::HUDObject_GMShinobi* const shinobi = static_cast<HUD::HUDObject_GMShinobi*>(m_elements[HUDElement_Shinobi]);
			if (shinobi != 0 && shinobi->m_on != 0)
			{
				shinobi->SetShinobiIDs(params[0].m_int, params[1].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_CHAO_HIDE:
	{
		HUD::HUDObject* const panel = m_elements[HUDElement_Chao];
		if (panel != 0 && panel->m_on != 0)
		{
			panel->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_CHAO_SET_IDS:
	case HUD::HUD_MSG_CHAO_SET_IDS_2:
		if (params != 0 && count == 3)
		{
			HUD::HUDObject_GMChao* const chao = static_cast<HUD::HUDObject_GMChao*>(m_elements[HUDElement_Chao]);
			if (chao != 0 && chao->m_on != 0)
			{
				chao->SetIDs(params[0].m_int, params[1].m_int, params[2].m_int, static_cast<int>(id));
			}
		}
		break;
	case HUD::HUD_MSG_SOUND_TIMER_START:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Timer_Start", 0, 0);
		break;
	case HUD::HUD_MSG_SOUND_TIMER_CHIME:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Timer_Chime", 0, 0);
		break;
	case HUD::HUD_MSG_SOUND_TIMER_COUNT:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Timer_Count", 0, 0);
		break;
	case HUD::HUD_MSG_SOUND_TIMER_COUNT_FINAL:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Timer_Count_final", 0, 0);
		break;
	case HUD::HUD_MSG_SOUND_TIMER_TIME_UP:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Timer_TimeUp", 0, 0);
		break;
	case HUD::HUD_MSG_SOUND_COIN:
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_hud_coin", 0, 0);
		break;
	case HUD::HUD_MSG_CENTRAL_TEXT_IS_FINISHED:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMCentralTextString* const text = static_cast<HUD::HUDObject_GMCentralTextString*>(m_elements[HUDElement_CentralText]);
			if (text != 0 && text->m_on != 0)
			{
				*params[0].m_pResult = text->IsFinished();
			}
		}
		break;
	case HUD::HUD_MSG_CENTRAL_TEXT_SET:
		if (params != 0 && (count == 1 || count == 2))
		{
			const float time = count == 2 ? params[1].m_float : 3.0f;
			m_elements[HUDElement_CentralText]->Enable();
			HUD::HUDObject_GMCentralTextString* const text = static_cast<HUD::HUDObject_GMCentralTextString*>(m_elements[HUDElement_CentralText]);
			if (text != 0 && text->m_on != 0)
			{
				text->SetText(params[0].m_int, time);
			}
		}
		break;
	case HUD::HUD_MSG_CENTRAL_TEXT_SHOW:
		m_elements[HUDElement_CentralText]->Enable();
		if (params == 0 && count == 0)
		{
			HUD::HUDObject_GMCentralTextString* const text = static_cast<HUD::HUDObject_GMCentralTextString*>(m_elements[HUDElement_CentralText]);
			if (text != 0 && text->m_on != 0)
			{
				text->ShowString();
			}
		}
		break;
	case HUD::HUD_MSG_CENTRAL_TEXT_HIDE:
		if (params == 0 && count == 0)
		{
			HUD::HUDObject_GMCentralTextString* const text = static_cast<HUD::HUDObject_GMCentralTextString*>(m_elements[HUDElement_CentralText]);
			if (text != 0 && text->m_on != 0)
			{
				text->HideString();
			}
		}
		break;
	case HUD::HUD_MSG_DRC_RETICULE_SHOW:
		m_elements[HUDElement_DRCReticule]->Enable();
		if (params != 0 && count == 2)
		{
			HUD::HUDObject* const reticule = m_elements[HUDElement_DRCReticule];
			if (reticule != 0 && reticule->m_on != 0)
			{
				reticule->Show(1);
				static_cast<HUD::HUDObject_GMDRCReticule*>(m_elements[HUDElement_DRCReticule])->ShowReticule();
				static_cast<HUD::HUDObject_GMDRCReticule*>(m_elements[HUDElement_DRCReticule])->SetPosition(params[0].m_float, params[1].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_DRC_RETICULE_HIDE:
		if (params != 0 && count == 0)
		{
			HUD::HUDObject_GMDRCReticule* const reticule = static_cast<HUD::HUDObject_GMDRCReticule*>(m_elements[HUDElement_DRCReticule]);
			if (reticule != 0 && reticule->m_on != 0)
			{
				reticule->HideReticule();
				m_elements[HUDElement_DRCReticule]->Hide(1);
			}
		}
		break;
	case HUD::HUD_MSG_ELIMINATED_SHOW:
		if (m_elements[HUDElement_Eliminated] != 0)
		{
			m_elements[HUDElement_Eliminated]->Enable();
			m_elements[HUDElement_Eliminated]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_RESULT_OVERLAY].m_hashes[m_viewport], HUDHash_KEYFRAME_0, HUDHash_KEYFRAME_1, PLAYBACK_LINEAR, true);
		}
		break;
	case HUD::HUD_MSG_ELIMINATED_HIDE:
	{
		HUD::HUDObject* const banner = m_elements[HUDElement_Eliminated];
		if (banner != 0 && banner->m_on != 0)
		{
			banner->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_ELIMINATED_SET_TEXT:
	{
		HUD::HUDObject_GMEliminated* const banner = static_cast<HUD::HUDObject_GMEliminated*>(m_elements[HUDElement_Eliminated]);
		if (banner != 0 && banner->m_on != 0)
		{
			if (params != 0 && count == 1)
			{
				banner->SetText(params[0].m_int);
			}
		}
		break;
	}
	case HUD::HUD_MSG_REVIVE_START:
		if (m_elements[HUDElement_Revive] != 0)
		{
			m_elements[HUDElement_Revive]->Enable();
			m_elements[HUDElement_Revive]->Show(1);
			static_cast<HUD::HUDObject_GMRevive*>(m_elements[HUDElement_Revive])->ShowObject();
		}
		break;
	case HUD::HUD_MSG_REVIVE_END:
	{
		HUD::HUDObject_GMRevive* const revive = static_cast<HUD::HUDObject_GMRevive*>(m_elements[HUDElement_Revive]);
		if (revive != 0 && revive->m_on != 0)
		{
			revive->HideObject();
		}
		break;
	}
	case HUD::HUD_MSG_REVIVE_HIDE:
	{
		HUD::HUDObject* const revive = m_elements[HUDElement_Revive];
		if (revive != 0 && revive->m_on != 0)
		{
			revive->Hide(1);
		}
		break;
	}
	case HUD::HUD_MSG_PURSUIT_ICON_SHOW:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_GMHealthBar* const bar = static_cast<HUD::HUDObject_GMHealthBar*>(m_elements[HUDElement_HealthBar]);
			if (bar != 0 && bar->m_on != 0)
			{
				bar->ShowPursuitIcon(params[0].m_int);
			}
		}
		break;
	case HUD::HUD_MSG_LETTERBOX_SHOW:
		if (m_elements[HUDElement_LetterBox] != 0)
		{
			m_elements[HUDElement_LetterBox]->Enable();
			m_elements[HUDElement_LetterBox]->Show(1);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_LETTERBOX].m_hashes[m_viewport],
				HUDHash_ANIM_START, HUDHash_ANIM_END, PLAYBACK_LINEAR, true);
		}
		break;
	case HUD::HUD_MSG_LETTERBOX_HIDE:
		if (m_elements[HUDElement_LetterBox] != 0)
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_LETTERBOX].m_hashes[m_viewport],
				HUDHash_ANIM_END, HUDHash_ANIM_START, PLAYBACK_LINEAR, true);
		}
		break;
	case HUD::HUD_MSG_LETTERBOX_HIDE_NOW:
		if (m_elements[HUDElement_LetterBox] != 0)
		{
			m_elements[HUDElement_LetterBox]->Disable();
			m_elements[HUDElement_LetterBox]->Hide(1);
		}
		break;
	case HUD::HUD_MSG_LETTERBOX_SHOW_NOW:
		if (m_elements[HUDElement_LetterBox] != 0)
		{
			m_elements[HUDElement_LetterBox]->Show(1);
		}
		break;
	case HUD::HUD_MSG_NAME_TAGS_SET_NAME:
		if (params != 0 && count == 2)
		{
			HUD::HUDObject_NameTagGroup* const tags = static_cast<HUD::HUDObject_NameTagGroup*>(m_elements[HUDElement_NameTags]);
			if (tags != 0 && tags->m_on != 0)
			{
				tags->ForceName(params[0].m_int, params[1].m_string);
			}
		}
		break;
	case HUD::HUD_MSG_NAME_TAGS_RESET:
	{
		HUD::HUDObject_NameTagGroup* const tags = static_cast<HUD::HUDObject_NameTagGroup*>(m_elements[HUDElement_NameTags]);
		if (tags != 0 && tags->m_on != 0)
		{
			tags->ResetNameTags();
		}
		break;
	}
	case HUD::HUD_MSG_NAME_TAGS_SET_VALUES:
		if (params != 0 && count == 3)
		{
			HUD::HUDObject_NameTagGroup* const tags = static_cast<HUD::HUDObject_NameTagGroup*>(m_elements[HUDElement_NameTags]);
			if (tags != 0 && tags->m_on != 0)
			{
				tags->SetRacerInfo(params[0].m_int, params[1].m_pRacerInfo, params[2].m_string);
			}
		}
		break;
	case HUD::HUD_MSG_BATTLE_HIDE:
		m_elements[HUDElement_Battle]->Disable();
		m_elements[HUDElement_Battle]->Hide(1);
		break;
	case HUD::HUD_MSG_BATTLE_SET_LIVES:
		if (count == 5)
		{
			static_cast<HUD::HUDObject_GMBattle*>(m_elements[HUDElement_Battle])->SetLives(params[0].m_int, params[1].m_int, params[2].m_int, params[3].m_int, params[4].m_int);
		}
		break;
	case HUD::HUD_MSG_BATTLE_SET_BIG_ICON:
	{
		HUD::HUDObject_GMBattle* const battle = static_cast<HUD::HUDObject_GMBattle*>(m_elements[HUDElement_Battle]);
		if (battle != 0 && battle->m_on != 0 && count == 1)
		{
			battle->SetRacerIcon(params[0].m_pRacer->GetBigIconHash());
		}
		break;
	}
	case HUD::HUD_MSG_BATTLE_RESET:
		m_elements[HUDElement_Battle]->Reset();
		m_elements[HUDElement_Battle]->Enable();
		m_elements[HUDElement_Battle]->Show(1);
		break;
	case HUD::HUD_MSG_NAME_TAGS_UPDATE_RACER:
		if (params != 0 && count == 1)
		{
			HUD::HUDObject_NameTagGroup* const tags = static_cast<HUD::HUDObject_NameTagGroup*>(m_elements[HUDElement_NameTags]);
			if (tags != 0 && tags->m_on != 0)
			{
				tags->RefreshName(params[0].m_pRacer);
			}
		}
		break;
	case HUD::HUD_MSG_MINIMAP_SET_MARKER_POSITION:
	{
		// the mini map's marker position
		const HUD::HUDObject* const map = m_elements[HUDElement_MiniMap];
		if (map->m_on != 0 && count == 2)
		{
			const float x = params[0].m_float;
			const float y = params[1].m_float;
			const unsigned int viewport = map->m_viewColumn;
			CObjectEntry* const object = HUD_GetSumoObject(viewport, 315);
			if (y == 0.0f && x == 0.0f)
			{
				object->SetOverrideType(static_cast<OverrideType>(object->GetOverrideType() & ~OverrideType_Position));
			}
			else
			{
				object->SetOverrideType(static_cast<OverrideType>(object->GetOverrideType() | OverrideType_Position));
				SmoVector2 position;
				position.x = 0.0f;
				position.y = 0.0f;
				object->GetObjectPosition(position);
				CurrentKeyFrameState* const state = HUD_GetObjectState(viewport, 315);
				if (state != 0)
				{
					state->m_x = x;
					state->m_y = position.x;
				}
			}
		}
		break;
	}
	case HUD::HUD_MSG_MINIMAP_SET_MARKER_SCALE:
	{
		// the mini map's marker scale
		const HUD::HUDObject* const map = m_elements[HUDElement_MiniMap];
		if (map->m_on != 0 && count == 2)
		{
			const float x = params[0].m_float;
			const float y = params[1].m_float;
			const unsigned int viewport = map->m_viewColumn;
			CObjectEntry* const object = HUD_GetSumoObject(viewport, 315);
			if (x == 0.0f && y == 0.0f)
			{
				object->SetOverrideType(static_cast<OverrideType>(object->GetOverrideType() & ~OverrideType_Scale));
			}
			else
			{
				object->SetOverrideType(static_cast<OverrideType>(object->GetOverrideType() | OverrideType_Scale));
				CurrentKeyFrameState* const state = HUD_GetObjectState(viewport, 315);
				if (state != 0)
				{
					state->m_scaleX = static_cast<float>(x * 5.851429);
					state->m_scaleY = static_cast<float>(y * 5.851429);
				}
			}
		}
		break;
	}
	case HUD::HUD_MSG_SCORING_MOVE_TEXT_OVERRIDE:
		if (params != 0 && count == 1)
		{
			const float progress = params[0].m_float;
			if (m_elements[HUDElement_ScoringMoveText] != 0 && m_elements[HUDElement_ScoringMoveText]->m_on != 0)
			{
				CObjectEntry* const object = HUD_GetSumoObject(m_viewport, 246);
				if (object != 0 && object->GetKeyFrameState() != 0)
				{
					object->GetKeyFrameState()->m_y = progress;
					object->SetOverrideType(static_cast<OverrideType>(object->GetOverrideType() | OverrideType_Position));
				}
			}
		}
		break;
	case HUD::HUD_MSG_TABLET_STEERING_HIT_TEST:
		// is a touch on the steering pad
		if (params != 0 && count == 3)
		{
			int* const inside = params[2].m_pResult;
			*inside = 0;
			HUD::HUDObject_TabletSteering* const pad = static_cast<HUD::HUDObject_TabletSteering*>(m_elements[HUDElement_TabletSteering]);
			if (pad != 0 && pad->m_on != 0)
			{
				*inside = pad->IsPointInside(params[0].m_float, params[1].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_TABLET_DRAG_BUTTONS:
		// drag the tablet buttons with the steering pad
		if (params != 0 && count == 3)
		{
			*params[2].m_pResult = 0;
			const HUD::TabletObject* const pad = static_cast<HUD::TabletObject*>(m_elements[HUDElement_TabletSteering]);
			if (pad != 0 && pad->m_on != 0)
			{
				const float x = params[0].m_float;
				const float y = params[1].m_float;
				CObjectEntry* const object = HUD_GetSumoObject(pad->m_viewColumn, pad->m_baseObject);
				if (object != 0)
				{
					float corners[8];
					object->GetCornerVerts(corners);
					const float centreX = (corners[2] + corners[0]) * 0.5f;
					const float centreY = (corners[5] + corners[1]) * 0.5f;
					if (x != centreX || y != centreY)
					{
						const float dx = x - centreX;
						const float dy = y - centreY;
						if (static_cast<float>(fabs(dx)) >= 0.01f || static_cast<float>(fabs(dy)) >= 0.01f)
						{
							if (m_elements[HUDElement_TabletRearView] != 0)
							{
								m_elements[HUDElement_TabletRearView]->OffsetObjectPosition(-dx, dy);
							}
							if (m_elements[HUDElement_TabletStunt] != 0)
							{
								m_elements[HUDElement_TabletStunt]->OffsetObjectPosition(-dx, dy);
							}
							if (m_elements[HUDElement_TabletAcceleration] != 0)
							{
								m_elements[HUDElement_TabletAcceleration]->OffsetObjectPosition(-dx, dy);
							}
							if (m_elements[HUDElement_TabletWeapon] != 0)
							{
								m_elements[HUDElement_TabletWeapon]->OffsetObjectPosition(-dx, dy);
							}
							m_elements[HUDElement_TabletSteering]->OffsetObjectPosition(dx, dy);
							*params[2].m_pResult = 1;
						}
					}
				}
			}
		}
		break;
	case HUD::HUD_MSG_TABLET_STEERING_RANGE:
		// the steering pad's centre and stick range
		if (params != 0 && count == 4)
		{
			float* const out[4] = { params[0].m_pFloatResult, params[1].m_pFloatResult, params[2].m_pFloatResult,
								   params[3].m_pFloatResult };
			for (unsigned int i = 0; i < 4; ++i)
			{
				*out[i] = -1.0f;
			}
			const HUD::TabletObject* const pad = static_cast<HUD::TabletObject*>(m_elements[HUDElement_TabletSteering]);
			if (pad != 0 && pad->m_on != 0)
			{
				const unsigned int viewport = pad->m_viewColumn;
				CObjectEntry* const base = HUD_GetSumoObject(viewport, pad->m_baseObject);
				CObjectEntry* const stick = HUD_GetSumoObject(viewport, pad->m_stickObject);
				if (base != 0 && stick != 0)
				{
					float a[8];
					float b[8];
					base->GetCornerVerts(a);
					stick->GetCornerVerts(b);
					*out[0] = (a[2] + a[0]) * 0.5f;
					*out[1] = (a[5] + a[1]) * 0.5f;
					*out[2] = (b[3] - b[1]) * 0.5f;
					*out[3] = (b[6] - b[2]) * 0.5f;
				}
			}
		}
		break;
	case HUD::HUD_MSG_TABLET_STEERING_SET_STICK:
		if (params != 0 && count == 2)
		{
			HUD::HUDObject_TabletSteering* const pad = static_cast<HUD::HUDObject_TabletSteering*>(m_elements[HUDElement_TabletSteering]);
			if (pad != 0 && pad->m_on != 0)
			{
				pad->SetStickPosition(params[0].m_float, params[1].m_float);
			}
		}
		break;
	case HUD::HUD_MSG_TABLET_ACCELERATION_PRESS:
	case HUD::HUD_MSG_TABLET_ACCELERATION_RELEASE:
	case HUD::HUD_MSG_TABLET_PAUSE_PRESS:
	case HUD::HUD_MSG_TABLET_PAUSE_RELEASE:
	case HUD::HUD_MSG_TABLET_REAR_VIEW_PRESS:
	case HUD::HUD_MSG_TABLET_REAR_VIEW_RELEASE:
	case HUD::HUD_MSG_TABLET_STEERING_PRESS:
	case HUD::HUD_MSG_TABLET_STEERING_RELEASE:
	case HUD::HUD_MSG_TABLET_STUNT_PRESS:
	case HUD::HUD_MSG_TABLET_STUNT_RELEASE:
	case HUD::HUD_MSG_TABLET_WEAPON_PRESS:
	case HUD::HUD_MSG_TABLET_WEAPON_RELEASE:
	case HUD::HUD_MSG_TABLET_WEAPON_BACK_PRESS:
	case HUD::HUD_MSG_TABLET_WEAPON_BACK_RELEASE:
	case HUD::HUD_MSG_TABLET_WEAPON_FORWARD_PRESS:
	case HUD::HUD_MSG_TABLET_WEAPON_FORWARD_RELEASE:
	{
		const unsigned int index = static_cast<unsigned int>(id - HUD::HUD_MSG_TABLET_ACCELERATION_PRESS);
		HUD::TabletObject* const button = static_cast<HUD::TabletObject*>(m_elements[HUDElement_TabletAcceleration + index / 2]);
		if (button != 0 && button->m_on != 0)
		{
			if ((index & 1) == 0)
			{
				button->Press();
			}
			else
			{
				button->Release();
			}
		}
		break;
	}
	case HUD::HUD_MSG_TABLET_APPLY_POSITION:
		if (m_elements[HUDElement_TabletSteering] != 0)
		{
			static_cast<HUD::TabletObject*>(m_elements[HUDElement_TabletSteering])->ApplyPosition();
		}
		if (m_elements[HUDElement_TabletRearView] != 0)
		{
			static_cast<HUD::TabletObject*>(m_elements[HUDElement_TabletRearView])->ApplyPosition();
		}
		if (m_elements[HUDElement_TabletStunt] != 0)
		{
			static_cast<HUD::TabletObject*>(m_elements[HUDElement_TabletStunt])->ApplyPosition();
		}
		if (m_elements[HUDElement_TabletAcceleration] != 0)
		{
			static_cast<HUD::TabletObject*>(m_elements[HUDElement_TabletAcceleration])->ApplyPosition();
		}
		if (m_elements[HUDElement_TabletWeapon] != 0)
		{
			static_cast<HUD::TabletObject*>(m_elements[HUDElement_TabletWeapon])->ApplyPosition();
		}
		break;
	default:
		break;
	}
}

// for the single local player on the tablet controls (an alternative control set on the player's user) the
// tablet elements follow the HUD set up (the map, with its scale from the tablet set up; the scoring text);
// every active element updates unless the HUD is still waiting to start (state 2). The state:
// 2 waits for the HUD manager to be ready and then transitions in (to 0, or 3 when the start flag is clear),
// 0 becomes 3 when the transition ends, 1 counts down its timer (from its start value) and then hides the air
// reticules, picks the reticule set for the racer's drive mode (from the racer's drive mode value) and transitions.
void HUD::HUDInstance::Update(float dt)
{
	Racer* const car = RaceHandler::GetCarForViewport(m_viewport);
	if (car != 0)
	{
		::User* const user = car->m_pUser;
		if (user != 0 && user->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad &&
			RaceHandler::GetNumLocalHumanRacers() == 1)
		{
			HUDSetup* const setup = GameDatabase::m_HUDSetup;
			if (setup->m_tablet.m_mapVisibility == 0)
			{
				DisableElements(HUDElementFlag_MiniMap);
				HideElements(HUDElementFlag_MiniMap);
			}
			else
			{
				EnableElements(HUDElementFlag_MiniMap);
				ShowElements(HUDElementFlag_MiniMap);
				float scaleX = 1.0f;
				float scaleY = 1.0f;
				setup->m_tablet.GetMapScale(&scaleX, &scaleY);
				const HUD::MsgParam scale[2] = { HUD::MsgParam(scaleX), HUD::MsgParam(scaleY) };
				HandleMessage(HUD::HUD_MSG_MINIMAP_SET_MARKER_SCALE, scale, 2);
			}
			HUD::HUDObject* const scoring = m_elements[HUDElement_ScoringMoveText];
			if (setup->m_tablet.m_scoringMoveVisibility == 0)
			{
				scoring->Disable();
				m_elements[HUDElement_ScoringMoveText]->Hide(1);
			}
			else
			{
				scoring->Enable();
				m_elements[HUDElement_ScoringMoveText]->Show(1);
				const HUD::MsgParam progress(GameDatabase::m_HUDSetup->m_tablet.m_topOfScoringMove);
				HandleMessage(HUD::HUD_MSG_SCORING_MOVE_TEXT_OVERRIDE, &progress, 1);
			}
		}
	}
	if (m_mode != kHudState_Hidden)
	{
		HUD::HUDObject* const* const elements = m_elements;
		for (unsigned int i = 0; i < HUDElement_Count; ++i)
		{
			if (elements[i] != 0 && elements[i]->m_on != 0)
			{
				elements[i]->Update(dt);
			}
		}
	}
	switch (m_mode)
	{
	case kHudState_Transforming:
		break;
	case kHudState_Hidden:
		if (RaceHandler::m_pWorld->m_pHUDManager->m_visible == 0)
		{
			return;
		}
		m_mode = HUD::HUDManager::EnableTransforms != 0 ? kHudState_TransitionIn : kHudState_Running;
		StartTransition(1);
		// fall through
	case kHudState_TransitionIn:
		if (!IsTransitionActive())
		{
			m_mode = kHudState_Running;
		}
		return;
	default:
		return;
	}
	if (m_transitionTimer == kNoTimer)
	{
		if (!IsTransitionActive())
		{
			m_transitionTimer = m_transitionDelay;
		}
		return;
	}
	m_transitionTimer = m_transitionTimer - dt;
	if (!(m_transitionTimer <= 0.0f))
	{
		return;
	}
	m_transitionTimer = kNoTimer;
	m_mode = kHudState_TransitionIn;
	const int driveMode = m_pRacer->m_driveMode;
	if (driveMode == eDriveMode_Car || driveMode == eDriveMode_Plane || driveMode == eDriveMode_Boat)
	{
		m_driveModeLayout = driveMode == eDriveMode_Car ? 0u : (driveMode == eDriveMode_Plane ? 2u : 1u);
		if (HUD::HUDObject* const air = m_elements[HUDElement_AirReticules])
		{
			air->Hide(1);
		}
		if (HUD::HUDObject* const laser = m_elements[HUDElement_LaserReticule])
		{
			laser->Hide(1);
		}
	}
	StartTransition(1);
}

// Not in the original: where the parts of the HUD go in a view taller than their scene (on a screen narrower than 16:9, or two
// views side by side, which show the four players' scene, made for views half as tall): those of its upper edge to the top of
// the view, those of its lower edge to the bottom. The others stay around the middle: messages, results and what follows the 3D
// view.
static void PlaceParts(unsigned int viewport)
{
	static const struct { unsigned short m_object; unsigned char m_anchor; } kParts[] =
	{
		{ HUD::HUD_OBJ_POS_GROUP, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_POS_GROUP_RING, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_LAP_GROUP, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_WEAPON_V2, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_POWERUP_TOP_GROUP_SWITCH, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_STARBAR_V2, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_FLARE_01, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_DRIFT_TIMER, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_TIMER_CENTRAL, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_TIMER_CENTRAL_GOLDEN_AXE, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_TIME_ATTACK, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_TIME_ATTACK_WT, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_VERSES_NUMBERS, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_PLAYER_LIFE_BAR, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_ENEMY_HEALTH, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_ENEMY_HEALTH_02, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_SHINOBI_DRC, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_BATTLE_RACE, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_CAPTURE_THE_CHAO, SiffScreenFit::kAnchor_Top },
		{ HUD::HUD_OBJ_MINI_MAP_GROUP, SiffScreenFit::kAnchor_Bottom },
		{ HUD::HUD_OBJ_MAP_STATIC_GROUP, SiffScreenFit::kAnchor_Bottom },
		{ HUD::HUD_OBJ_VERSUS_GAUGE, SiffScreenFit::kAnchor_Bottom },
		{ HUD::HUD_OBJ_NEW_WARNING_INDICATOR, SiffScreenFit::kAnchor_Bottom },
	};
	for (unsigned int i = 0; i < sizeof(kParts) / sizeof(kParts[0]); ++i)
	{
		CObjectEntry* const object = ToolSceneManager()->GetSumoObject(g_HUDObjectNames[kParts[i].m_object].m_hashes[viewport]);
		if (object != 0)
		{
			object->m_anchor = kParts[i].m_anchor;
		}
	}
}

void HUD::HUDInstance::Create(unsigned int enabled, GenHashTable_HUDHashes scene)
{
	m_sceneHash = static_cast<unsigned int>(scene);
	if (RaceHandler::m_pWorld->m_pHUDManager->m_numInstances == 1)
	{
		ToolSceneManager()->CreateScene(scene, true, 0);
	}
	else
	{
		m_displayList = SeCreateNode<HUD::DisplayListNode>();
		m_displayList->CreateDisplayList("HUD::DisplayListNode_", m_viewport + 1, 0);
		ToolSceneManager()->CreateScene(m_sceneHash, true, m_displayList->m_renderList);
	}

	m_elements[HUDElement_Position] = new HUD::HUDObject_Position(m_viewport);
	#pragma warning(suppress: 4316)  // the global new (4-byte aligned), as the original allocates it
	m_elements[HUDElement_MiniMap] = new HUD::HUDObject_MiniMap(m_viewport);
	m_elements[HUDElement_PowerUp] = new HUD::HUDObject_PowerUp(m_viewport);
	m_elements[HUDElement_StarBar] = new HUD::HUDObject_StarBar(m_viewport);
	m_elements[HUDElement_Mods] = new HUD::HUDObject_ModThing(m_viewport);
	m_elements[HUDElement_DRCReticule] = new HUD::HUDObject_GMDRCReticule(m_viewport);
	m_elements[HUDElement_HomingReticule] = new HUD::HUDObject_HomingReticule(m_viewport);
	m_elements[HUDElement_SmallAirReticule] = new HUD::HUDObject("SmallAirReticule", m_viewport, HUD::HUD_OBJ_SMALL_AIR_RETICULE_GROUP,
		HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
		HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END);
	m_elements[HUDElement_WarningIndicator] = new HUD::HUDObject_WarningIndicator(m_viewport);
	m_elements[HUDElement_NameTags] = new HUD::HUDObject_NameTagGroup(m_viewport);
	m_elements[HUDElement_NavTags] = new HUD::HUDObject_NavTagGroup(m_viewport);
	m_elements[HUDElement_PlaceholderText] = new HUD::HUDObject_PlaceholderText(m_viewport);
	m_elements[HUDElement_ScoringMoveText] = new HUD::HUDObject_ScoringMoveText(m_viewport);
	m_elements[HUDElement_HealthBar] = new HUD::HUDObject_GMHealthBar(m_viewport);
	m_elements[HUDElement_Timer] = new HUD::HUDObject_GMTimer(m_viewport);
	m_elements[HUDElement_DriftScore] = new HUD::HUDObject_GMDriftScore(m_viewport);
	m_elements[HUDElement_VersusScore] = new HUD::HUDObject_GMVersusScore(m_viewport);
	m_elements[HUDElement_VersusBar] = new HUD::HUDObject_GMVersusBar(m_viewport);
	m_elements[HUDElement_Eliminated] = new HUD::HUDObject_GMEliminated(m_viewport);
	m_elements[HUDElement_TimeAttack] = new HUD::HUDObject_GMTimeAttack(m_viewport);
	m_elements[HUDElement_TimeAttackWT] = new HUD::HUDObject_GMTimeAttackWT(m_viewport);
	m_elements[HUDElement_RingRace] = new HUD::HUDObject_GMRingRace(m_viewport);
	m_elements[HUDElement_Chao] = new HUD::HUDObject_GMChao(m_viewport);
	m_elements[HUDElement_Shinobi] = new HUD::HUDObject_GMShinobi(m_viewport);
	m_elements[HUDElement_Battle] = new HUD::HUDObject_GMBattle(m_viewport);
	m_elements[HUDElement_Tutorial] = new HUD::HUDObject_Tutorial(m_viewport);
	m_elements[HUDElement_SuperSnazzyText] = new HUD::HUDObject_SuperSnazzyText(m_viewport);
	m_elements[HUDElement_Revive] = new HUD::HUDObject_GMRevive(m_viewport);
	m_elements[HUDElement_CentralText] = new HUD::HUDObject_GMCentralTextString(m_viewport);
	m_elements[HUDElement_PlayerHealth] = new HUD::HUDObject_GMPlayerHealth(m_viewport);
	m_elements[HUDElement_BadnikHealth] = new HUD::HUDObject_GMBadnickHealth(m_viewport);
	m_elements[HUDElement_ChickenLegHealth] = new HUD::HUDObject_GMChickenLegHealth(m_viewport);
	m_elements[HUDElement_ChickenLegBoost] = new HUD::HUDObject_GMChickenLegBoost(m_viewport);
	m_elements[HUDElement_LetterBox] = new HUD::HUDObject_LetterBox(m_viewport);
	m_elements[HUDElement_TabletAcceleration] = new HUD::HUDObject_TabletAcceleration(m_viewport);
	m_elements[HUDElement_TabletPause] = new HUD::HUDObject_TabletPause(m_viewport);
	m_elements[HUDElement_TabletRearView] = new HUD::HUDObject_TabletRearView(m_viewport);
	m_elements[HUDElement_TabletSteering] = new HUD::HUDObject_TabletSteering(m_viewport);
	m_elements[HUDElement_TabletStunt] = new HUD::HUDObject_TabletStunt(m_viewport);
	m_elements[HUDElement_TabletWeapon] = new HUD::HUDObject_TabletWeapon(m_viewport);
	m_elements[HUDElement_TabletWeaponBack] = new HUD::HUDObject_TabletWeaponBack(m_viewport);
	m_elements[HUDElement_TabletWeaponForward] = new HUD::HUDObject_TabletWeaponForward(m_viewport);

	HUD::HUDObject* const* const elements = m_elements;
	for (unsigned int i = 0; i < HUDElement_Count; ++i)
	{
		if ((g_HUD_ElementFlags[i] & enabled) != 0 && elements[i] != 0)
		{
			elements[i]->Enable();
		}
	}
	m_elements[HUDElement_SmallAirReticule]->Hide(1);
	PlaceParts(m_viewport);  // not in the original
}

int HUD::DisplayListNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	return SeInstanceNode::OnCreate();
}
