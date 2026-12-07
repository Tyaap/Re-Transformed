#include "SlMemory/Common/SlMemory.h"
#include "SlSceneSSAOFogTask.h"
#include "SlSceneSSAOTask.h"
#include "SlSceneTask.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"

class SlSceneManager;

// SSAO when it is on and the views are not in low quality (finalised with or without the fog), else
// the plain task for the fog setting
void SlSceneSSAOFogTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	if (context.m_fogParams.Z() == 0.0f)
	{
		if (m_ssaoTask->m_enabled != 0 && SlSceneSSAOTask::s_bMultiViewportLowQualityEnabled == 0)
		{
			m_ssaoTask->Process(context, manager);
			m_ssaoTask->Finalise(context, 0);
		}
		else
		{
			m_noFogTask->Process(context, manager);
		}
	}
	else
	{
		if (m_ssaoTask->m_enabled != 0 && SlSceneSSAOTask::s_bMultiViewportLowQualityEnabled == 0)
		{
			m_ssaoTask->Process(context, manager);
			m_ssaoTask->Finalise(context, 1);
		}
		else
		{
			m_withFogTask->Process(context, manager);
		}
	}
}

// a scene task named "Fog_Copy_SSAO" holding nothing yet
SlSceneSSAOFogTask::SlSceneSSAOFogTask()
{
	m_name = "Fog_Copy_SSAO";
}

int SlSceneSSAOFogTask::Id() const  // 0x0064C9D0
{
	return ClassId();
}

int SlSceneSSAOFogTask::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(SlSceneSSAOFogTask::Id()) || id == static_cast<unsigned int>(SlSceneCamera::ClassId());
}

// the tasks and the textures kept (the tasks arrive by value)
void SlSceneSSAOFogTask::Init(SlRenderContext&, SlSceneRef<SlSceneSSAOTask> ssao, SlSceneRef<SlSceneTask> withFog, SlSceneRef<SlSceneTask> noFog,
	const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth)
{
	m_withFogTask = withFog;
	m_ssaoTask = ssao;
	m_noFogTask = noFog;
	m_colour = colour;
	m_depth = depth;
}

// everything the task holds dropped
void SlSceneSSAOFogTask::OnDelete()
{
	m_withFogTask.Reset();
	m_ssaoTask.Reset();
	m_noFogTask.Reset();
	m_colour.Reset();
	m_depth.Reset();
}

void SlSceneSSAOFogTask::ReleaseRenderTargetsForResize()
{
	m_colour = SlResPtr<SlTexture>();
	m_depth = SlResPtr<SlTexture>();
}

// the window's new targets: the two textures the copy reads
void SlSceneSSAOFogTask::SetTargets(SlRenderContext&, const SlResPtr<SlTexture>& colour, const SlResPtr<SlTexture>& depth)
{
	m_colour = colour;
	m_depth = depth;
}
