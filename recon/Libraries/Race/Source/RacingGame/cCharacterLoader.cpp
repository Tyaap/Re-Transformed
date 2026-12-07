#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeWorkspace/Common/SeProject.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/SoftResetManager.h"
#include "cCharacterLoader.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include "cFrontEndManager.h"
#include "c3dManager.h"
#include "Libraries/Race/Source/MayaCamera.h"
#include "SeRender/Common/SeCamera.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeRender/Common/SeEntity.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeRender/Common/SeWindowManager.inl"

#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"

#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The front-end character loader: the character model (m_character) and its resources (the file name m_fileName), the car base model
// (m_base) with its resources, the idle / intro / outro animation streams and a window node (m_window; its render mask is used by the
// setup functions when m_secondary is set). The character asked for (m_wanted, loaded m_loaded; "Random" and "Locked" show a white or
// holographic question mark, any other one the racer's "<name>_fe" model) and the display slot (m_extraA) plus one more word
// (m_extraB). Loading keeps the soft reset polling off. The zoom animates from one view to another (state 7, m_zoomFrom -> m_zoomTo,
// timer m_zoomTimer, scale m_zoomScaleA from B to C); the views of the five display slots are run-time vectors (0x10 bytes apart per
// slot, each with its own dynamic initializer) with three rotation angles each (0xC bytes per slot).
// Assumed: the names of the views, of the rotation angles and of m_window. The first angle is returned but not used by Update; the
// second turns about z, the third about x.

int g_cCharacterLoader_LoadsPending;                                         // 0x00C56950

namespace
{
	// the three rotation angles of a display slot's view, in degrees
	struct ViewRotation
	{
		float m_angleY;                                                     // +0x0 (not used)
		float m_angleZ;                                                     // +0x4
		float m_angleX;                                                     // +0x8
	};

	const float kZoomTime = 0.25f;
}

// the views: the default (slot 0, and where a zoom in starts), the zoomed-in one, slots 1 .. 4
static const SlSimdMath::SlVec s_defaultView(2.0f, 0.2f, -8.0f, 1.0f);    // 0x00C569A0
static const SlSimdMath::SlVec s_zoomedView(2.0f, -0.6f, -8.0f, 1.0f);    // 0x00C569B0
static const SlSimdMath::SlVec s_slot1View(-4.4f, 1.2f, -13.0f, 1.0f);    // 0x00C569C0
static const SlSimdMath::SlVec s_slot2View(4.4f, 1.2f, -13.0f, 1.0f);     // 0x00C569D0
static const SlSimdMath::SlVec s_slot3View(-4.4f, -1.7f, -13.0f, 1.0f);   // 0x00C569E0
static const SlSimdMath::SlVec s_slot4View(4.4f, -1.7f, -13.0f, 1.0f);    // 0x00C569F0

static ViewRotation s_viewRotations[5] = {
	{ -45.0f, 4.0f, 15.0f },
	{ -10.0f, -2.2f, 15.0f },
	{ -40.0f, 4.4f, 15.0f },
	{ -15.0f, -2.0f, 4.0f },
	{ -45.0f, 4.0f, 4.0f },
};    // 0x00BB3150

void cCharacterLoader::TriggerZoomIn()
{
	m_zoomingIn = 1;
}

void cCharacterLoader::TriggerZoomOut()
{
	m_zoomingOut = 1;
}

void cCharacterLoader::PerformZoomIn()
{
	m_zoomingIn = 0;
	m_zoomTimer = 0.0f;
	m_state = StateType_Zoom;
	m_zoomScaleC = 1.25f;
	m_zoomScaleB = 1.0f;
	m_zoomScaleA = 1.0f;
	s_defaultView.Store(m_zoomFrom);
	s_zoomedView.Store(m_zoomTo);
}

void cCharacterLoader::PerformZoomOut()
{
	m_zoomingOut = 0;
	m_zoomTimer = 0.0f;
	m_state = StateType_Zoom;
	m_zoomScaleC = 1.0f;
	m_zoomScaleB = 1.25f;
	m_zoomScaleA = 1.25f;
	s_defaultView.Store(m_zoomTo);
	s_zoomedView.Store(m_zoomFrom);
}

int cCharacterLoader::IsLoadingFinished()
{
	if (m_characterResources.GetSize() == 0)
	{
		return 1;
	}
	return m_characterResources.IsLoaded();
}

void cCharacterLoader::GetViewPositionAndRotation(int slot, SlSimdMath::SlVector4& position, float& angleY, float& angleZ, float& angleX)
{
	switch (slot)
	{
	case 1:
		s_slot1View.Store(position);
		angleY = s_viewRotations[1].m_angleY;
		angleZ = s_viewRotations[1].m_angleZ;
		angleX = s_viewRotations[1].m_angleX;
		return;
	case 2:
		s_slot2View.Store(position);
		angleY = s_viewRotations[2].m_angleY;
		angleZ = s_viewRotations[2].m_angleZ;
		angleX = s_viewRotations[2].m_angleX;
		return;
	case 3:
		s_slot3View.Store(position);
		angleY = s_viewRotations[3].m_angleY;
		angleZ = s_viewRotations[3].m_angleZ;
		angleX = s_viewRotations[3].m_angleX;
		return;
	case 4:
		s_slot4View.Store(position);
		angleY = s_viewRotations[4].m_angleY;
		angleZ = s_viewRotations[4].m_angleZ;
		angleX = s_viewRotations[4].m_angleX;
		return;
	default:
		s_defaultView.Store(position);
		angleY = s_viewRotations[0].m_angleY;
		angleZ = s_viewRotations[0].m_angleZ;
		angleX = s_viewRotations[0].m_angleX;
		return;
	}
}

// a character finished loading
void cCharacterLoader::FinishLoading()
{
	m_loading = 0;
	--g_cCharacterLoader_LoadsPending;
	if (g_cCharacterLoader_LoadsPending == 0)
	{
		SoftResetManager::ms_pSE_RTTI_SINGLETON->EnablePolling();
	}
}

void cCharacterLoader::PerformLoad()
{
	m_loaded = m_wanted;
	if (!m_characterResources.IsLoaded() && m_characterResources.GetSize() != 0)
	{
		return;
	}
	m_characterResources.UnloadResources();
	SlStringT<char>& file = m_fileName;
	if (m_loaded == Hash("Random"))
	{
		file = "FeCharacters\\QuestionMarkWhite\\QuestionMarkWhite";
	}
	else if (m_loaded == Hash("Locked"))
	{
		file = "FeCharacters\\QuestionMarkHolo\\QuestionMarkHolo";
	}
	else
	{
		const char* const name = GameDatabase::GetRacer(m_loaded)->m_pName;
		file.Sprintf("FeCharacters\\%s_fe\\%s_fe", name, name);
	}
	m_characterResources.AddResource(file, ::eResourceType_SumoEngine, false);
	m_loading = 1;
	if (g_cCharacterLoader_LoadsPending == 0)
	{
		SoftResetManager::ms_pSE_RTTI_SINGLETON->DisablePolling();
	}
	++g_cCharacterLoader_LoadsPending;
	m_characterResources.StartLoadResources();
}

void cCharacterLoader::UnloadCharacter()
{
	if (m_character != 0)
	{
		m_character->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		m_character->RemoveFromGraph(1);
	}
	m_character = 0;
	m_characterResources.UnloadResources();
}

void cCharacterLoader::LoadBase()
{
	m_baseResources.UnloadResources();
	m_baseResources.AddResource(SlStringT<char>("FeCharacters\\CarBase\\CarBase"), ::eResourceType_SumoEngine, false);
	m_baseResources.StartLoadResources();
}

// the members' constructors zero the node pointers and the file name, and set up both resource
// lists; m_secondary .. m_zoomingOut are cleared as one word
cCharacterLoader::cCharacterLoader()
{
	m_zoomScaleA = 1.0f;
	m_loaded = 0;
	m_wanted = 0;
	m_extraB = -1;
	m_secondary = false;
	m_unknownA9 = false;
	m_zoomingIn = 0;
	m_zoomingOut = 0;
	m_loading = 0;
	m_state = StateType_Idle;
	m_extraA = 0;
}

cCharacterLoader::~cCharacterLoader()
{
	if (m_loading != 0)
	{
		FinishLoading();
	}
	UnloadCharacter();
	m_idle = 0;
	m_intro = 0;
	m_outro = 0;
	if (m_base != 0)
	{
		m_base->RemoveFromGraph(1);
	}
	m_base = 0;
	m_baseResources.UnloadResources();
}

void cCharacterLoader::UnloadCharacterAndHideBase()
{
	UnloadCharacter();
	if (m_base != 0)
	{
		m_base->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
}

void cCharacterLoader::TriggerLoad(unsigned int character, unsigned int extraA, unsigned int extraB)
{
	m_loaded = 0;
	m_wanted = character;
	m_extraB = extraB;
	m_extraA = extraA;
	if (m_state == StateType_Idle)
	{
		LoadBase();
		m_state = StateType_WaitBase;
	}
}

void cCharacterLoader::TriggerUnLoad()
{
	UnloadCharacter();
	m_idle = 0;
	m_intro = 0;
	m_outro = 0;
	if (m_base != 0)
	{
		m_base->RemoveFromGraph(1);
	}
	m_base = 0;
	m_baseResources.UnloadResources();
	m_state = StateType_Idle;
}

// The first parentless animator or entity definition of the project's files whose name holds
// `text`.
SePtr<SeDefinitionNode> cCharacterLoader::FindDefBySubString(SeProject* project, const char* text)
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

// The first definition of the project's files with this tag, whatever its case.
SePtr<SeDefinitionNode> cCharacterLoader::FindDefByTag(SeProject* project, const char* tag)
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

// The car base loaded: instanced under the scene root, hidden, kept out of the main window's and the
// loader's window's render masks, with its three animation streams stopped at full weight.

void cCharacterLoader::SetupBaseWhenLoaded()
{
	const SePtr<SeNodeBase> root(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get());
	m_unknownA9 = false;
	if (root.Get() == 0)
	{
		return;
	}
	const SePtr<SeNodeBase> found(SeApp::ms_pSingleton->FindNodeByUid(
		SlStringIdHash<89>::Calc("assets/default/frontend/navigation/scenes/carbase_entity.mb:se_entity_root_carbase.model", kFnvOffsetBasis), 1, 0).Get());
	SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(found.Get());
	if (definition == 0)
	{
		return;
	}
	m_base = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(definition->Instance(0, static_cast<SeInstanceNode*>(root.Get()), 1).Get()));
	if (m_base == 0)
	{
		return;
	}
	m_base->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	unsigned int mask;
	{
		const SePtr<SeWindowNode > mainNode = SeWindowManager::GetDefaultWindow();
		mask = mainNode.Get()->m_renderMask;
	}
	if (m_window != 0)
	{
		mask |= m_window->m_renderMask;
	}
	if (mask != 0)
	{
		m_base->ModifyRenderMask(0, mask, 1);
	}
	{
		const SePtr<SeGraphNode> idle = m_base->FindChildWithTag("se_anim_stream_carbase|idle01");
		m_idle = SePtr<SeInstanceAnimationStreamNode>(static_cast<SeInstanceAnimationStreamNode*>(idle.Get()));
	}
	{
		const SePtr<SeGraphNode> outro = m_base->FindChildWithTag("se_anim_stream_carbase|outof_idle01");
		m_outro = SePtr<SeInstanceAnimationStreamNode>(static_cast<SeInstanceAnimationStreamNode*>(outro.Get()));
	}
	{
		const SePtr<SeGraphNode> intro = m_base->FindChildWithTag("se_anim_stream_carbase|into_idle01");
		m_intro = SePtr<SeInstanceAnimationStreamNode>(static_cast<SeInstanceAnimationStreamNode*>(intro.Get()));
	}
	if (m_idle != 0)
	{
		m_idle->Stop();
		m_idle->m_playLooped = 0;
		m_idle->m_weight = 1.0f;
	}
	if (m_outro != 0)
	{
		m_outro->Stop();
		m_outro->m_playLooped = 0;
		m_outro->m_weight = 1.0f;
	}
	if (m_intro != 0)
	{
		m_intro->Stop();
		m_intro->m_playLooped = 0;
		m_intro->m_weight = 1.0f;
	}
}

void cCharacterLoader::SetupCharacterWhenLoaded()
{
	if (m_base == 0)
	{
		return;
	}
	const SePtr<SeGraphNode> baseEntity(m_base->FindFirstDecendantInternalThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI).Get());
	if (baseEntity.Get() == 0)
	{
		return;
	}
	const ResourceData* const resource = m_characterResources.GetResource(m_fileName);
	if (resource == 0)
	{
		return;
	}
	SeProject* const project = static_cast<SeProject*>(resource->m_data);
	if (project == 0)
	{
		return;
	}
	m_character = SeCreateNode<SeInstanceTransformNode>();
	if (m_character == 0)
	{
		return;
	}
	baseEntity->AddChildTail(SePtr<SeGraphNode>(m_character));
	if (m_loaded == Hash("Locked"))
	{
		const SePtr<SeDefinitionNode> definition(SeApp::ms_pSingleton->FindNodeByUid(
			SlStringIdHash<109>::Calc("assets/default/frontend/questionmark/scenes/questionmarkholo_entity.mb:se_entity_root_questionmarkholo.model", kFnvOffsetBasis), 1, 1));
		if (definition.Get() != 0)
		{
			definition->Instance(0, m_character, 1);
		}
	}
	else if (m_loaded == Hash("Random"))
	{
		const SePtr<SeDefinitionNode> definition(SeApp::ms_pSingleton->FindNodeByUid(
			SlStringIdHash<111>::Calc("assets/default/frontend/questionmark/scenes/questionmarkwhite_entity.mb:se_entity_root_questionmarkwhite.model", kFnvOffsetBasis), 1, 1));
		if (definition.Get() != 0)
		{
			definition->Instance(0, m_character, 1);
		}
	}
	else
	{
		const RacerInfo* const racer = GameDatabase::GetRacer(m_loaded);
		if (racer == 0)
		{
			return;
		}
		SlStringT<char> name;
		name.Sprintf("%s_car.mb:", racer->m_pCharacterMayaFile);
		SePtr<SeDefinitionNode> definition(FindDefBySubString(project, name.AsChar()).Get());
		if (definition.Get() == 0)
		{
			name.Sprintf("%s_car.mb:", racer->m_pName);
			definition = FindDefBySubString(project, name.AsChar());
		}
		if (definition.Get() != 0)
		{
			const SePtr<SeInstanceNode> car(definition->Instance(0, m_character, 1).Get());
			if (car.Get() != 0)
			{
				FindLocator(SePtr<SeGraphNode>(car.Get()), "locator_flipout");
				SlStringT<char> anim;
				anim.Sprintf("se_anim_stream_%scar|driveidle", racer->m_pName);
				SePtr<SeGraphNode> carAnimator;
				if (car->DerivesFrom(SeInstanceAnimatorNode::m_SE_RTTI))
				{
					carAnimator = SePtr<SeGraphNode>(car);
				}
				else
				{
					carAnimator = car->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI);
				}
				if (carAnimator.Get() != 0)
				{
					SePtr<SeDefinitionNode> stream(FindDefByTag(project, anim.AsChar()).Get());
					if (stream.Get() == 0)
					{
						anim.Sprintf("se_anim_stream_%s_car|driveidle", racer->m_pName);
						stream = FindDefByTag(project, anim.AsChar());
					}
					if (stream.Get() != 0)
					{
						// the instance kept as the stream (the original 0x008C8772 copies it: AddRef, the returned one released)
						const SePtr<SeInstanceAnimationStreamNode> animStream(stream.Get()->Instance(0, static_cast<SeInstanceNode*>(carAnimator.Get()), 1));
						if (animStream != 0)
						{
							animStream->Stop();
							animStream->m_weight = 1.0f;
							animStream->m_playLooped = 1;
							animStream->OnTrigger();
						}
					}
				}
				name.Sprintf("%s.mb:se_entity_%s.model", racer->m_pCharacterMayaFile, racer->m_pCharacterEntity);
				const SePtr<SeDefinitionNode> character(FindDefBySubString(project, name.AsChar()).Get());
				if (character.Get() != 0)
				{
					SePtr<SeInstanceNode> parent;
					const SePtr<SeGraphNode> attach(car->FindNodeByName(racer->m_pAttachPlayerToCar).Get());
					if (attach.Get() != 0 && attach->DerivesFrom(SeInstanceNode::m_SE_RTTI))
					{
						parent = SePtr<SeInstanceNode>(attach);
					}
					else
					{
						parent = car;
					}
					SePtr<SeInstanceNode> model;
					model = character->Instance(0, parent.Get(), 1);
					if (model.Get() != 0)
					{
						SlStringT<char> skeletonName;
						skeletonName.Sprintf("se_entity_%s_skeleton.model", racer->m_pCharacterEntity);
						const SePtr<SeGraphNode> skeleton(model->FindNodeByName(skeletonName.AsChar()).Get());
						if (skeleton.Get() != 0)
						{
							skeleton->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
						}
						anim.Sprintf("se_anim_stream_%s|driveidle", racer->m_pCharacterEntity);
						SePtr<SeGraphNode> animator;
						if (model->DerivesFrom(SeInstanceAnimatorNode::m_SE_RTTI))
						{
							animator = SePtr<SeGraphNode>(model);
						}
						else
						{
							animator = model->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI);
						}
						if (animator.Get() != 0)
						{
							const SePtr<SeDefinitionNode> stream(FindDefByTag(project, anim.AsChar()).Get());
							if (stream.Get() != 0)
							{
								// the instance kept as the stream (the original 0x008C8772 copies it: AddRef, the returned one released)
								const SePtr<SeInstanceAnimationStreamNode> animStream(stream.Get()->Instance(0, static_cast<SeInstanceNode*>(animator.Get()), 1));
								if (animStream != 0)
								{
									animStream->Stop();
									animStream->m_weight = 1.0f;
									animStream->m_playLooped = 1;
									animStream->OnTrigger();
								}
							}
						}
						model->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
					}
				}
			}
		}
		if (m_character != 0)
		{
			Se_TPointerArray<SeGraphNode > entities;
			SeGraphNodeFindVisitor visitor = { &entities };
			m_character->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
			for (unsigned int i = 0; i < entities.GetSize(); ++i)
			{
				SeInstanceEntityNode* const entity = static_cast<SeInstanceEntityNode*>(entities[i]);
				if (entity != 0)
				{
					entity->DebugDisableDynamicLods();
				}
			}
		}
	}
	SlSimdMath::SlVector4 position;
	float angleY;
	float angleZ;
	float angleX;
	GetViewPositionAndRotation(m_extraA, position, angleY, angleZ, angleX);
	SlSimdMath::SlMatrix4 matrix;
	SlSimdMath::SlMat::Identity().Store(matrix);
	SlMatrix_RotateLocalY(angleY * kDegreesToRadians, matrix);
	SlSimdMath::CopyMatrix(m_character->m_local, matrix);
	m_character->m_bLocalChanged = 1;
	m_character->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_character->m_initialMatrix, m_character->m_local);
	}
	m_character->SignalDirty();
	m_character->OnUpdatedWorldMatrix();
	unsigned int clear;
	unsigned int set = 0;
	if (m_secondary && m_window != 0)
	{
		clear = m_window->m_renderMask;
		const SePtr<SeWindowNode > mainNode = SeWindowManager::GetDefaultWindow();
		set = mainNode.Get()->m_renderMask;
	}
	else
	{
		if (m_window != 0)
		{
			set = m_window->m_renderMask;
		}
		const SePtr<SeWindowNode > mainNode = SeWindowManager::GetDefaultWindow();
		clear = mainNode.Get()->m_renderMask;
	}
	m_base->ModifyRenderMask(clear, set, 1);
}

// Update: the loader's steps (m_state): 1 waits for the base resources, sets them up and goes on
// to 5 (when it has a base model); 2 waits for the character, then places the base in front of the
// front end camera (the slot's view position and angles: turned about z then x, put at the
// position, then taken into the camera's space by the inverse of its view matrix), shows it, sets
// the character up and plays its intro (step 3) or its idle (step 4); 3 waits for the intro; 4
// starts over when another character is asked for (the idle stops and the outro plays, step 6,
// else the character unloads, step 5) or zooms in / out; 5 loads the asked-for character (step 2);
// 6 unloads after the outro; 7 zooms over a quarter second between m_zoomFrom / m_zoomTo and the
// scales m_zoomScaleB / m_zoomScaleC.
void cCharacterLoader::Update()
{
	switch (m_state)
	{
	case StateType_WaitBase:
		if (m_baseResources.IsLoaded())
		{
			SetupBaseWhenLoaded();
			m_state = m_base != 0 ? StateType_LoadCharacter : StateType_Idle;
		}
		break;
	case StateType_WaitCharacter:
	{
		if (IsLoadingFinished() == 0)
		{
			break;
		}
		if (static_cast<int>(m_loaded) != static_cast<int>(m_wanted))
		{
			m_loaded = 0;
			m_state = StateType_LoadCharacter;
			return;
		}
		SlSimdMath::SlVector4 position;
		float angleY;
		float angleZ;
		float angleX;
		GetViewPositionAndRotation(m_extraA, position, angleY, angleZ, angleX);
		SlSimdMath::SlMatrix4 local;
		SlSimdMath::SlMat(g_SlMatrix4_Identity).Store(local);
		SlMatrix_RotateLocalZ(angleZ * kDegreesToRadians, local);
		SlMatrix_RotateLocalX(angleX * kDegreesToRadians, local);
		local.row[3] = position;
		SlSimdMath::SlMat inverse = SlSimdMath::SlMat::Identity();
		const MayaCamera* const camera = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->m_pCamera;
		if (camera != 0)
		{
			const SeInstanceCameraNode* const view = camera->m_pBaseCamera;
			if (view != 0)
			{
				inverse = SlSimdMath::Inverse(SlSimdMath::SlMat(view->m_View));
			}
		}
		if (m_base != 0)
		{
			// the model put in front of the camera: local frame times the inverse of the camera's view
			SlSimdMath::Multiply(local, inverse).Store(m_base->m_local);
			m_base->m_bLocalChanged = 1;
			m_base->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				m_base->m_initialMatrix = m_base->m_local;
			}
			m_base->OnUpdatedWorldMatrix();
		}
		if (m_base != 0)
		{
			m_base->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
		}
		SetupCharacterWhenLoaded();
		FinishLoading();
		if (m_intro != 0)
		{
			m_intro->OnTrigger();
			m_state = StateType_Intro;
			return;
		}
		if (m_idle != 0)
		{
			m_idle->m_playLooped = 1;
			m_idle->OnTrigger();
		}
		m_state = StateType_Showing;
		return;
	}
	case StateType_Intro:
		if (m_intro->m_playing == 0)
		{
			m_intro->Stop();
			if (m_idle != 0)
			{
				m_idle->m_playLooped = 1;
				m_idle->OnTrigger();
			}
			m_state = StateType_Showing;
			return;
		}
		break;
	case StateType_Showing:
		if (static_cast<int>(m_loaded) != static_cast<int>(m_wanted))
		{
			if (m_idle != 0)
			{
				m_idle->Stop();
			}
			if (m_outro != 0)
			{
				m_outro->OnTrigger();
				m_state = StateType_Outro;
				return;
			}
			UnloadCharacterAndHideBase();
			m_state = StateType_LoadCharacter;
			return;
		}
		if (m_zoomingIn != 0)
		{
			PerformZoomIn();
			return;
		}
		if (m_zoomingOut != 0)
		{
			PerformZoomOut();
			return;
		}
		break;
	case StateType_LoadCharacter:
		if (static_cast<int>(m_loaded) != static_cast<int>(m_wanted))
		{
			PerformLoad();
			m_state = StateType_WaitCharacter;
			return;
		}
		break;
	case StateType_Outro:
		if (m_outro->m_playing == 0)
		{
			UnloadCharacterAndHideBase();
			m_state = StateType_LoadCharacter;
			return;
		}
		break;
	case StateType_Zoom:
	{
		SlSimdMath::SlVector4 position;
		float angleY;
		float angleZ;
		float angleX;
		GetViewPositionAndRotation(m_extraA, position, angleY, angleZ, angleX);
		m_zoomTimer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_zoomTimer;
		if (SlSimdMath::SlVec(_mm_set_ss(kZoomTime)).X() <= m_zoomTimer)
		{
			m_zoomTimer = kZoomTime;
			m_state = StateType_Showing;
		}
		const float t = m_zoomTimer * 4.0f;
		m_zoomScaleA = (m_zoomScaleC - m_zoomScaleB) * t + m_zoomScaleB;
		SlSimdMath::SlMatrix4 local = { { SlSimdMath::SlVec(m_zoomScaleA, 0.0f, 0.0f, 0.0f),
			SlSimdMath::SlVec(0.0f, m_zoomScaleA, 0.0f, 0.0f),
			SlSimdMath::SlVec(0.0f, 0.0f, m_zoomScaleA, 0.0f),
			SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f) } };
		SlMatrix_RotateLocalZ(angleZ * kDegreesToRadians, local);
		SlMatrix_RotateLocalX(angleX * kDegreesToRadians, local);
		(SlSimdMath::SlVec::Splat(t) * (SlSimdMath::SlVec(m_zoomTo) - SlSimdMath::SlVec(m_zoomFrom)) + SlSimdMath::SlVec(m_zoomFrom)).Store(local.row[3]);
		SlSimdMath::SlMat inverse = SlSimdMath::SlMat::Identity();
		const MayaCamera* const camera = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->m_pCamera;
		if (camera != 0)
		{
			const SeInstanceCameraNode* const view = camera->m_pBaseCamera;
			if (view != 0)
			{
				inverse = SlSimdMath::Inverse(SlSimdMath::SlMat(view->m_View));
			}
		}
		if (m_base != 0)
		{
			// the model put in front of the camera: local frame times the inverse of the camera's view
			SlSimdMath::Multiply(local, inverse).Store(m_base->m_local);
			m_base->m_bLocalChanged = 1;
			m_base->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				m_base->m_initialMatrix = m_base->m_local;
			}
			m_base->OnUpdatedWorldMatrix();
		}
		break;
	}
	}
}
