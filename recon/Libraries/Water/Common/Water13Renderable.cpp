// Forwards to the platform implementation.
#include "Water13Renderable.h"
#include "WaterSceneThread.h"
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "ClassWaterCallback.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "Water13SplashTypes.h"
#include "WaterManager.h"
#include "SlSceneManager/Common/SlSceneManager.inl"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlSimdTrig.h"
#include "Water13CircularSplash.h"
#include "Water13FillTask.h"
#include "Water13Quad.h"
#include "Water13SurfaceWaves.h"
#include "Water13TidalWave.h"
#include "WaterSceneTaskGuard.h"
#include "WaterSceneThread.h"
#include "SeGI/Common/SeGiTypes.h"
#include "SeGI/Common/SeGIManager.h"
#include "SeRender/Common/SeLight.h"
#include "SlRender/Common/SlLight.h"
#include "SlSceneManager/Common/SlSceneLight.h"
#include "SlCore/Common/SlDebug.h"
#include <xmmintrin.h>
#include <math.h>
#include <new>

namespace
{
	const int kWaterRenderableVersion = 12;
}

// whether the renderable's data block is of the version this build reads
int Water13Renderable::CheckVersion() const
{
	if (m_version != kWaterRenderableVersion)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\Water13Renderable.cpp", 30);
		SlDebugPrintf(SlDebugLevel_Fatal, "Incorrect water version %d should be %d.  Rebuild level or delete water from daecache.\n", m_version, kWaterRenderableVersion);
		return 0;
	}
	return 1;
}

// the resource database's register handler for Water13Renderable: checks the version, then queues
// OnRegister on the render thread
unsigned int Water13Renderable::Register(void* data, unsigned int, void*, unsigned int, void*)
{
	Water13Renderable* const renderable = static_cast<Water13Renderable*>(data);
	if (renderable->CheckVersion())
	{
		QueueClassWaterObjectTask(WaterManager::ms_pSE_RTTI_SINGLETON, renderable, &Water13Renderable::OnRegister, 0);
	}
	return 1;
}

unsigned int Water13Renderable::UnRegister(void* data, unsigned int, void*, unsigned int, void*)
{
	WaterSceneTask_WaitIdle();  // (its data is freed after this)
	QueueClassWaterObjectTask(WaterManager::ms_pSE_RTTI_SINGLETON, static_cast<Water13Renderable*>(data), &Water13Renderable::OnUnregister, 0);
	return 1;
}

void Water13Renderable::OnCreateStaticData(SlRenderContext& context, void* data)
{
	Water13Renderable_Platform::OnCreateStaticData(context, data);
}

void Water13Renderable::OnDestroyStaticData(SlRenderContext& context, void* data)
{
	Water13Renderable_Platform::OnDestroyStaticData(context, data);
}

// a renderable's data registered (a render-thread task): set up, then marked ready in the
// resource database
void Water13Renderable::OnRegister(void*)
{
	Water13Renderable_OnRegisterData(&m_batch.m_pData);
	SlResourceDatabase::SetReady(this, SlStringIdHash<18>::Calc("Water13Renderable", kFnvOffsetBasis) >> 4);
}

// a renderable's data unregistered (a render-thread task)
void Water13Renderable::OnUnregister(void*)
{
	Water13Renderable_OnUnregisterData();
	Water13Renderable_SetFillRate(this, 0.0f);  // not in the original: its fill speed forgotten
}

void Water13Renderable::ReleaseNode()
{
	SeNodeRelease::Release(m_shader);
}

// the render thread's fill task (from Water13SimulationProperties::UpdateRenderableFill): the debug
// flags and the inverse fill slope and the fill top splatted over vectors
void Water13Renderable::UpdateFill(void* data)
{
	const Water13FillParams* const fill = static_cast<const Water13FillParams*>(data);
	m_debugFlags = fill->m_debugFlags;
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_fillInvSlope[i] = fill->m_invSlope;
		m_fillTop[i] = fill->m_top;
	}
	// not in the original: the fill's speed, kept beside the renderable (whose layout is the resource's)
	Water13Renderable_SetFillRate(this, fill->m_rate);
}

// Not in the original: the renderables' fill speeds (a few renderables a track; a full table keeps the rest still)
namespace
{
	struct Water13FillRate
	{
		const void* volatile m_renderable;
		volatile float m_rate;
	};
	Water13FillRate g_Water13Renderable_FillRates[64];
}

void Water13Renderable_SetFillRate(const void* renderable, float rate)
{
	Water13FillRate* empty = 0;
	for (unsigned int i = 0; i < 64; ++i)
	{
		Water13FillRate& entry = g_Water13Renderable_FillRates[i];
		if (entry.m_renderable == renderable)
		{
			// a still fill gives its entry up (a renderable without one draws its fill as sent)
			entry.m_rate = rate;
			if (rate == 0.0f)
			{
				entry.m_renderable = 0;
			}
			return;
		}
		if (empty == 0 && entry.m_renderable == 0)
		{
			empty = &entry;
		}
	}
	if (empty != 0 && rate != 0.0f)
	{
		empty->m_rate = rate;
		empty->m_renderable = renderable;
	}
}

float Water13Renderable_FillRate(const void* renderable)
{
	for (unsigned int i = 0; i < 64; ++i)
	{
		const Water13FillRate& entry = g_Water13Renderable_FillRates[i];
		if (entry.m_renderable == renderable)
		{
			return entry.m_rate;
		}
	}
	return 0.0f;
}

void Water13Renderable::OnAddSplash(void* data)
{
	Water13Splash* const splash = static_cast<Water13Splash*>(data);
	splash->m_pNextRendered = m_pSplash;
	m_pSplash = splash;
}

// removes the splash from the list and deletes it; a splash not in the list is left alone
void Water13Renderable::OnRemoveSplash(void* data)
{
	Water13Splash* const splash = static_cast<Water13Splash*>(data);
	Water13Splash* previous = 0;
	for (Water13Splash* entry = m_pSplash; entry != 0; entry = entry->m_pNextRendered)
	{
		if (entry == splash)
		{
			if (previous != 0)
			{
				previous->m_pNextRendered = entry->m_pNextRendered;
			}
			else
			{
				m_pSplash = entry->m_pNextRendered;
			}
			delete entry;
			return;
		}
		previous = entry;
	}
}

void Water13Renderable::DeleteSplashes(SlRenderContext&, void*)
{
	while (m_pSplash != 0)
	{
		Water13Splash* const splash = m_pSplash;
		Water13Splash* const next = splash->m_pNextRendered;
		delete splash;
		m_pSplash = next;
	}
}

void Water13Renderable::UpdateLighting(const SlSimdMath::SlMatrix4& world)
{
	using SlSimdMath::SlVec;
	const SlVec zero = SlVec::Zero();
	SlVec lights = zero;

	SeLightManager* const manager = SeLightManager::ms_pSE_RTTI_SINGLETON;
	manager->m_instanceLock.Lock();
	++manager->m_instanceWalks;
	const SeManagedNodeMap::const_iterator end = manager->m_pInstances->end();
	for (SeManagedNodeMap::const_iterator entry = manager->m_pInstances->begin(); entry != end; ++entry)
	{
		SeInstanceLightNode* const node = static_cast<SeInstanceLightNode*>(entry->second);
		if (node != 0 && node->DerivesFrom(SeInstanceLightNode::m_SE_RTTI) != 0)
		{
			const SlSceneLight* const sceneLight = node->m_sceneLight.Get();
			if (sceneLight != 0 && sceneLight->m_light.Get() != 0 && sceneLight->m_light.Get()->m_type == SlLightType_Ambient)
			{
				lights = lights + SlVec(&sceneLight->m_light.Get()->m_colour.X());
			}
		}
	}
	--manager->m_instanceWalks;
	manager->m_instanceLock.Unlock();

	if (_mm_movemask_ps(_mm_cmpeq_ps(zero.m, lights.m)) == 0xF)
	{
		lights = SlVec(0.2f, 0.2f, 0.2f, 0.2f);
	}

	for (unsigned int i = 0; i < m_cellCount; ++i)
	{
		Water13GridCell& cell = m_pCells[i];
		const SlSimdMath::SlVector4* const axes = world.row;
		SlSimdMath::SlVector4 position;
		(SlVec(axes[0]) * SlVec::Splat(cell.m_centre.X())
			+ SlVec(axes[1]) * SlVec::Splat(cell.m_centre.Y())
			+ SlVec(axes[2]) * SlVec::Splat(cell.m_centre.Z())
			+ SlVec(axes[3])).Store(&position.X());

		SeGiLightingCell gi;
		zero.Store(&gi.m_rows[0].X());
		zero.Store(&gi.m_rows[1].X());
		zero.Store(&gi.m_rows[2].X());
		if (SeGIManager::ms_pSE_RTTI_SINGLETON->GetInterpolatedLighting(position, gi) == 1)
		{
			SlVec(gi.m_rows[0].W(), gi.m_rows[1].W(), gi.m_rows[2].W(), 1.0f).Store(&m_pCells[i].m_lighting.X());
			const SlVec local(m_pCells[i].m_normal);
			const SlVec normal = SlSimdMath::SplatY(local) * SlVec(axes[1])
				+ SlSimdMath::SplatX(local) * SlVec(axes[0])
				+ SlSimdMath::SplatZ(local) * SlVec(axes[2]);
			(SlSimdMath::SplatY(normal) * SlVec(gi.m_rows[0]) + SlVec(m_pCells[i].m_lighting)).Store(&m_pCells[i].m_lighting.X());
			(SlSimdMath::SplatZ(normal) * SlVec(gi.m_rows[1]) + SlVec(m_pCells[i].m_lighting)).Store(&m_pCells[i].m_lighting.X());
			(SlSimdMath::SplatX(normal) * SlVec(gi.m_rows[2]) + SlVec(m_pCells[i].m_lighting)).Store(&m_pCells[i].m_lighting.X());
		}
		else
		{
			lights.Store(&cell.m_lighting.X());
		}
	}
}
