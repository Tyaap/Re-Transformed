#include "Libraries/Water/Common/Water13Simulation.h"
#include "SlRender/Common/SlRenderer.h"
#include "Water13Renderable.h"
#include "Water13SimulationProperties.h"
#include "Water13SplashTypes.h"
#include "WaterManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "WaterFloaterData.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/WaterSplashAudio.h"
#include "ClassWaterCallback.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SlMemory/Common/SlMemory.h"
#include "SimulationCoordinateQuadVisitor.h"
#include "Water13CircularSplash.h"
#include "Water13TidalWave.h"
#include "Water13SurfaceWaves.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kSimulationVersion = 9;
}

// whether the data block is of the version this build reads (this in ESI)
int Water13Simulation::CheckVersion() const
{
	if (m_version != kSimulationVersion)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\Water13Simulation.cpp", 0x32);
		SlDebugPrintf(SlDebugLevel_Fatal, "Incorrect water version %d should be %d.  Rebuild level or delete water from daecache.\n", m_version, kSimulationVersion);
		return 0;
	}
	return 1;
}

// the resource database's handlers for Water13Simulation (WaterRegistration::Create): the
// register handler answers whether the version is wrong
unsigned int Water13Simulation::Register(void* data, unsigned int, void*, unsigned int, void*)
{
	return static_cast<const ::Water13Simulation*>(data)->CheckVersion() == 0;
}

// unregistering: the manager stops simulating it
unsigned int Water13Simulation::UnRegister(void* data, unsigned int, void*, unsigned int, void*)
{
	WaterManager::ms_pSE_RTTI_SINGLETON->RemoveSimulation(static_cast<::Water13Simulation*>(data));
	return 1;
}

// the properties (in EAX) and, with some, their wave height from the scale
void Water13Simulation::SetProperties(Water13SimulationProperties* properties)
{
	m_pProperties = properties;
	if (properties != 0)
	{
		properties->SetMaxFillValue(m_maxFillValue);
	}
}

Water13Renderable* Water13Simulation::GetRenderable() const
{
	return m_pProperties->m_renderable.Get();
}

// the renderable's splashes go on the render thread
void Water13Simulation::DeleteRenderableSplashes(Water13Renderable* renderable)
{
	SlRenderer::AddRenderTask(renderable, &Water13Renderable::DeleteSplashes, 0, 0);
}

void Water13Simulation::DestroySplashes()
{
	m_pSplashes = 0;
	if (m_pProperties != 0)
	{
		DeleteRenderableSplashes(m_pProperties->m_renderable.Get());
	}
}

// How far the floater sits on the water: below the fill level by its rest depth, up by the height
// each splash gives its coordinate; the point along its direction, into world space.
void Water13Simulation::UpdateFloater(WaterFloaterData& floater, SlSimdMath::SlVector4& out)
{
	using namespace SlSimdMath;
	const Water13SimulationProperties* const properties = m_pProperties;
	float fill = (properties->m_level + properties->m_fillSlope - floater.m_coordinate.X()) / properties->m_fillSlope;
	if (fill < 0.0f)
	{
		fill = 0.0f;
	}
	else if (fill > 1.0f)
	{
		fill = 1.0f;
	}
	const float empty = 1.0f - fill;
	float height = -(empty * floater.m_coordinate.W());
	for (const Water13Splash* splash = m_pSplashes; splash != 0; splash = splash->m_pNext)
	{
		height += splash->GetHeight(floater.m_coordinate);
	}
	const SlVec position = SlVec::Splat(height) * SlVec(floater.m_direction) + SlVec(floater.m_origin);
	position.Store(out);
	TransformPoint(position, m_matrix).Store(out);
}

// The properties step, then every splash: one that has finished leaves the simulation's list at
// once and the renderable's list on the render thread.
void Water13Simulation::PreIntergrate(const SlSimdMath::SlVector4& step, float dt)
{
	if (m_pProperties == 0)
	{
		return;
	}
	m_pProperties->TimeStep(dt);
	Water13Splash* splash = m_pSplashes;
	Water13Splash* previous = 0;
	if (splash == 0)
	{
		return;
	}
	SlSimdMath::SlVector4 inverseStep;
	SlSimdMath::Recip(SlSimdMath::SlVec(step)).Store(inverseStep);
	do
	{
		Water13Splash* const next = splash->m_pNext;
		if (splash->PreIntergrate(step, inverseStep))
		{
			previous = splash;
		}
		else
		{
			if (previous != 0)
			{
				previous->m_pNext = next;
			}
			else
			{
				m_pSplashes = next;
			}
			if (RaceHandler::m_pWorld != 0)
			{
				RaceHandler::m_pWorld->m_pAudioManager->m_pWaterSplashAudio->RemoveSplash(splash);
			}
			QueueClassWaterObjectTask(WaterManager::ms_pSE_RTTI_SINGLETON, m_pProperties->m_renderable.Get(),
				reinterpret_cast<ClassWaterCallback<Water13Renderable>::Method>(&Water13Renderable::RemoveSplash), splash);
		}
		splash = next;
	} while (splash != 0);
}

// A new splash goes on the simulation's list, and a render task lists it on the renderable. The
// original passes `this` in edi or on the stack (link-time code generation).
void Water13Simulation::Splash(const SlSimdMath::SlVector4& point, Water13Visitors::SimulationCoordinateQuadVisitor& quad, const Water13CircularSplash::Definition& definition)
{
	if (m_pProperties == 0)
	{
		return;
	}
	Water13Splash* const splash = new (0x10) Water13CircularSplash::Splash(definition, quad.m_cell.m_position);
	splash->m_pNext = m_pSplashes;
	m_pSplashes = splash;
	QueueClassWaterObjectTask(WaterManager::ms_pSE_RTTI_SINGLETON, m_pProperties->m_renderable.Get(),
		reinterpret_cast<ClassWaterCallback<Water13Renderable>::Method>(&Water13Renderable::AddSplash), splash);
	if (RaceHandler::m_pWorld != 0)
	{
		RaceHandler::m_pWorld->m_pAudioManager->m_pWaterSplashAudio->AddSplash(splash, this, &definition, point);
	}
}

void Water13Simulation::Splash(Water13Visitors::SimulationCoordinateQuadVisitor& quad, const Water13TidalWave::Definition& definition)
{
	if (m_pProperties == 0)
	{
		return;
	}
	Water13Splash* const splash = new (0x10) Water13TidalWave::Splash(definition, quad.m_cell.m_position);
	splash->m_pNext = m_pSplashes;
	m_pSplashes = splash;
	QueueClassWaterObjectTask(WaterManager::ms_pSE_RTTI_SINGLETON, m_pProperties->m_renderable.Get(),
		reinterpret_cast<ClassWaterCallback<Water13Renderable>::Method>(&Water13Renderable::AddSplash), splash);
}

// The surface waves on the list blend to the new set; without any a new splash is made, as Splash
// makes the others.
void Water13Simulation::BlendToWaves(const Water13SurfaceWaves::Definition& waves, float time)
{
	for (Water13Splash* splash = m_pSplashes; splash != 0; splash = splash->m_pNext)
	{
		if (splash->GetClassUid() == SlStringIdHash<20>::Calc("Water13SurfaceWaves", kFnvOffsetBasis))
		{
			static_cast<Water13SurfaceWaves::Splash*>(splash)->OnUpdateDefinition(waves, time);
			return;
		}
	}
	Water13Splash* const splash = new (0x10) Water13SurfaceWaves::Splash(waves);
	splash->m_pNext = m_pSplashes;
	m_pSplashes = splash;
	QueueClassWaterObjectTask(WaterManager::ms_pSE_RTTI_SINGLETON, m_pProperties->m_renderable.Get(),
		reinterpret_cast<ClassWaterCallback<Water13Renderable>::Method>(&Water13Renderable::AddSplash), splash);
}
