#include "GameEffectScreenFade.h"
#include "SeCore/Common/SeRTTI.h"
#include "GameEffectScreenPortal.h"
#include "GameEffectScreenSplash.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include <stdlib.h>
#include "SuMTRand.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlCore/Common/SlStringT.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlRender/Common/SlDisplay.h"
#include "SeCore/Common/SeNodeBase_ExtraData.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeRender/Common/SeTexture.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SePtrBase.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/Common/SlTexture.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "MiniMapInstance.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "GameEffectScreenSplashShaders.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "VehicleAudioTweaks.h"
#include <string.h>
#include <new>
#include <math.h>

class SeMenu;
class SlSceneManager;

SlSceneRef<ScreenSplashRenderTask> ScreenSplashRenderTask_Create();  // 0x006560B0

float ScreenSplash_PickByThreshold(float value, float above, float otherwise, float threshold);
float ScreenSplash_EaseIn(float fromStart, float fromEnd, float toStart, float toEnd, float value);
float SlRemapRange(float fromStart, float fromEnd, float toStart, float toEnd, float value);
float ScreenSplash_SqrtRamp(float minimum, float maximum, float from, float to, float value);

namespace
{
	// the vector's initial value
	static const SlSimdConst::Vec4 kLavaParamsDefault = { { 1000.0f, 25.0f, 1.0f, 1.0f } };

	typedef SlResPtr<SlMaterial2> MaterialRef;

	const unsigned int kSplashTextureSlots = 8;
}

ScreenSplashManager* ScreenSplashManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3F4

// a value of one range mapped onto another
float SlRemapRange(float fromStart, float fromEnd, float toStart, float toEnd, float value)
{
	const float t = (value - fromStart) / (fromEnd - fromStart);
	return (toEnd - toStart) * t + toStart;
}

// from -> to along the square root of value's position in minimum -> maximum (nothing below minimum).
float ScreenSplash_SqrtRamp(float minimum, float maximum, float from, float to, float value)
{
	float ratio = (value - minimum) / (maximum - minimum);
	ratio = ratio > 0.0f ? static_cast<float>(sqrt(ratio)) : 0.0f;
	return from + ratio * (to - from);
}

// a value of one range eased (squared) onto another
float ScreenSplash_EaseIn(float fromStart, float fromEnd, float toStart, float toEnd, float value)
{
	const float t = (value - fromStart) / (fromEnd - fromStart);
	return toStart + (toEnd - toStart) * (t * t);
}

// one of two values: the first when the value is above the threshold, else the second
float ScreenSplash_PickByThreshold(float value, float above, float otherwise, float threshold)
{
	return threshold < value ? above : otherwise;
}

void ScreenSplashManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/water1.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/water1.bmp";
	m_SE_RTTI.m_pszCategory = "RaceWater";
}

// A splash node's reset clears its "showing" flag, its clock and its phase.
int ScreenSplashSgNode::OnReset()
{
	m_showing = 0;
	m_clock = 0.0f;
	m_phase = kPhase_Off;
	return 1;
}

int SeClockManager::IsFrameStepping() const
{
	if (m_stepMode == 0 || m_stepRequested == 1)
	{
		return 0;
	}
	return 1;
}

// the textures of the effect kind are there (0: the three normal maps, 1: the two colour maps, others none needed)
int ScreenSplashDefNode::HasTextures() const
{
	switch (m_iEffectType)
	{
	case EffectType_WaterSplash:
		return m_normalTextures[0].Get() != 0 && m_normalTextures[1].Get() != 0 && m_normalTextures[2].Get() != 0;
	case EffectType_LavaSplash:
		return m_colourTextures[0].Get() != 0 && m_colourTextures[1].Get() != 0;
	}
	return 1;
}

void ScreenSplashSgNode::UpdateEnableTask(SlRenderContext&, void* data)
{
	ScreenSplashRenderTask* const owner = m_renderTask.Get();
	const ScreenSplashUpdate* const update = static_cast<const ScreenSplashUpdate*>(data);
	m_renderParams = update->m_params;
	for (int i = 0; i < 5; ++i)
	{
		owner->m_renderRates[i] = update->m_rates[i];
	}
	owner->m_renderClock = update->m_clock;
	owner->m_renderAnimTime = update->m_animTime;
	owner->m_renderTick = update->m_tick;
	owner->m_enabled = 1;
	owner->m_pSecondPass->m_enabled = 1;
}

void ScreenSplashSgNode::DisableTask(SlRenderContext&, void*)
{
	ScreenSplashRenderTask* const owner = m_renderTask.Get();
	owner->m_enabled = 0;
	owner->m_pSecondPass->m_enabled = 0;
}

void ScreenSplashRenderTask::Destroy(SlRenderContext& context)
{
	if (m_pWindow->m_bRenderDeferred != 0)
	{
		{
			const SlSceneRef<SlSceneTask> self(this);
			m_pWindow->RemoveDeferredRenderTask(context, self);
		}
		const SlSceneRef<SlSceneTask> secondPass(m_pSecondPass);
		m_pWindow->RemoveDeferredRenderTask(context, secondPass);
	}
	m_pQuad = SlResPtr<SlPrimitive>();
	m_pOwner = 0;
	m_pWindow = static_cast<SeWindowNode*>(0);
	m_pToneMapping = SlSceneRef<SlSceneTonalBloomColourGradingTask>();
	m_pSecondPass = SlSceneRef<SlSecondPassTask>();
}

// render-thread task: the render task destroyed and released
void ScreenSplashSgNode::OnDeleteTask(SlRenderContext& context, void*)
{
	if (m_renderTask.Get() != 0)
	{
		m_renderTask->Destroy(context);
		m_renderTask = SlSceneRef<ScreenSplashRenderTask>();
	}
}

void ScreenSplashManager::DeleteFadeObject()
{
	m_fadeDefinition = static_cast<ASNDefinitionScreenFadeNode*>(0);
}

void ScreenSplashSgNode::Trigger(bool force)
{
	if (m_showing != 0 && !force)
	{
		return;
	}
	const ScreenSplashDefNode* const definition = GetDefinitionPtr<const ScreenSplashDefNode*>();
	const int type = definition->m_iEffectType;
	switch (type)
	{
	case ScreenSplashDefNode::EffectType_WaterSplash:
	{
		m_params.m_values[0] = 0.0f;
		m_params.m_values[1] = 1.0f;
		m_params.m_values[2] = 1.0f;
		m_phase = kPhase_ForcedIn;
		if (!force)
		{
			m_phase = kPhase_In;
		}
		m_animTime = definition->m_fAnimTime;
		m_params.m_values[4] = definition->m_fNormalTileScale;
		m_params.m_values[5] = definition->m_fNormalTileScale2;
		m_params.m_values[6] = definition->m_fNormalTileScale3;
		const float jitterX = RandDraw.genrand_f32(-m_params.m_values[4] * 0.25f, m_params.m_values[4] * 0.1f);
		const float jitterY = RandDraw.genrand_f32(-m_params.m_values[5] * 0.25f, m_params.m_values[5] * 0.1f);
		m_params.m_values[4] += jitterX;
		m_params.m_values[5] += jitterY;
		m_showing = 1;
		m_clock = 0.0f;
		if (force)
		{
			m_clock += 1.0f;
		}
		break;
	}
	case ScreenSplashDefNode::EffectType_LavaSplash:
	{
		m_phase = kPhase_ForcedIn;
		m_params.m_values[0] = 0.0f;
		m_params.m_values[1] = 0.0f;
		m_clock = 0.0f;
		m_showing = 1;
		m_animTime = definition->m_fAnimTime;
		m_params.m_values[2] = 0.0f;
		m_params.m_values[3] = 0.0f;
		m_params.m_values[10] = RandDraw.genrand_f32(0.0f, 1.0f);
		m_params.m_values[11] = RandDraw.genrand_f32(0.0f, 1.0f);
		const float first = RandDraw.genrand_f32(0.0f, 1.0f) * kTwoPi;
		m_params.m_values[12] = sinf(first);
		m_params.m_values[13] = cosf(first);
		m_params.m_values[14] = RandDraw.genrand_f32(0.0f, 1.0f);
		m_params.m_values[15] = RandDraw.genrand_f32(0.0f, 1.0f);
		const float second = RandDraw.genrand_f32(0.0f, 1.0f) * kTwoPi;
		m_params.m_values[16] = sinf(second);
		m_params.m_values[17] = cosf(second);
		break;
	}
	}
}

// Before the splash is drawn its material gets the textures of its effect, the texture of the scene and
// the constants: the effect's three scrolling layers and the fades.
static void ScreenSplash_LavaValues(const ScreenSplashDefNode* definition, float animTime, float clock, float* values);

void ScreenSplashSgNode::SetMaterial(SlRenderContext& context, const SlResPtr<SlTexture>& sceneTexture)
{
	const unsigned int kConstants_Buffer = 0;
	const unsigned int kSceneSampler = 3;

	ScreenSplashManager* const manager = ScreenSplashManager::ms_pSE_RTTI_SINGLETON;
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		return;
	}
	const ScreenSplashDefNode* const definition = static_cast<const ScreenSplashDefNode*>(m_pDefinition.Get());
	const int effect = definition->m_iEffectType;
	switch (effect)
	{
	case ScreenSplashDefNode::EffectType_WaterSplash:
		if (definition->m_normalTextures[0].Get() == 0 || definition->m_normalTextures[1].Get() == 0 || definition->m_normalTextures[2].Get() == 0)
		{
			return;
		}
		break;
	case ScreenSplashDefNode::EffectType_LavaSplash:
		if (definition->m_colourTextures[0].Get() == 0 || definition->m_colourTextures[1].Get() == 0)
		{
			return;
		}
		break;
	}
	switch (effect)
	{
	case ScreenSplashDefNode::EffectType_WaterSplash:
		manager->m_splashMaterial->SetTexture(context, 0, &definition->m_normalTextures[0]);
		manager->m_splashMaterial->SetTexture(context, 1, &definition->m_normalTextures[1]);
		manager->m_splashMaterial->SetTexture(context, 2, &definition->m_normalTextures[2]);
		manager->m_splashMaterial->SetTexture(context, kSceneSampler, &sceneTexture);
		break;
	case ScreenSplashDefNode::EffectType_LavaSplash:
		{
			manager->m_splashMaterial->SetTexture(context, 0, &definition->m_colourTextures[0]);
			manager->m_splashMaterial->SetTexture(context, 1, &definition->m_colourTextures[1]);
			manager->m_splashMaterial->SetTexture(context, kSceneSampler, &sceneTexture);
			SlSamplerState sampler;
			sampler.SetAddressU(SlTextureAddress_Wrap);
			sampler.SetAddressV(SlTextureAddress_Wrap);
			manager->m_splashMaterial->SetSamplerState(context, 0, sampler);
			manager->m_splashMaterial->SetSamplerState(context, 1, sampler);
		}
		break;
	}

	// the colour effect starts its five rows from these two zero vectors
	SlSimdMath::SlVector4 zeroRow;
	SlSimdMath::SlVector4 zeroTone;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(zeroTone);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(zeroRow);
	SlConstantBuffer* const buffer = manager->m_splashMaterial->m_pConstantBuffers[kConstants_Buffer];
	float* const constants = buffer != 0 ? buffer->Lock(context) : 0;
	const float* params = m_renderParams.m_values;
	// not in the original: the values at the frame's time (the water's moved on at their rates, clamped as the update
	// clamps them; the lava's ramps at the frame's clock)
	ScreenSplashParams framed;
	const ScreenSplashRenderTask* const task = m_renderTask.Get();
	if (task != 0)
	{
		float offset = SeTickRate::FrameOffsetSince(task->m_renderTick);
		offset = SeTickRate::ClampFrameOffset(offset);
		framed = m_renderParams;
		bool moved = false;
		if (definition->m_iEffectType == ScreenSplashDefNode::EffectType_WaterSplash)
		{
			static const int kMoving[5] = { 0, 1, 2, 3, 7 };
			for (int i = 0; i < 5; ++i)
			{
				if (task->m_renderRates[i] != 0.0f)
				{
					framed.m_values[kMoving[i]] += task->m_renderRates[i] * offset;
					moved = true;
				}
			}
			framed.m_values[0] = framed.m_values[0] < 0.0f ? 0.0f : (framed.m_values[0] > 1.0f ? 1.0f : framed.m_values[0]);
			framed.m_values[7] = framed.m_values[7] < 0.0f ? 0.0f : (framed.m_values[7] > 1.0f ? 1.0f : framed.m_values[7]);
		}
		else if (definition->m_iEffectType == ScreenSplashDefNode::EffectType_LavaSplash && task->m_renderAnimTime > 0.0f)
		{
			float clock = task->m_renderClock + offset;
			clock = clock < 0.0f ? 0.0f : (clock > task->m_renderAnimTime ? task->m_renderAnimTime : clock);
			ScreenSplash_LavaValues(definition, task->m_renderAnimTime, clock, framed.m_values);
			moved = true;
		}
		if (moved)
		{
			params = framed.m_values;
			++SeTickRate::g_statScreenFrames;
		}
	}
	switch (definition->m_iEffectType)
	{
	case ScreenSplashDefNode::EffectType_WaterSplash:
		constants[0] = definition->m_fRefractionScale * params[0];
		constants[1] = params[1];
		constants[2] = params[4];
		constants[3] = definition->m_fUVStretch;
		constants[4] = definition->m_fRefractionScale2 * params[0];
		constants[5] = params[2];
		constants[6] = params[5];
		constants[7] = definition->m_fUVStretch2;
		constants[8] = params[7];
		constants[9] = params[3];
		constants[10] = params[6];
		constants[11] = definition->m_fUVStretch3;
		break;
	case ScreenSplashDefNode::EffectType_LavaSplash:
		// the five rows go into the buffer a float at a time
		constants[0] = zeroRow.X();
		constants[1] = zeroRow.Y();
		constants[2] = zeroRow.Z();
		constants[3] = zeroRow.W();
		constants[4] = zeroRow.X();
		constants[5] = zeroRow.Y();
		constants[6] = zeroRow.Z();
		constants[7] = zeroRow.W();
		constants[8] = zeroRow.X();
		constants[9] = zeroRow.Y();
		constants[10] = zeroRow.Z();
		constants[11] = zeroRow.W();
		constants[12] = zeroTone.X();
		constants[13] = zeroTone.Y();
		constants[14] = zeroTone.Z();
		constants[15] = zeroTone.W();
		constants[16] = zeroRow.X();
		constants[17] = zeroRow.Y();
		constants[18] = zeroRow.Z();
		constants[19] = zeroRow.W();
		for (int i = 0; i < 7; ++i)
		{
			constants[i] = params[i];
		}
		constants[7] = 0.0f;
		constants[8] = params[7];
		constants[9] = params[8];
		constants[10] = params[9];
		constants[11] = context.m_toneMapping;
		for (int i = 0; i < 8; ++i)
		{
			constants[12 + i] = params[10 + i];
		}
		break;
	}
	constants[20] = definition->m_fCentreFadeAlphaMin;
	constants[21] = definition->m_fCentreFadeAlphaMax;
	constants[22] = definition->m_fCentreFadeDistMin;
	constants[23] = definition->m_fCentreFadeDistMax;
	constants[24] = definition->m_fVerticalFadeAlphaMin;
	constants[25] = definition->m_fVerticalFadeAlphaMax;
	constants[26] = definition->m_fVerticalFadeDistMin;
	constants[27] = definition->m_fVerticalFadeDistMax;
	manager->m_splashMaterial->UnlockConstants(kConstants_Buffer);
	manager->m_splashMaterial->Set(context, definition->m_iEffectType, 0);
}

void ScreenSplashRenderTask::Render(SlRenderContext& context, const SlResPtr<SlTexture>& texture)
{
	SlDisplay::BeginScene(context, 0);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	m_pOwner->SetMaterial(context, texture);
	m_pQuad->Draw(context);
	ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_splashMaterial->Unset(context);
	SlRenderer::PopViewport(context);
	SlDisplay::EndScene(context, 0);
}

// Class ids of the render / scene tasks: allocated on first use from the global counter
// into a function-local static (a guard bit and the id). Is compares an id with
// the class's own and then with its base's.
int SlSecondPassTask::Id() const
{
	return SlSecondPassTask::ClassId();
}

int SlSecondPassTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlSecondPassTask::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

// The second-pass task hands its first pass on to the task it holds: that task's second
// pass (Process2).
void SlSecondPassTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	// the held task is a splash or portal render task
	m_task.Get()->Process2(context, manager);
}

void SlSecondPassTask::SetTask(SlRenderContext&, SlSceneRef<SlSceneTask> task)
{
	m_task = task;
}

SlSecondPassTask::~SlSecondPassTask()
{
}

void ScreenSplashManager::DeleteSplashObject()
{
	m_splashDefinition = static_cast<ScreenSplashDefNode*>(0);
}

// the fade definition is not looked for: a fresh one when there is none
void ScreenSplashManager::CreateFadeObject()
{
	if (m_fadeDefinition.Get() == 0)
	{
		m_fadeDefinition = SeCreateNode<ASNDefinitionScreenFadeNode>();
	}
}

void ScreenSplashManager::DeleteScreenPortalObject()
{
	m_portalDefinition = static_cast<ScreenPortalDefNode*>(0);
}

// Each of the six texture hashes is kept while a game runs in the editor in the node's extra data
// ("..._Restore"), as ScreenPortalDefNode does with its one.
void ScreenSplashDefNode::StoreOrRestoreHashes(unsigned int store)
{
	static const unsigned int SrcHashes[6] =
	{
		SlStringIdHash<27>::Calc("m_uColorTextureNodeHash_0_", kFnvOffsetBasis),
		SlStringIdHash<27>::Calc("m_uColorTextureNodeHash_1_", kFnvOffsetBasis),
		SlStringIdHash<27>::Calc("m_uColorTextureNodeHash_2_", kFnvOffsetBasis),
		SlStringIdHash<28>::Calc("m_uNormalTextureNodeHash_0_", kFnvOffsetBasis),
		SlStringIdHash<28>::Calc("m_uNormalTextureNodeHash_1_", kFnvOffsetBasis),
		SlStringIdHash<28>::Calc("m_uNormalTextureNodeHash_2_", kFnvOffsetBasis)
	};
	static const unsigned int RestoreHashes[6] =
	{
		SlStringIdHash<34>::Calc("m_uColorTextureNodeHash_0_Restore", kFnvOffsetBasis),
		SlStringIdHash<34>::Calc("m_uColorTextureNodeHash_1_Restore", kFnvOffsetBasis),
		SlStringIdHash<34>::Calc("m_uColorTextureNodeHash_2_Restore", kFnvOffsetBasis),
		SlStringIdHash<35>::Calc("m_uNormalTextureNodeHash_0_Restore", kFnvOffsetBasis),
		SlStringIdHash<35>::Calc("m_uNormalTextureNodeHash_1_Restore", kFnvOffsetBasis),
		SlStringIdHash<35>::Calc("m_uNormalTextureNodeHash_2_Restore", kFnvOffsetBasis)
	};
	for (int i = 0; i < 6; ++i)
	{
		const unsigned int wanted = SrcHashes[i];
		SeAttribute* const root = &GetSE_RTTIPtr()->m_attributes;
		SeAttribute* attribute = root;
		if (root->m_name.GetHash() != wanted)
		{
			attribute = 0;
			for (unsigned int child = 0; child < root->m_children.GetSize(); ++child)
			{
				attribute = root->FindChildByHash(wanted, root->m_children[child]);
				if (attribute != 0)
				{
					break;
				}
			}
		}
		if (attribute != 0)
		{
			attribute->SetAttributePointer(this);
			SeExtraData* const extra = GetExtraData(RestoreHashes[i], store);
			if (extra != 0)
			{
				unsigned int* const saved = static_cast<unsigned int*>(extra->m_pValue.Get());
				unsigned int* const value = static_cast<unsigned int*>(attribute->m_pValue);
				if (store != 0)
				{
					*saved = *value;
				}
				else
				{
					*value = *saved;
				}
			}
		}
	}
}

SeOnGameResult ScreenSplashDefNode::OnGameStart(unsigned int restart)
{
	if (restart == 0 && SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		StoreOrRestoreHashes(1);
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

ScreenSplashSgNode::ScreenSplashSgNode()
{
	memset(&m_params, 0, sizeof(m_params));
	m_showing = 0;
	m_phase = kPhase_Off;
}

SE_RTTI* ScreenSplashSgNode::GetSE_RTTI() const
{
	return &ScreenSplashSgNode::m_SE_RTTI;
}

SE_RTTI* ScreenSplashSgNode::GetSE_RTTIPtr() const
{
	return &ScreenSplashSgNode::m_SE_RTTI;
}

int ScreenSplashSgNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int ScreenSplashSgNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void ScreenSplashSgNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* ScreenSplashSgNode::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// being triggered shows the splash (Trigger(true)).
void ScreenSplashSgNode::OnTrigger()
{
	Trigger(true);
}

SlSceneRef<SlSecondPassTask> SlSecondPassTask_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(SlSecondPassTask), 16);
	return SlSceneRef<SlSecondPassTask>(new (memory) SlSecondPassTask());
}

ScreenSplashManager::ScreenSplashManager()
{
	m_splashDefinition = static_cast<ScreenSplashDefNode*>(0);
	m_fadeDefinition = static_cast<ASNDefinitionScreenFadeNode*>(0);
	m_portalDefinition = static_cast<ScreenPortalDefNode*>(0);
}

SE_RTTI* ScreenSplashManager::GetSE_RTTI() const
{
	return &ScreenSplashManager::m_SE_RTTI;
}

SE_RTTI* ScreenSplashManager::GetSE_RTTIPtr() const
{
	return &ScreenSplashManager::m_SE_RTTI;
}

int ScreenSplashManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int ScreenSplashManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void ScreenSplashManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* ScreenSplashManager::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

void ScreenSplashManager::Close()
{
	m_splashMaterial = MaterialRef();
	m_fadeMaterial = MaterialRef();
	m_portalMaterial = MaterialRef();
}

// render-thread task queued by OnDeleteObjects
void ScreenSplashManager::DestroyStaticData(SlRenderContext& context, void*)
{
	m_splashDefinition = static_cast<ScreenSplashDefNode*>(0);
	m_splashMaterial = MaterialRef();
	m_fadeMaterial = MaterialRef();
	m_fadeDefinition = static_cast<ASNDefinitionScreenFadeNode*>(0);
	SlMaterialRegistration::UnregisterUserDefaultMaterial(context, g_ScreenSplashMaterial_Data, g_ScreenSplashMaterial_Size,
		g_ScreenSplashMaterial_Data2, g_ScreenSplashMaterial_Size2);
	SlMaterialRegistration::UnregisterUserDefaultMaterial(context, g_ScreenFadeMaterial_Data, g_ScreenFadeMaterial_Size,
		g_ScreenFadeMaterial_Data2, g_ScreenFadeMaterial_Size2);
}

// the definitions are dropped, then the members released in reverse order
ScreenSplashManager::~ScreenSplashManager()
{
	m_splashDefinition = static_cast<ScreenSplashDefNode*>(0);
	m_fadeDefinition = static_cast<ASNDefinitionScreenFadeNode*>(0);
	m_portalDefinition = static_cast<ScreenPortalDefNode*>(0);
}

ScreenSplashDefNode::ScreenSplashDefNode()
{
	m_fAnimTime = 3.0f;
	m_iEffectType = EffectType_WaterSplash;
	m_fRefractionScale = 0.1f;
	m_fScrollSpeed = 0.005f;
	m_fNormalTileScale = 0.8f;
	m_fUVStretch = 0.9f;
	m_fRefractionScale2 = 0.1f;
	m_fScrollSpeed2 = 0.001f;
	m_fNormalTileScale2 = 1.0f;
	m_fUVStretch2 = 0.0f;
	m_fUVStretch3 = 0.0f;
	m_fRefractionScale3 = 0.1f;
	m_fCentreFadeAlphaMin = 0.1f;
	m_fScrollSpeed3 = 0.001f;
	m_fNormalTileScale3 = 1.0f;
	m_fCentreFadeAlphaMax = 1.0f;
	m_fCentreFadeDistMin = 0.25f;
	m_fCentreFadeDistMax = 1.0f;
	m_fVerticalFadeAlphaMax = 1.0f;
	m_fVerticalFadeDistMax = 1.0f;
	m_fVerticalFadeAlphaMin = 0.1f;
	m_fVerticalFadeDistMin = 0.0f;
	m_fRampUpStartFraction = 0.01f;
	m_fRampUpEndFraction = 0.02f;
	m_fBasaltFadeEndFraction = 0.8f;
	m_fLavaFadeEndFraction = 0.5f;
	m_fMaxTexcoordStretch = 0.7f;
	m_fMaxTexcoordScroll = 0.15f;
	SlSimdMath::SlVec(kLavaParamsDefault.f).Store(m_lavaParams);
	m_tintColour.X() = 0.1f;
	m_tintColour.Y() = 0.1f;
	m_tintColour.Z() = 0.1f;
	m_tintColour.W() = 1.0f;
	for (int i = 0; i < 3; ++i)
	{
		m_uNormalTextureNodeHash[i] = 0;
		m_uColorTextureNodeHash[i] = 0;
	}
}

ScreenSplashDefNode::~ScreenSplashDefNode()
{
}

SE_RTTI* ScreenSplashDefNode::GetSE_RTTI() const
{
	return &ScreenSplashDefNode::m_SE_RTTI;
}

SE_RTTI* ScreenSplashDefNode::GetSE_RTTIPtr() const
{
	return &ScreenSplashDefNode::m_SE_RTTI;
}

int ScreenSplashDefNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int ScreenSplashDefNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void ScreenSplashDefNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* ScreenSplashDefNode::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SePtr<SeInstanceNode> ScreenSplashDefNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<ScreenSplashSgNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<ScreenSplashSgNode>(this, ownName,
			m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	return SePtr<SeInstanceNode>(instance.Get());
}

// render-thread task queued when the definition is scheduled for deletion: the shared splash
// material's eight texture slots are emptied, then the texture nodes and textures dropped
void ScreenSplashDefNode::ScheduleForDeleteTask(SlRenderContext& context, void*)
{
	for (unsigned int slot = 0; static_cast<int>(slot) < static_cast<int>(kSplashTextureSlots); ++slot)
	{
		const SlResPtr<SlTexture> none;
		ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_splashMaterial->SetTexture(context, slot, &none);
	}
	for (int i = 0; i < 3; ++i)
	{
		m_normalTextureNodes[i] = 0;
		m_normalTextures[i] = SlResPtr<SlTexture>();
		m_colourTextureNodes[i] = 0;
		m_colourTextures[i] = SlResPtr<SlTexture>();
	}
}

// the lava splash's ramps at a clock (values 0 to 3 of its parameters); the update and, uncapped, the frame (at its
// time) take them
static void ScreenSplash_LavaValues(const ScreenSplashDefNode* definition, float animTime, float clock, float* values)
{
	const float rampStart = definition->m_fRampUpStartFraction * animTime;
	const float started = ScreenSplash_PickByThreshold(rampStart, 1.0f, 0.0f, clock);
	const float rampEnd = definition->m_fRampUpEndFraction * animTime;
	float rampUp = ScreenSplash_SqrtRamp(rampStart, rampEnd, 1.0f, 0.0f, clock);
	if (rampUp < 0.0f)
	{
		rampUp = 0.0f;
	}
	else if (rampUp > 1.0f)
	{
		rampUp = 1.0f;
	}
	const float basaltEnd = definition->m_fBasaltFadeEndFraction * animTime;
	float basalt = ScreenSplash_SqrtRamp(rampEnd, basaltEnd, 0.0f, 1.0f, clock);
	if (basalt < 0.0f)
	{
		basalt = 0.0f;
	}
	else if (basalt > 1.0f)
	{
		basalt = 1.0f;
	}
	float lava = ScreenSplash_SqrtRamp(rampEnd, definition->m_fLavaFadeEndFraction * animTime, 0.0f, 1.0f, clock);
	if (lava < 0.0f)
	{
		lava = 0.0f;
	}
	else if (lava > 1.0f)
	{
		lava = 1.0f;
	}
	float stretch = ScreenSplash_EaseIn(rampEnd, basaltEnd, 0.0f, definition->m_fMaxTexcoordStretch, clock);
	if (stretch < 0.0f)
	{
		stretch = 0.0f;
	}
	else if (stretch > 1.0f)
	{
		stretch = 1.0f;
	}
	const float scroll = SlRemapRange(rampEnd, basaltEnd, 0.0f, definition->m_fMaxTexcoordScroll, clock);
	values[0] = started + rampUp + basalt;
	values[1] = rampUp + lava + started;
	values[2] = stretch;
	values[3] = scroll;
}

void ScreenSplashSgNode::OnUpdate()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	const ScreenSplashDefNode* const definition = static_cast<const ScreenSplashDefNode*>(m_pDefinition.Get());
	if (definition == 0 || m_renderTask.Get() == 0)
	{
		return;
	}
	if (SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepMode != 0 && SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepRequested != 1)
	{
		return;
	}
	const float dt = GetLocalTimeStep();
	// Not in the original: updated at every tick (Cache::UpdateNodes), the original's amounts a 60 Hz tick by its
	// length (SeTickRate). They go on while the game's time stands, as in the original.
	const float n = SeTickRate::N();
	const float alphaIn = SeTickRate::PerTick(0.3f, n);
	const float alphaOut = SeTickRate::PerTick(0.02f, n);
	const float tintOut = SeTickRate::PerTick(0.06f, n);
	const float scrollStep[3] = { SeTickRate::PerTick(definition->m_fScrollSpeed, n), SeTickRate::PerTick(definition->m_fScrollSpeed2, n),
		SeTickRate::PerTick(definition->m_fScrollSpeed3, n) };
	switch (definition->m_iEffectType)
	{
	case ScreenSplashDefNode::EffectType_WaterSplash:
		switch (m_phase)
		{
		case kPhase_Off:
			m_showing = 0;
			break;
		case kPhase_ForcedIn:
		case kPhase_In:
			if (m_phase == kPhase_ForcedIn)
			{
				m_params.m_values[7] = 1.0f;
			}
			else
			{
				m_params.m_values[7] = 0.0f;
			}
			if (m_params.m_values[0] >= 1.0f)
			{
				m_params.m_values[0] = 1.0f;
				m_phase = kPhase_Hold;
			}
			else
			{
				m_params.m_values[0] = m_params.m_values[0] + alphaIn;
			}
			break;
		case kPhase_Hold:
		{
			m_params.m_values[7] = m_params.m_values[7] - tintOut;
			const float clock = m_clock + dt;
			m_clock = clock;
			if (m_animTime < clock)
			{
				m_phase = kPhase_Out;
			}
			if (m_params.m_values[7] < 0.0f)
			{
				m_params.m_values[7] = 0.0f;
			}
			break;
		}
		case kPhase_Out:
		{
			const float alpha = m_params.m_values[0] - alphaOut;
			m_params.m_values[0] = alpha;
			if (alpha < 0.0f)
			{
				m_phase = kPhase_Off;
				m_params.m_values[0] = 0.0f;
			}
			const float tint = m_params.m_values[7] - tintOut;
			m_params.m_values[7] = tint;
			if (tint < 0.0f)
			{
				m_params.m_values[7] = 0.0f;
			}
			break;
		}
		}
		if (m_showing != 0)
		{
			const float speed = (m_animTime - m_clock) / m_animTime + 0.1f;
			const float scroll0 = m_params.m_values[1] - speed * scrollStep[0];
			m_params.m_values[1] = scroll0;
			if (scroll0 < 0.0f)
			{
				m_params.m_values[1] = 1.0f / m_params.m_values[4];
			}
			const float scroll1 = m_params.m_values[2] - scrollStep[1] * speed;
			m_params.m_values[2] = scroll1;
			if (scroll1 < 0.0f)
			{
				m_params.m_values[2] = 1.0f / m_params.m_values[5];
			}
			const float scroll2 = m_params.m_values[3] - scrollStep[2] * speed;
			m_params.m_values[3] = scroll2;
			if (scroll2 < 0.0f)
			{
				m_params.m_values[3] = 1.0f / m_params.m_values[6];
			}
		}
		break;
	case ScreenSplashDefNode::EffectType_LavaSplash:
		if (m_phase == kPhase_ForcedIn)
		{
			const float clock = m_clock + dt;
			m_clock = clock;
			ScreenSplash_LavaValues(definition, m_animTime, clock, m_params.m_values);
			m_params.m_values[4] = definition->m_lavaParams.X();
			m_params.m_values[5] = definition->m_lavaParams.Y();
			m_params.m_values[6] = definition->m_lavaParams.Z();
			m_params.m_values[7] = definition->m_tintColour.X();
			m_params.m_values[8] = definition->m_tintColour.Y();
			m_params.m_values[9] = definition->m_tintColour.Z();
			if (m_animTime < m_clock)
			{
				m_showing = 0;
				m_phase = kPhase_Off;
			}
		}
		break;
	}
	if (m_phase != kPhase_Off && GetDefinitionPtr() != 0)
	{
		const float kVisible = 1.1920929e-07f;
		// not in the original: with the parameters go the water values' rates (a second; from the update's own steps,
		// as they will move by the next update) and the lava clock, for the frame's time (SetMaterial)
		ScreenSplashUpdate update;
		update.m_params = m_params;
		for (int i = 0; i < 5; ++i)
		{
			update.m_rates[i] = 0.0f;
		}
		update.m_clock = m_clock;
		update.m_animTime = 0.0f;
		update.m_tick = SeTickRate::g_simTick;
		if (dt > 0.0f && definition->m_iEffectType == ScreenSplashDefNode::EffectType_WaterSplash)
		{
			switch (m_phase)
			{
			case kPhase_ForcedIn:
			case kPhase_In:
				update.m_rates[0] = m_params.m_values[0] < 1.0f ? alphaIn / dt : 0.0f;
				break;
			case kPhase_Hold:
				update.m_rates[4] = m_params.m_values[7] > 0.0f ? -tintOut / dt : 0.0f;
				break;
			case kPhase_Out:
				update.m_rates[0] = -alphaOut / dt;
				update.m_rates[4] = m_params.m_values[7] > 0.0f ? -tintOut / dt : 0.0f;
				break;
			}
			if (m_showing != 0 && m_animTime > 0.0f)
			{
				const float speed = (m_animTime - m_clock) / m_animTime + 0.1f;
				update.m_rates[1] = -speed * scrollStep[0] / dt;
				update.m_rates[2] = -speed * scrollStep[1] / dt;
				update.m_rates[3] = -speed * scrollStep[2] / dt;
			}
		}
		else if (definition->m_iEffectType == ScreenSplashDefNode::EffectType_LavaSplash && m_phase == kPhase_ForcedIn)
		{
			update.m_animTime = m_animTime;
		}
		const ScreenSplashUpdate* const shown = &update;
		switch (static_cast<const ScreenSplashDefNode*>(m_pDefinition.Get())->m_iEffectType)
		{
		case ScreenSplashDefNode::EffectType_WaterSplash:
			if (shown->m_params.m_values[0] > kVisible)
			{
				SlRenderer::AddRenderTask(this, &ScreenSplashSgNode::UpdateEnableTask, shown, sizeof(update));
				return;
			}
			break;
		case ScreenSplashDefNode::EffectType_LavaSplash:
			if (shown->m_params.m_values[0] > kVisible || m_params.m_values[1] > kVisible)
			{
				SlRenderer::AddRenderTask(this, &ScreenSplashSgNode::UpdateEnableTask, shown, sizeof(update));
				return;
			}
			break;
		}
	}
	SlRenderer::AddRenderTask(this, &ScreenSplashSgNode::DisableTask, 0, 0);
}

int ScreenSplashSgNode::OnCreatedObjectFromFile()
{
	return 1;
}

void ScreenSplashSgNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

ScreenSplashRenderTask::ScreenSplashRenderTask()
{
	m_name = "ScreenSplashRender";
	for (int i = 0; i < 5; ++i)
	{
		m_renderRates[i] = 0.0f;  // not in the original
	}
	m_renderClock = 0.0f;
	m_renderTick = 0;  // not in the original
	m_renderAnimTime = 0.0f;
}

// the members, in reverse order
ScreenSplashRenderTask::~ScreenSplashRenderTask()
{
}

int ScreenSplashRenderTask::Id() const
{
	return ScreenSplashRenderTask::ClassId();
}

int ScreenSplashRenderTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(ScreenSplashRenderTask::ClassId()))
	{
		return 1;
	}
	return id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}

void ScreenSplashRenderTask::Init(SlRenderContext& context, ScreenSplashSgNode* owner, const SePtr<SeWindowNode>& window)
{
	typedef SlSceneRef<SlSceneTask> SceneTaskRef;
	m_pOwner = owner;
	m_pQuad = CreateScreenQuad(context);
	m_pWindow = window;
	m_pSecondPass = SlSecondPassTask_Create();
	m_pSecondPass->m_name = m_name.AsChar();
	m_pSecondPass->SetTask(context, SceneTaskRef(this));
	m_pSecondPass->m_enabled = 0;
	if (m_pWindow->m_bRenderDeferred != 0)
	{
		m_pToneMapping = m_pWindow->GetToneMappingTask();
		m_pWindow->AddDeferredRenderTaskBefore(context, SceneTaskRef(this), SceneTaskRef(m_pToneMapping));
		m_pWindow->AddDeferredRenderTaskAfter(context, SceneTaskRef(m_pSecondPass), SceneTaskRef(m_pToneMapping));
	}
}

// The textures. A refraction splash (type 0) is ready with its three normal maps, a colour splash
// (type 1) with its first two colour textures; other types need none. When not ready, every
// texture is taken from its node hash (the normal maps falling back to the default drop textures
// when asked), and if still not ready the default drop textures are loaded as resources.
void ScreenSplashDefNode::FindTextureByHash(unsigned int nameHash, unsigned int nodeHash, SePtr<SeDefinitionTextureNode>& node, SlResPtr<SlTexture>& texture)
{
	const unsigned int typeHash = SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4;
	SePtr<SeDefinitionTextureNode> found = SeTextureManager::ms_pSE_RTTI_SINGLETON->FindDefinition(nameHash);
	if (found.Get() == 0 && nodeHash != 0)
	{
		found = static_cast<SeDefinitionTextureNode*>(SeTextureManager::ms_pSE_RTTI_SINGLETON->FindDefinition(nodeHash).Get());
	}
	if (found.Get() != 0)
	{
		node = found;
		texture = found->GetTexture();
	}
	else if (nameHash != 0)
	{
		const SlResPtr<SlTexture> resource = SlResourceDatabase::FindResourceByHash<SlTexture>(nameHash, typeHash, 1);
		if (resource.Get() != 0)
		{
			node = static_cast<SeDefinitionTextureNode*>(0);
			texture = resource;
		}
	}
}

SlSceneRef<ScreenSplashRenderTask> ScreenSplashRenderTask_Create()
{
	// (the original's 0x124 bytes, and the frame time state after them)
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(ScreenSplashRenderTask), 16);
	return SlSceneRef<ScreenSplashRenderTask>(new (memory) ScreenSplashRenderTask());
}

SlSecondPassTask::SlSecondPassTask()
{
}

// queues DestroyStaticData as a render task.
void ScreenSplashManager::OnDeleteObjects()
{
	SlRenderer::AddRenderTask(this, &ScreenSplashManager::DestroyStaticData, 0, 0);
}

void ScreenSplashManager::CreateSplashObject()
{
	if (m_splashDefinition.Get() == 0)
	{
		m_definitionLock.Lock();
		++m_definitionWalks;
		for (SeManagedNodeMap::const_iterator node = m_pDefinitions->begin(); node != m_pDefinitions->end(); ++node)
		{
			SeNodeBase* const definition = node->second;
			if (definition->IsA(ScreenSplashDefNode::m_SE_RTTI))
			{
				m_splashDefinition = static_cast<ScreenSplashDefNode*>(definition);
			}
		}
		--m_definitionWalks;
		m_definitionLock.Unlock();
		if (m_splashDefinition.Get() == 0)
		{
			m_splashDefinition = SeCreateNode<ScreenSplashDefNode>();
		}
	}
}

void ScreenSplashManager::CreateScreenPortalObject()
{
	if (m_portalDefinition.Get() == 0)
	{
		m_definitionLock.Lock();
		++m_definitionWalks;
		for (SeManagedNodeMap::const_iterator node = m_pDefinitions->begin(); node != m_pDefinitions->end(); ++node)
		{
			SeNodeBase* const definition = node->second;
			if (definition->IsA(ScreenPortalDefNode::m_SE_RTTI))
			{
				m_portalDefinition = static_cast<ScreenPortalDefNode*>(definition);
			}
		}
		--m_definitionWalks;
		m_definitionLock.Unlock();
		if (m_portalDefinition.Get() == 0)
		{
			m_portalDefinition = SeCreateNode<ScreenPortalDefNode>();
		}
	}
}

// Each of the three pairs of texture nodes gives the hash of its name and its texture; no node, no hash (the
// texture stays as it was).
void ScreenSplashDefNode::UpdateTextureNodeHashes()
{
	for (unsigned int i = 0; i < 3; ++i)
	{
		SeNodeBase* const normalNode = m_normalTextureNodes[i].Get();
		if (normalNode == 0)
		{
			m_uNormalTextureNodeHash[i] = 0;
		}
		else
		{
			m_uNormalTextureNodeHash[i] = FnvHashString(normalNode->GetName());
			m_normalTextures[i] = static_cast<SeDefinitionTextureNode*>(normalNode)->GetTexture();
		}
		SeNodeBase* const colourNode = m_colourTextureNodes[i].Get();
		if (colourNode == 0)
		{
			m_uColorTextureNodeHash[i] = 0;
		}
		else
		{
			m_uColorTextureNodeHash[i] = FnvHashString(colourNode->GetName());
			m_colourTextures[i] = static_cast<SeDefinitionTextureNode*>(colourNode)->GetTexture();
		}
	}
}

int ScreenSplashDefNode::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &ScreenSplashDefNode::ScheduleForDeleteTask, 0, 0);
	return SeDefinitionNode::OnScheduledForDeletion();
}

void ScreenSplashDefNode::InitialiseTextures(unsigned int useDefault)
{
	const unsigned int typeHash = SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4;
	unsigned int defaultHashes[3];
	defaultHashes[0] = SlStringIdHash<63>::Calc("assets/default/genericfx/sourceimages/drops_a_norm.tga.texture", kFnvOffsetBasis);
	defaultHashes[1] = SlStringIdHash<63>::Calc("assets/default/genericfx/sourceimages/drops_b_norm.tga.texture", kFnvOffsetBasis);
	defaultHashes[2] = SlStringIdHash<63>::Calc("assets/default/genericfx/sourceimages/drops_c_norm.tga.texture", kFnvOffsetBasis);
	if (HasTextures() == 0)
	{
		for (unsigned int i = 0; i < 3; ++i)
		{
			FindTextureByHash(m_uNormalTextureNodeHash[i], useDefault != 0 ? defaultHashes[i] : 0, m_normalTextureNodes[i], m_normalTextures[i]);
		}
		for (unsigned int i = 0; i < 3; ++i)
		{
			FindTextureByHash(m_uColorTextureNodeHash[i], 0, m_colourTextureNodes[i], m_colourTextures[i]);
		}
	}
	if (HasTextures() == 0 && useDefault != 0)
	{
		for (unsigned int i = 0; i < 3; ++i)
		{
			const SlResPtr<SlTexture> found = SlResourceDatabase::FindResourceByHash<SlTexture>(defaultHashes[i], typeHash, 1);
			m_normalTextures[i] = SlResPtr<SlTexture>(found.Get());
		}
	}
}

// render-thread task queued when the node gets its definition: makes the render task (disabled)
// and initialises it from the definition
void ScreenSplashSgNode::CreateTasks(SlRenderContext& context, void*)
{
	m_renderTask = ScreenSplashRenderTask_Create();
	m_renderTask->m_enabled = 0;
	m_renderTask->Init(context, this, m_window);
}

void ScreenSplashRenderTask::Process(SlRenderContext& context, SlSceneManager*)
{
	if (m_pOwner->GetDefinitionPtr() != 0 &&
			static_cast<const ScreenSplashDefNode*>(m_pOwner->m_pDefinition.Get())->m_iEffectType == ScreenSplashDefNode::EffectType_LavaSplash)
	{
		SlResPtr<SlTexture>& scene = m_pToneMapping->m_scene;
		const SlResPtr<SlTexture>& target = m_pWindow->m_targets[4];
		m_unchanged = 0;
		if (scene.Get() == m_pWindow->m_targets[6].Get())
		{
			m_unchanged = 1;
			return;
		}
		m_renderTarget.m_colour[0].m_texture = target;
		SlViewport_SetFromTexture(&target, &m_viewport);
		Render(context, scene);
		m_renderTarget.m_colour[0].m_texture = scene;
		m_pToneMapping->m_scene = target;
		return;
	}
	SlResPtr<SlTexture>& output = m_pToneMapping->m_output;
	const SlResPtr<SlTexture>& target = m_pWindow->m_targets[6];
	m_unchanged = 0;
	if (output.Get() == target.Get())
	{
		m_unchanged = 1;
		return;
	}
	m_renderTarget.m_colour[0].m_texture = output;
	m_viewport = m_pToneMapping->m_viewport;
	SlViewport_SetFromTexture(&target, &m_pToneMapping->m_viewport);
	m_pToneMapping->m_output = target;
}

// the second pass hands what was drawn back to the tone mapping task
void ScreenSplashRenderTask::Process2(SlRenderContext& context, SlSceneManager*)
{
	if (m_unchanged != 0)
	{
		return;
	}
	const ScreenSplashDefNode* const definition = static_cast<const ScreenSplashDefNode*>(m_pOwner->GetDefinitionPtr());
	if (definition != 0)
	{
		switch (definition->m_iEffectType)
		{
		case ScreenSplashDefNode::EffectType_WaterSplash:
			break;
		case ScreenSplashDefNode::EffectType_LavaSplash:
			m_pToneMapping->m_scene = m_renderTarget.m_colour[0].m_texture;
			return;
		}
	}
	Render(context, m_pToneMapping->m_output);
	m_pToneMapping->m_output = m_renderTarget.m_colour[0].m_texture;
	m_renderTarget.m_colour[0].m_texture = SlResPtr<SlTexture>();
	m_pToneMapping->m_viewport = m_viewport;
}

void ScreenSplashDefNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/water1.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons/water1.bmp";
	SeAttribute* const effectType = attributes->AddChild("EffectType", SeDataType(0x505, 0, 0x7FFFFFFF), &m_iEffectType, 1, -1, -1, 0);
	effectType->AddEnumValue("WaterSplash", 0);
	effectType->AddEnumValue("LavaSplash", 1);
	attributes->AddChild("---Refraction---", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("NormalMapTexture", SeDataType(0xA16, 0, 0x7FFFFFFF), &m_normalTextureNodes[0], 1, -1, -1, 0)->AddPickerType("SeDefinitionTextureNode");
	attributes->AddChild("refractionScale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fRefractionScale, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("ScrollSpeed", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fScrollSpeed, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("NormalTileScale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fNormalTileScale, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("UVStretch", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fUVStretch, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("NormalMapTexture2", SeDataType(0xA16, 0, 0x7FFFFFFF), &m_normalTextureNodes[1], 1, -1, -1, 0)->AddPickerType("SeDefinitionTextureNode");
	attributes->AddChild("refractionScale2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fRefractionScale2, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("ScrollSpeed2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fScrollSpeed2, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("NormalTileScale2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fNormalTileScale2, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("UVStretch2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fUVStretch2, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("NormalMapTexture3", SeDataType(0xA16, 0, 0x7FFFFFFF), &m_normalTextureNodes[2], 1, -1, -1, 0)->AddPickerType("SeDefinitionTextureNode");
	attributes->AddChild("refractionScale3", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fRefractionScale3, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("ScrollSpeed3", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fScrollSpeed3, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("NormalTileScale3", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fNormalTileScale3, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("UVStretch3", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fUVStretch3, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, -10000.0f, 10000.0f);
	attributes->AddChild("-", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("m_fCentreFadeAlphaMin", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fCentreFadeAlphaMin, 1, -1, -1, 0);
	attributes->AddChild("m_fCentreFadeAlphaMax", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fCentreFadeAlphaMax, 1, -1, -1, 0);
	attributes->AddChild("m_fCentreFadeDistMin", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fCentreFadeDistMin, 1, -1, -1, 0);
	attributes->AddChild("m_fCentreFadeDistMax", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fCentreFadeDistMax, 1, -1, -1, 0);
	attributes->AddChild("m_fVerticalFadeAlphaMin", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fVerticalFadeAlphaMin, 1, -1, -1, 0);
	attributes->AddChild("m_fVerticalFadeAlphaMax", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fVerticalFadeAlphaMax, 1, -1, -1, 0);
	attributes->AddChild("m_fVerticalFadeDistMin", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fVerticalFadeDistMin, 1, -1, -1, 0);
	attributes->AddChild("m_fVerticalFadeDistMax", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fVerticalFadeDistMax, 1, -1, -1, 0);
	attributes->AddChild("AnimTime", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fAnimTime, 1, -1, -1, 0)->SetSteps(0.00025f, 1.0f, 0.0f, 120.0f);
	attributes->AddChild("---Lava_Splash---", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("RampUpStartFraction", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fRampUpStartFraction, 1, -1, -1, 0)->SetSteps(0.00025f, 0.1f, 0.0f, 1.0f);
	attributes->AddChild("RampUpEndFraction", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fRampUpEndFraction, 1, -1, -1, 0)->SetSteps(0.00025f, 0.1f, 0.0f, 1.0f);
	attributes->AddChild("BasaltFadeEndFraction", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fBasaltFadeEndFraction, 1, -1, -1, 0)->SetSteps(0.00025f, 0.1f, 0.0f, 1.0f);
	attributes->AddChild("LavaFadeEndFraction", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fLavaFadeEndFraction, 1, -1, -1, 0)->SetSteps(0.00025f, 0.1f, 0.0f, 1.0f);
	attributes->AddChild("MaxTexcoordStretch", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fMaxTexcoordStretch, 1, -1, -1, 0)->SetSteps(0.00025f, 0.1f, -10.0f, 10.0f);
	attributes->AddChild("MaxTexcoordScroll", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fMaxTexcoordScroll, 1, -1, -1, 0)->SetSteps(0.00025f, 0.1f, -10.0f, 10.0f);
	attributes->AddChild("LavaColorMultiplier", SeDataType(kDataType_Quaternion, 0, 0x7FFFFFFF), &m_lavaParams, 1, -1, -1, 0);
	attributes->AddChild("TintColour", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_tintColour, 1, -1, -1, 0);
	attributes->AddChild("ColorMapTexture", SeDataType(0xA16, 0, 0x7FFFFFFF), &m_colourTextureNodes[0], 1, -1, -1, 0)->AddPickerType("SeDefinitionTextureNode");
	attributes->AddChild("ColorMapTexture2", SeDataType(0xA16, 0, 0x7FFFFFFF), &m_colourTextureNodes[1], 1, -1, -1, 0)->AddPickerType("SeDefinitionTextureNode");
	attributes->AddChild("ColorMapTexture3", SeDataType(0xA16, 0, 0x7FFFFFFF), &m_colourTextureNodes[2], 1, -1, -1, 0)->AddPickerType("SeDefinitionTextureNode");
	attributes->AddChild("m_uNormalTextureNodeHash_0_", SeDataType(0x60005, 0, 0x7FFFFFFF), &m_uNormalTextureNodeHash[0], 1, -1, -1, 0);
	attributes->AddChild("m_uNormalTextureNodeHash_1_", SeDataType(0x60005, 0, 0x7FFFFFFF), &m_uNormalTextureNodeHash[1], 1, -1, -1, 0);
	attributes->AddChild("m_uNormalTextureNodeHash_2_", SeDataType(0x60005, 0, 0x7FFFFFFF), &m_uNormalTextureNodeHash[2], 1, -1, -1, 0);
	attributes->AddChild("m_uColorTextureNodeHash_0_", SeDataType(0x60005, 0, 0x7FFFFFFF), &m_uColorTextureNodeHash[0], 1, -1, -1, 0);
	attributes->AddChild("m_uColorTextureNodeHash_1_", SeDataType(0x60005, 0, 0x7FFFFFFF), &m_uColorTextureNodeHash[1], 1, -1, -1, 0);
	attributes->AddChild("m_uColorTextureNodeHash_2_", SeDataType(0x60005, 0, 0x7FFFFFFF), &m_uColorTextureNodeHash[2], 1, -1, -1, 0);
	// the restore copies are only offered by the editor
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		attributes->AddChildRuntimeAttribute<unsigned int>(SlStringT<char>("m_uColorTextureNodeHash_0_Restore"), SeDataType(0x30005, 0, 0x7FFFFFFF), 0);
		attributes->AddChildRuntimeAttribute<unsigned int>(SlStringT<char>("m_uColorTextureNodeHash_1_Restore"), SeDataType(0x30005, 0, 0x7FFFFFFF), 0);
		attributes->AddChildRuntimeAttribute<unsigned int>(SlStringT<char>("m_uColorTextureNodeHash_2_Restore"), SeDataType(0x30005, 0, 0x7FFFFFFF), 0);
		attributes->AddChildRuntimeAttribute<unsigned int>(SlStringT<char>("m_uNormalTextureNodeHash_0_Restore"), SeDataType(0x30005, 0, 0x7FFFFFFF), 0);
		attributes->AddChildRuntimeAttribute<unsigned int>(SlStringT<char>("m_uNormalTextureNodeHash_1_Restore"), SeDataType(0x30005, 0, 0x7FFFFFFF), 0);
		attributes->AddChildRuntimeAttribute<unsigned int>(SlStringT<char>("m_uNormalTextureNodeHash_2_Restore"), SeDataType(0x30005, 0, 0x7FFFFFFF), 0);
	}
}

// the members: the window, then the render task
ScreenSplashSgNode::~ScreenSplashSgNode()
{
}

// render-thread task queued by OnGameStop: the textures are dropped, the texture node hashes
// restored and the textures taken again
void ScreenSplashDefNode::OnGameStopTask(SlRenderContext& context, void*)
{
	for (unsigned int slot = 0; static_cast<int>(slot) < static_cast<int>(kSplashTextureSlots); ++slot)
	{
		const SlResPtr<SlTexture> none;
		ScreenSplashManager::ms_pSE_RTTI_SINGLETON->m_splashMaterial->SetTexture(context, slot, &none);
	}
	for (int i = 0; i < 3; ++i)
	{
		m_normalTextureNodes[i] = 0;
		m_normalTextures[i] = SlResPtr<SlTexture>();
		m_colourTextureNodes[i] = 0;
		m_colourTextures[i] = SlResPtr<SlTexture>();
	}
	StoreOrRestoreHashes(0);
	InitialiseTextures(0);
}

int ScreenSplashDefNode::OnPostLoadResolve()
{
	if (SeGraphNode::OnPostLoadResolve() == 0)
	{
		return 0;
	}
	if ((SeApp::ms_pSingleton->m_appFlags & SeApp::kAppFlag_EditMode) != 0)
	{
		InitialiseTextures(0);
		UpdateTextureNodeHashes();
	}
	return 1;
}

// a full stop (type 0) clears the splashes on the render thread
SeOnGameResult ScreenSplashDefNode::OnGameStop(unsigned int stopType)
{
	if (stopType == 0)
	{
		SlRenderer::AddRenderTask(this, &ScreenSplashDefNode::OnGameStopTask, 0, 0);
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

// The node is told its viewport: it takes the viewport's window from the race world's camera
// manager and, once it has one, queues the making of its render task (as the portal node does).
void ScreenSplashSgNode::SetViewPort(unsigned int viewport)
{
	m_window = RaceHandler::m_pWorld->m_pCameraManager->GetViewportWindow(viewport);
	if (m_window.Get() != 0)
	{
		SlRenderer::AddRenderTask(this, &ScreenSplashSgNode::CreateTasks, 0, 0);
	}
}

void ScreenSplashManager::CreateStaticData(SlRenderContext& context, void*)
{
	const unsigned int kBlendAndDepth = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_AlphaTestEnable;
	const unsigned int kFadeStates = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_AlphaTestEnable;
	const unsigned int kFadeBlend = 0x541;

	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_BoatShadowShaderMaterial_Data, g_BoatShadowShaderMaterial_Size,
		g_BoatShadowShaderMaterial_Data2, g_BoatShadowShaderMaterial_Size2);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_MiniMapTrackShaderMaterial_Data, g_MiniMapTrackShaderMaterial_Size,
		g_MiniMapTrackShaderMaterial_Data2, g_MiniMapTrackShaderMaterial_Size2);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_ScreenSplashMaterial_Data, g_ScreenSplashMaterial_Size,
		g_ScreenSplashMaterial_Data2, g_ScreenSplashMaterial_Size2);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_ScreenFadeMaterial_Data, g_ScreenFadeMaterial_Size,
		g_ScreenFadeMaterial_Data2, g_ScreenFadeMaterial_Size2);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_ScreenPortalMaterial_Data, g_ScreenPortalMaterial_Size,
		g_ScreenPortalMaterial_Data2, g_ScreenPortalMaterial_Size2);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_JumboMapMaterial_Data, g_JumboMapMaterial_Size, g_JumboMapMaterial_Data2, g_JumboMapMaterial_Size2);

	m_splashMaterial = SlMaterial2_Allocate();
	m_splashMaterial->Instance(context, SlStringIdHash<27>::Calc("asr2_screensplash.material", kFnvOffsetBasis));
	{
		SlSamplerState sampler;
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_splashMaterial->SetSamplerState(context, 3, sampler);
	}
	{
		SlRenderState* const states = m_splashMaterial->m_stateCount != 0 ? m_splashMaterial->m_pStates : 0;
		states->m_values[0] &= ~kBlendAndDepth;
		states->m_masks[0] |= kBlendAndDepth;
		states->m_values2[0] &= ~kBlendAndDepth;
	}

	m_fadeMaterial = SlMaterial2_Allocate();
	m_fadeMaterial->Instance(context, SlStringIdHash<25>::Calc("asr2_screenfade.material", kFnvOffsetBasis));
	{
		SlRenderState* const states = m_fadeMaterial->m_stateCount != 0 ? m_fadeMaterial->m_pStates : 0;
		states->m_masks[0] |= kFadeStates;
		states->m_values2[0] &= ~kFadeStates;
		states->m_values[0] = (states->m_values[0] & ~kFadeStates) | kFadeBlend;
	}

	m_portalMaterial = SlMaterial2_Allocate();
	m_portalMaterial->Instance(context, SlStringIdHash<27>::Calc("asr2_screenportal.material", kFnvOffsetBasis));
	{
		SlSamplerState sampler;
		sampler.SetAddressU(SlTextureAddress_Clamp);
		sampler.SetAddressV(SlTextureAddress_Clamp);
		m_portalMaterial->SetSamplerState(context, 1, sampler);
	}
	{
		SlRenderState* const states = m_portalMaterial->m_stateCount != 0 ? m_portalMaterial->m_pStates : 0;
		states->m_values[0] &= ~kBlendAndDepth;
		states->m_masks[0] |= kBlendAndDepth;
		states->m_values2[0] &= ~kBlendAndDepth;
	}
}

int ScreenSplashManager::OnCreateObjects()
{
	SeManagerBase::OnCreateObjects();
	SlRenderer::AddRenderTask(this, &ScreenSplashManager::CreateStaticData, 0, 0);
	return 1;
}

// Deleting a splash node queues its render-thread teardown (ScreenSplashSgNode::OnDeleteTask),
// drops its window pointer and lets the instance finish.
int ScreenSplashSgNode::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &ScreenSplashSgNode::OnDeleteTask, 0, 0);
	m_window = static_cast<SeWindowNode*>(0);
	return SeInstanceNode::OnScheduledForDeletion();
}
