#include "SeDefinitionShadowNode.h"
#include "SeShadow.h"
#include "SeShadow_Attributes.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeWindow.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include <math.h>

SeShadowManager* SeShadowManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3A8

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the members set to their defaults.
SeDefinitionShadowNode::SeDefinitionShadowNode()
{
}

SE_RTTI* SeShadowManager::GetSE_RTTI() const  // 0x0054A5A0
{
	return &SeShadowManager::m_SE_RTTI;
}

SE_RTTI* SeShadowManager::GetSE_RTTIPtr() const
{
	return &SeShadowManager::m_SE_RTTI;
}

SeManagerBase* SeShadowManager::GetManager() const  // 0x0054A5B0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeShadowManager::GetManagerListVisible()  // 0x0054A5D0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeShadowManager::GetMetaFileSerialise() const  // 0x0054A5E0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeShadowManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0054A5F0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionShadowNode::GetSE_RTTI() const  // 0x0054A600
{
	return &SeDefinitionShadowNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionShadowNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionShadowNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionShadowNode::GetManager() const  // 0x0054A610
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionShadowNode::GetManagerListVisible()  // 0x0054A630
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionShadowNode::GetMetaFileSerialise() const  // 0x0054A650
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionShadowNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0054A660
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceShadowNode::GetSE_RTTI() const  // 0x0054A670
{
	return &SeInstanceShadowNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceShadowNode::GetSE_RTTIPtr() const
{
	return &SeInstanceShadowNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceShadowNode::GetManager() const  // 0x0054A680
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceShadowNode::GetManagerListVisible()  // 0x0054A6A0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceShadowNode::GetMetaFileSerialise() const  // 0x0054A6B0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceShadowNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0054A6C0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeShadowManager::SeShadowManager()
{
	m_lightMatrixDirty = 0;
}

// the light looks down: a rotation about x by pi + pi/4
void SeShadowManager::OnPostManagersInitialised()
{
	SlSimdMath::SlMatrixStack::PushUnitMatrix();
	SlSimdMath::SlMatrixStack::RotateX(3.9265928f);
	SlSimdMath::SlMatrixStack::GetMatrix(&m_lightMatrix);
	SlSimdMath::SlMatrixStack::PopMatrix();
}

SeShadowSettings::SeShadowSettings()
{
	m_pWindow = 0;
	m_unknown54 = 0;
	m_fAutoSplitLambda = 0.9f;
	m_fAutoSplitMaxDist = 400.0f;
	m_bAutoSplitDistances = 1;
	m_fLightDist = 800.0f;
	m_iNumSplits = 3;
	m_uCascadeDimensions[0] = 1024;
	m_fManualSplitDistance[0] = 20.0f;
	m_uCascadeDimensions[1] = 1024;
	m_uCascadeDimensions[2] = 1024;
	m_fManualSplitDistance[1] = 80.0f;
	m_uCascadeDimensions[3] = 1024;
	m_fManualSplitDistance[2] = 320.0f;
	m_fManualSplitDistance[3] = 640.0f;
	m_fBlendFactor = 0.8f;
	m_fFilterScale[0] = 2.0f;
	m_fFilterScale[1] = 2.0f;
	m_fFilterScale[2] = 4.0f;
	m_fFilterScale[3] = 8.0f;
	m_fBiasOffset = 0.01f;
	m_fBiasScale = 0.1f;
	m_fSoftness = 1.0f;
	SlSimdMath::SlMat::Identity().Store(m_fLightMatrix);
}

// a transform instance with the shadow settings
SeInstanceShadowNode::SeInstanceShadowNode()
{
}

// not in the original: a split that turns to the world sphere is drawn again. The task's first frame draws
// it as an ordinary split (fitted to a camera still at the origin), and these settings arrive after that
// frame; the world split is otherwise drawn only when the light changes or a camera is shown (at the race's
// start), so until then (a split screen countdown) its stale cell shadowed lit trees and walls.
static void UseWorldSphere(SlScenePSSMTask& task, unsigned int split)
{
	if (task.m_useWorldSphere[split] == 0)
	{
		task.m_useWorldSphere[split] = 1;
		task.m_splitDirty[split] = 1;
	}
}

// The window's shadow tasks take the settings. Quality 0 and 1 (the application's, unless the window
// has its own) use fixed cascades and biases, written back to the settings; other qualities use up
// to three cascades and, without automatic splits, the settings' split distances.
void SeInstanceShadowNode::OnUpdateShadowParams(SlRenderContext&, void* data)
{
	SeShadowSettings* const settings = static_cast<SeShadowSettings*>(data);
	const SlSceneRef<SlScenePSSMTask> task(settings->m_pWindow->m_pssmTask);
	const SlSceneRef<SlScenePSSMMaskTask> mask(settings->m_pWindow->m_pssmMaskTask);
	if (task.Get() != 0)
	{
		task->m_autoSplitDistances = settings->m_bAutoSplitDistances;
		const SeWindowNode* const window = settings->m_pWindow;
		const int quality = window->m_settings.m_hasShadowQuality != 0 ? window->m_settings.m_shadowQuality : SeApp::ms_pSingleton->m_settings.m_shadowLevel;
		const unsigned int most = task->m_maxCascades;
		switch (quality)
		{
		case 0:
			task->m_cascadeCount = most > 2 ? 2 : most;
			UseWorldSphere(*task.Get(), 1);
			task->m_splitDistance[0] = 17.5f;
			task->m_autoSplitDistances = 0;
			task->m_splitDistance[1] = 200.0f;
			settings->m_fBiasOffset = 0.06f;
			settings->m_fBiasScale = 0.0f;
			settings->m_fSoftness = 1.05f;
			break;
		case 1:
			task->m_cascadeCount = most > 3 ? 3 : most;
			UseWorldSphere(*task.Get(), 2);
			task->m_splitDistance[0] = 5.0f;
			task->m_splitDistance[1] = 40.0f;
			task->m_autoSplitDistances = 0;
			task->m_splitDistance[2] = 200.0f;
			settings->m_fBiasOffset = 0.02f;
			settings->m_fBiasScale = 0.0f;
			settings->m_fSoftness = 1.1f;
			break;
		default:
			// not in the original (three at most): a fourth split after the track's three, for the whole world as the last
			// one is at 0 and 1, so shadows have no end. Scenes without a caster of the world's (the menus') have no such
			// sphere: there it goes on from the third
			task->m_cascadeCount = most;
			if (most > 3)
			{
				if (task->m_worldSphere.m_sphere.W() > 0.0f)
				{
					UseWorldSphere(*task.Get(), 3);
				}
				else
				{
					task->m_useWorldSphere[3] = 0;
				}
			}
			settings->m_fSoftness = 1.0f;
			if (settings->m_bAutoSplitDistances == 0)
			{
				task.Get()->m_autoSplitDistances = 0;
				task.Get()->m_splitDistance[0] = settings->m_fManualSplitDistance[0];
				task.Get()->m_autoSplitDistances = 0;
				task.Get()->m_splitDistance[1] = settings->m_fManualSplitDistance[1];
				task.Get()->m_autoSplitDistances = 0;
				task.Get()->m_splitDistance[2] = settings->m_fManualSplitDistance[2];
				task.Get()->m_autoSplitDistances = 0;
				task.Get()->m_splitDistance[3] = settings->m_fManualSplitDistance[3];
			}
			break;
		}
		task->m_lambda = settings->m_fAutoSplitLambda;
		task->m_farthest = settings->m_fAutoSplitMaxDist;
		task->m_extent = settings->m_fLightDist;
		// not in the original: four splits fitted to the camera reach twice as far, and so does the light's view, whose depth
		// has to hold the wider last split
		if (task->m_cascadeCount > 3 && task->m_useWorldSphere[3] == 0)
		{
			task->m_farthest *= 2.0f;
			task->m_extent *= 2.0f;
		}
		else if (quality > 2 && task->m_size > 1024 && task->m_maxCascades > 3)
		{
			// not in the original: what a larger map gives is shared evenly: each step of the shadowlevel setting past 2 doubles
			// the size, for sqrt(2) times the distance and sqrt(2) times the sharpness (UpdateSplits leaves out a split that
			// then needs no less than the world's)
			const float reach = sqrtf(static_cast<float>(task->m_size) / 1024.0f);
			task->m_farthest *= reach;
			for (unsigned int i = 0; i < 3; ++i)
			{
				task->m_splitDistance[i] *= reach;
			}
		}
	}
	if (mask.Get() != 0)
	{
		mask->m_fade = settings->m_fBlendFactor;
		mask->m_filterScale[0] = settings->m_fFilterScale[0];  // (not used: SlScenePSSMMaskTask::s_blur)
		mask->m_filterScale[1] = settings->m_fFilterScale[1];
		mask->m_filterScale[2] = settings->m_fFilterScale[2];
		mask->m_filterScale[3] = settings->m_fFilterScale[3];
		mask->m_softNear = settings->m_fBiasOffset;
		mask->m_softFar = settings->m_fBiasScale;
		mask->m_softness = settings->m_fSoftness;
	}
}

// A shadow node made from the definition, under the given name or its own (with its timestamp).
SePtr<SeInstanceNode> SeDefinitionShadowNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceShadowNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceShadowNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

// A new light matrix from the manager goes along with this node's settings, as does the active window,
// to the render thread.
void SeInstanceShadowNode::OnRender()
{
	if (SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrixDirty != 0)
	{
		SlSimdMath::SlMat(SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrix).Store(m_settings.m_fLightMatrix);
		SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrixDirty = 0;
	}
	if (m_settings.m_pWindow != SeWindowManager::ms_pActiveWindow)
	{
		m_settings.m_pWindow = SeWindowManager::ms_pActiveWindow;
	}
	SlRenderer::AddRenderTask(this, &SeInstanceShadowNode::OnUpdateShadowParams, &m_settings, sizeof(m_settings));
}
