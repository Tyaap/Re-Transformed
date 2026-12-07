#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Doppelganger.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "GameEffectsManager.inl"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "GameEffectsManager.h"
#include "GameEffectParticleSystem.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtrBase.h"

#include "SlModel/Common/SlModel.h"
#include "SlSceneManager/Common/SlSceneModel.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlSampler.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "SeResource/Common/SeFile.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

#include "Track.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlCore/Common/SlDebug.h"
#include "SlCore/Common/SlColour.h"
#include "Libraries/Race/Source/Race_GameType_HotLap.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The ghost racer's model: its three vehicle models (m_models) and its vapour trail (m_trail).
// Hiding clears the models' visible flag and stops the trail.
//
// Assumed: the member names (m_position / m_matrix the kept transform, m_bumpMaterial /
// m_flatMaterial the ghost materials with and without tangents).
// Summoning a racer's ghost: its character scene (the racer file of the hash) gives the three
// vehicle models ("%s_car.mb", "%s_plane.mb", "%s_boat.mb" of the racer's name): unparented
// definition entities or animators whose names hold them are instanced, added to the track's
// scene hidden, and the render thread gives them the ghost materials (CreateAssets_Task makes
// them: the time attack hologram materials, with and without tangents, or the hologram model's
// own as a fallback; SetModelVisuals_Task colours them and puts them on the models).
// Exorcising lets the models go and puts their own materials back (CleanupAssets_Task).

namespace
{
	const int kNumModels = 3;
}

float g_Doppelganger_GhostBrightness = 25.0f;                         // 0x00BB47B4 (25)

void Doppelganger::Hide()
{
	for (int i = 0; i < kNumModels; ++i)
	{
		SeInstanceTransformNode* const model = m_models[i];
		if (model == 0)
		{
			continue;
		}
		model->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	SeInstanceNodeVapourTrail* const trail = m_trail;
	if (trail != 0)
	{
		trail->Stop();
	}
}

// Update: a negative model index hides the doppelganger. Switching to another model puffs a smoke
// effect (0x37C8A97F from the pool, on the new model, in the racer colour times 25, scale 3). The
// three models take the transform; only the chosen one shows. The transform is kept (position,
// matrix), and the trail is started when it is not emitting and follows the model.
void Doppelganger::Update(SlSimdMath::SlMatrix4& transform, int model, unsigned int)
{
	if (model < 0)
	{
		Hide();
		return;
	}
	const SlSimdMath::SlMatrix4& m = transform;
	if (model != m_model)
	{
		GameEffectParticleSystem* const smoke = static_cast<GameEffectParticleSystem*>(
			RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_RC_Transform));
		if (smoke != 0)
		{
			smoke->Reparent(m_models[model]);
			smoke->Restart();
			const RacerInfo* const racer = m_pRacer;
			const float r = (static_cast<float>(racer->m_colour.m_v[0]) / 255.0f) * 25.0f;
			const float g = (static_cast<float>(racer->m_colour.m_v[1]) / 255.0f) * 25.0f;
			const float b = (static_cast<float>(racer->m_colour.m_v[2]) / 255.0f) * 25.0f;
			smoke->SetColourModifier(smoke->GetSystem()->Get(), r, g, b, 1.0f, -1);
			smoke->SetScaleModifier(smoke->GetSystem()->Get(), 3.0f, -1);
		}
	}
	m_model = model;
	for (int i = 0; i < 3; ++i)
	{
		SeInstanceTransformNode* const node = m_models[i];
		if (node == 0)
		{
			continue;
		}
		SlSimdMath::CopyMatrix(node->m_local, m);
		node->m_bLocalChanged = 1;
		node->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
		}
		if (i == model)
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
		else
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
	m_position = m.row[3];
	SlSimdMath::CopyMatrix(m_matrix, m);
	SeInstanceNodeVapourTrail* const trail = m_trail;
	if (trail != 0)
	{
		if (trail->m_emitting == 0)
		{
			trail->Start(1.0f);
		}
		const SlSimdMath::SlVector4 offset = SlSimdMath::SlVec(0.0f, 0.5f, -1.0f, 0.0f);
		m_trail->Attach(m_models[model], offset);
	}
}

Doppelganger::Doppelganger()
{
	m_trail = static_cast<SeInstanceNodeVapourTrail*>(0);
	static const float kZero = 0.0f;
	SlSimdMath::SlVec(_mm_load1_ps(&kZero)).Store(m_position);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)).Store(m_matrix.row[0]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(m_matrix.row[1]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(m_matrix.row[2]);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(m_matrix.row[3]);
	m_pRacer = 0;
}

namespace
{
	// whether a material samples a normal map (a "gNormalTexture" binding among its first seven): a function of the
	// original's (name guessed): RecurseSetMaterial_Task leaves the loop for a separate
	// true path that releases the sampler, a return in line; CreateAssets_Task uses it too
	// in line at both callers in the original, no out-of-line copy
	inline bool HasNormalMap(SlRenderContext& context, SlMaterial2* material)
	{
		for (unsigned int slot = 0; slot < 7; ++slot)
		{
			const SlResPtr<SlSampler> sampler = material->GetSampler(context, slot);
			const bool normal = sampler.Get() != 0 && sampler->m_nameHash == SlStringIdHash<15>::Calc("gNormalTexture", kFnvOffsetBasis);
			if (normal)
			{
				return true;
			}
		}
		return false;
	}
}

Doppelganger::~Doppelganger()
{
}

void Doppelganger::InitTrail()
{
	if (m_trail.Get() != 0 || m_models[0] == 0)
	{
		return;
	}
	const SePtr<SeDefinitionNode> definition(
		RaceHandler::m_pWorld->m_pEffectsManager->GetVapourTrailDefinition());
	if (definition.Get() != 0)
	{
		m_trail = SePtr<SeInstanceNodeVapourTrail>(definition.Get()->Instance(0, static_cast<SeInstanceNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()), 1));
	}
	if (m_trail.Get() == 0)
	{
		return;
	}
	SlSimdMath::SlVector4 offset;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, -1.0f, 0.5f, 0.0f)).Store(offset);
	m_trail->m_colour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
	m_trail->m_pRacer = 0;
	m_trail->Attach(m_models[0], offset);
	m_trail->m_fadeStart = 0.1f;
	m_trail->m_fadeEnd = 0.5f;
	m_trail->m_fadeDuration = 5.0f;
	m_trail->m_trailParam3C = 0.5f;
	m_trail->m_trailParam30 = 0.25f;
	m_trail->SetMaterial("materials/genericfx/slipstream_constant.dae:slipstream_constant.material");
	m_trail->SetTexture("assets/default/genericfx/sourceimages/slipstream_a_diff.tga.texture");
	m_trail->m_mode = 2;
	m_trail->m_segmentLength = 0.35f;
	unsigned int colour = m_pRacer->m_colour.m_packed;
	SlColour_Lerp(reinterpret_cast<unsigned char*>(&colour), SlColourStatic<SlColourRGBA>::WHITE.m_v, 0.5f);
	m_trail->m_colour = colour;
	m_trail->Start(1.0f);
}

void Doppelganger::SetVisibility()
{
	InitTrail();
	unsigned int own = 0;
	unsigned int others = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = (RaceHandler::m_ppCar != 0 && 0 <= i && i < RaceHandler::m_iNumCarsInRace)
			? RaceHandler::m_ppCar[i]
			: 0;
		const unsigned int mask = racer->m_renderMask;
		if (mask == 0)
		{
			continue;
		}
		if (racer == m_pOwner)
		{
			own |= mask;
		}
		else
		{
			others |= mask;
		}
	}
	if ((others | own) == 0)
	{
		return;
	}
	for (int i = 0; i < 3; ++i)
	{
		SeInstanceTransformNode* const model = m_models[i];
		if (model != 0)
		{
			model->ModifyRenderMask(own, others, 1);
		}
	}
	SeInstanceNodeVapourTrail* const trail = m_trail;
	if (trail != 0)
	{
		trail->ModifyRenderMask(own, others, 1);
	}
}

void Doppelganger::RecurseSetMaterial_Task(SlRenderContext& context, const SePtr<SeInstanceNode>& node, const SlResPtr<SlMaterial2>& bumpMaterial,
	const SlResPtr<SlMaterial2>& flatMaterial, unsigned int noSiblings)
{
	if (node.Get() == 0)
	{
		return;
	}
	if (node->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0)
	{
		SeInstanceEntityNode* const entityNode = static_cast<SeInstanceEntityNode*>(node.Get());
		entityNode->SetForceForwardRenderTask(context, reinterpret_cast<void*>(1));
		SlSceneModel* const entity = entityNode->m_pSceneEntity.Get();
		if (entity != 0)
		{
			const SlResPtr<SlModel> model = entity->GetModel();
			if (model.Get() != 0)
			{
				const unsigned int count = model->m_materialCount;
				for (unsigned int i = 0; i < count; ++i)
				{
					const SlResPtr<SlMaterial2> material = model->GetMaterial(context, i);
					model->SetMaterial(context, i, HasNormalMap(context, material.Get()) ? bumpMaterial : flatMaterial);
				}
			}
		}
	}
	{
		// an instance node's children are instance nodes
		SeGraphNode* const first = node->m_pFirstChild;
		const SePtr<SeInstanceNode> child(static_cast<SeInstanceNode*>(first));
		RecurseSetMaterial_Task(context, child, bumpMaterial, flatMaterial, 0);
	}
	if (noSiblings == 0)
	{
		SeGraphNode* const next = node->m_pNextSibling;
		const SePtr<SeInstanceNode> sibling(static_cast<SeInstanceNode*>(next));
		RecurseSetMaterial_Task(context, sibling, bumpMaterial, flatMaterial, 0);
	}
}

void Doppelganger::SetModelVisuals_Task(SlRenderContext& context, void*)
{
	const RacerInfo* const racer = m_pRacer;
	if (racer == 0 || m_bumpMaterial.Get() == 0 || m_flatMaterial.Get() == 0)
	{
		return;
	}
	const float r = static_cast<float>(racer->m_colour.m_v[0]) / 255.0f * g_Doppelganger_GhostBrightness;
	const float g = static_cast<float>(racer->m_colour.m_v[1]) / 255.0f * g_Doppelganger_GhostBrightness;
	const float b = static_cast<float>(racer->m_colour.m_v[2]) / 255.0f * g_Doppelganger_GhostBrightness;
	SlConstantBuffer* const bumpConstants = m_bumpMaterial.Get()->m_pConstantBuffers[2];
	if (bumpConstants != 0)
	{
		bumpConstants->m_locked = 1;
		float* const colour = bumpConstants->m_platform.Lock(context);
		if (colour != 0)
		{
			colour[0] = r;
			colour[1] = g;
			colour[2] = b;
			colour[3] = 1.0f;
		}
	}
	SlConstantBuffer* const bumpUnlock = m_bumpMaterial.Get()->m_pConstantBuffers[2];
	if (bumpUnlock != 0)
	{
		bumpUnlock->m_locked = 0;
	}
	SlConstantBuffer* const flatConstants = m_flatMaterial.Get()->m_pConstantBuffers[2];
	if (flatConstants != 0)
	{
		flatConstants->m_locked = 1;
		float* const colour = flatConstants->m_platform.Lock(context);
		if (colour != 0)
		{
			colour[0] = r;
			colour[1] = g;
			colour[2] = b;
			colour[3] = 1.0f;
		}
	}
	SlConstantBuffer* const flatUnlock = m_flatMaterial.Get()->m_pConstantBuffers[2];
	if (flatUnlock != 0)
	{
		flatUnlock->m_locked = 0;
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		SeInstanceTransformNode* const model = m_models[i];
		if (model != 0)
		{
			const SePtr<SeInstanceNode> held(model);
			RecurseSetMaterial_Task(context, held, m_bumpMaterial, m_flatMaterial, 1);
		}
	}
}

void Doppelganger::CleanupAssets_Task(SlRenderContext& context, void*)
{
	if (m_bumpMaterial.Get() == 0 && m_flatMaterial.Get() == 0)
	{
		return;
	}
	const SlResPtr<SlMaterial2> simple =
		SlResourceDatabase::FindResourceByHash<SlMaterial2>(SlStringIdHash<18>::Calc("sesimple.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	if (simple.Get() != 0)
	{
		for (unsigned int i = 0; i < 3; ++i)
		{
			SeInstanceTransformNode* const model = m_models[i];
			if (model != 0)
			{
				const SePtr<SeInstanceNode> held(model);
				RecurseSetMaterial_Task(context, held, simple, simple, 1);
			}
		}
	}
	m_bumpMaterial.Reset();
	m_flatMaterial.Reset();
}

void Doppelganger::Exorcise()
{
	for (int i = 0; i < 3; ++i)
	{
		SeInstanceTransformNode* const model = m_models[i];
		if (model != 0)
		{
			model->RemoveFromGraph(1);
		}
		m_models[i] = static_cast<SeInstanceTransformNode*>(0);
	}
	SeInstanceNodeVapourTrail* const trail = m_trail;
	if (trail != 0)
	{
		trail->RemoveFromGraph(1);
		m_trail = static_cast<SeInstanceNodeVapourTrail*>(0);
	}
	if (m_bumpMaterial.Get() != 0)
	{
		SlRenderer::AddRenderTask(this, &Doppelganger::CleanupAssets_Task, 0, 0);
	}
}

void Doppelganger::Reset()
{
	Exorcise();
}

void Doppelganger::CreateAssets_Task(SlRenderContext& context, void*)
{
	const unsigned int bumpName = SlStringIdHash<93>::Calc("materials/gamemodes/trafficattackholo_03_tangents.dae:trafficattackholo_03_tangents.material", kFnvOffsetBasis);
	const unsigned int flatName = SlStringIdHash<97>::Calc("materials/gamemodes/trafficattackholo_03_notangents.dae:trafficattackholo_03_notangents.material", kFnvOffsetBasis);
	SlResPtr<SlMaterial2> bump = SlResourceDatabase::FindResourceByHash<SlMaterial2>(bumpName, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	SlResPtr<SlMaterial2> flat = SlResourceDatabase::FindResourceByHash<SlMaterial2>(flatName, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	if (bump.Get() == 0 || flat.Get() == 0)
	{
		// the hologram model's own materials instead
		unsigned int hash = kFnvOffsetBasis;
		for (const char* text = "assets/default/genericfx/scenes/timeattackholo_entity.mb:se_entity_timeattackholo.model"; *text != 0; ++text)
		{
			hash = hash * kFnvPrime ^ static_cast<int>(*text);
		}
		const SlResPtr<SlModel> model = SlResourceDatabase::FindResourceByHash<SlModel>(hash, 0x31912CA, 1);
		if (model.Get() != 0)
		{
			for (unsigned int i = 0; i < model->m_materialCount; ++i)
			{
				const SlResPtr<SlMaterial2> material = model->GetMaterial(context, i);
				if (material.Get() != 0)
				{
					if (HasNormalMap(context, material.Get()))
					{
						if (bump.Get() == 0)
						{
							bump = material;
						}
					}
					else if (flat.Get() == 0)
					{
						flat = material;
					}
				}
			}
		}
	}
	if (bump.Get() != 0)
	{
		if (m_bumpMaterial.Get() != 0)
		{
			SlDebugPrintf(SlDebugLevel_Error, "Not released old material yet!");
		}
		m_bumpMaterial = SlMaterial2_Allocate();
		m_bumpMaterial->Instance(context, bump);
	}
	if (flat.Get() != 0)
	{
		if (m_flatMaterial.Get() != 0)
		{
			SlDebugPrintf(SlDebugLevel_Error, "Not released old material yet!");
		}
		m_flatMaterial = SlMaterial2_Allocate();
		m_flatMaterial->Instance(context, flat);
	}
}

void Doppelganger::Summon(unsigned int racerHash)
{
	static const char* szPostFix[3] = { "%s_car.mb", "%s_plane.mb", "%s_boat.mb" };  // 0x00BB47B8
	Exorcise();
	SlStringT<char> file;
	GetRacerFilenameFromHash(racerHash, file);
	m_pRacer = GameDatabase::GetRacer(racerHash);
	ResourceData* const resource = g_pResourceManager->GetResource(file);
	if (resource == 0)
	{
		SlDebugPrintf(SlDebugLevel_Error, "Doppelganger:: Resource Not Found for ModelFileName : %s", file.AsChar());
		return;
	}
	if (m_pRacer == 0)
	{
		return;
	}
	// the resource's data is its scene file node
	const SePtr<SeNodeBase> scene(static_cast<SeNodeBase*>(resource->m_data));
	SeFile* const root = static_cast<SeFile*>(scene.Get());
	if (root != 0)
	{
		SlRenderer::AddRenderTask(this, &Doppelganger::CreateAssets_Task, 0, 0);
		for (int form = 0; form < 3; ++form)
		{
			char name[260];
			sprintf(name, szPostFix[form], m_pRacer->m_pName);
			const unsigned int count = static_cast<unsigned int>(InterlockedExchangeAdd(&root->m_definitions.m_count, 0));
			for (unsigned int i = 0; i < count; ++i)
			{
				SeDefinitionNode* const child = static_cast<SeDefinitionNode*>(root->m_definitions.m_ppItems[i]);
				if (child == 0 || !(child->DerivesFrom(SeDefinitionEntityNode::m_SE_RTTI) != 0 || child->DerivesFrom(SeDefinitionAnimatorNode::m_SE_RTTI) != 0))
				{
					continue;
				}
				if (child->GetParent().Get() != 0)
				{
					continue;
				}
				const char* childName = child->GetName();
				if (strstr(childName, name) == 0)
				{
					continue;
				}
				SlDebugPrintf(SlDebugLevel_Info, "Found Ghost Model : %s", childName);
				m_models[form] = SePtr<SeInstanceTransformNode>(child->Instance(0, 0, 1));
				SeInstanceTransformNode* const model = m_models[form];
				if (model != 0)
				{
					{
						const SePtr<SeGraphNode> added(model);
						RaceHandler::m_pTrack->m_pEffectsNode->AddChildTail(added);
					}
					model->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
					SlRenderer::AddRenderTask(this, &Doppelganger::SetModelVisuals_Task, 0, 0);
					break;
				}
			}
		}
	}
	m_model = 0;
}
