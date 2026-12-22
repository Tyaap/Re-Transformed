// The fill behaviour of a water body: the physics flow velocity (x, z), the fill level and its target, the fill slope,
// fill rate and delay, drain rate and delay, the full level offset, the time, the flags (1 always filled, 2 use the
// flow speed) and the version. Fill aims at the full level (drain rate * drain delay + offset), Empty (unless always
// filled) at the empty level (minus fill rate * fill delay); when asked to, both jump there at once. TimeStep moves the
// level towards the target by the fill rate (rising) or the drain rate (falling).
#include "SeCore/Common/SeAttribute.h"
#include "Water13SimulationProperties.h"
#include "ClassWaterCallback.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "Water13Renderable.h"
#include "WaterManager.h"
#include "Water13FillTask.h"
#include <new>
#include <stdlib.h>

class SeMenu;

Water13SimulationProperties::Water13SimulationProperties()
	: m_physicsVelocityX(0.0f),
	m_physicsVelocityZ(0.0f),
	m_level(0.0f),
	m_fillSlope(20.0f),
	m_target(0.0f),
	m_fillRate(30.0f),
	m_fillDelay(0.0f),
	m_drainRate(30.0f),
	m_drainDelay(0.0f),
	m_fullOffset(10000.0f),
	m_fillScale(1.0f),
	m_time(0.0f),
	m_flags(1),
	m_maxFillValue(0.0f),
	m_placedStage(0),
	m_debugFlags(0)
{
}

namespace
{
	const unsigned int kFlag_AlwaysFilled = 1;

	// the fill task after its header: the callback, a spare word, the fill
	struct RenderableFillTask
	{
		typedef ClassWaterCallback<Water13Renderable> Callback;

		RenderableFillTask(Water13Renderable* renderable) : m_callback(renderable, &Water13Renderable::UpdateFill)
		{
		}

		Callback m_callback;
		unsigned int m_reserved;
		Water13FillParams m_fill;
	};
}

void Water13SimulationProperties::RegisterAttributes(SeAttribute* parent, SeMenu*)
{
	parent->AddChild("Always_Filled", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 0, 0xFFFFFFFF, 0);
	parent->AddChild("Fill_Slope", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fillSlope, 1, -1, 0xFFFFFFFF, 0)->SetSteps(0.1f, 1.0f, 0.1f, 10000.0f);
	parent->AddChild("Fill_Rate", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fillRate, 1, -1, 0xFFFFFFFF, 0)->SetSteps(1.0f, 10.0f, 0.0f, 10000.0f);
	parent->AddChild("Fill_Delay", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fillDelay, 1, -1, 0xFFFFFFFF, 0)->SetSteps(1.0f, 10.0f, 0.0f, 10000.0f);
	parent->AddChild("Drain_Rate", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_drainRate, 1, -1, 0xFFFFFFFF, 0)->SetSteps(1.0f, 10.0f, 0.0f, 10000.0f);
	parent->AddChild("Drain_Delay", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_drainDelay, 1, -1, 0xFFFFFFFF, 0)->SetSteps(1.0f, 10.0f, 0.0f, 10000.0f);
	parent->AddChild("PhysicsVelocityX", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_physicsVelocityX, 1, -1, 0xFFFFFFFF, 0)->SetSteps(0.1f, 1.0f, -10000.0f, 10000.0f);
	parent->AddChild("PhysicsVelocityZ", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_physicsVelocityZ, 1, -1, 0xFFFFFFFF, 0)->SetSteps(0.1f, 1.0f, -10000.0f, 10000.0f);
	parent->AddChild("Use_Flow_Speed", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 1, 0xFFFFFFFF, 0);
	parent->AddChild("FlagSerialise", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_flags, 1, -1, 0xFFFFFFFF, 0);
	parent->AddChild("Version", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_placedStage, 1, -1, 0xFFFFFFFF, 0);
}

void Water13SimulationProperties::TimeStep(float dt)
{
	if (!(dt > 0.0f))
	{
		return;
	}
	m_time = m_time + dt;
	// Not in the original, a test (opt-in): SART_TESTFILL=<seconds> sends the water down by its drain depth and back up
	// in turn, each that many seconds, so a race draws a moving fill level (always-filled water included)
	static const float testFill = getenv("SART_TESTFILL") != 0 ? static_cast<float>(atof(getenv("SART_TESTFILL"))) : 0.0f;
	if (testFill > 0.0f)
	{
		const int phase = static_cast<int>(m_time / testFill);
		if (phase != static_cast<int>((m_time - dt) / testFill))
		{
			const float full = m_drainDelay * m_drainRate + m_fullOffset;
			m_target = (phase & 1) != 0 ? full - (m_fillSlope > 4.0f ? m_fillSlope : 4.0f) * 2.0f : full;
		}
	}
	if (m_level < m_target)
	{
		m_level = dt * m_fillRate + m_level;
		if (!(m_level < m_target))
		{
			m_level = m_target;
		}
	}
	else if (m_target < m_level)
	{
		m_level = m_level - m_drainRate * dt;
		if (!(m_target < m_level))
		{
			m_level = m_target;
		}
	}
	UpdateRenderableFill();
}

void Water13SimulationProperties::Fill(bool immediately)
{
	const float target = m_drainDelay * m_drainRate + m_fullOffset;
	m_target = target;
	if (immediately)
	{
		m_level = target;
		UpdateRenderableFill();
	}
}

void Water13SimulationProperties::Empty(bool immediately)
{
	if ((m_flags & kFlag_AlwaysFilled) != 0)
	{
		return;
	}
	const float target = 0.0f - m_fillDelay * m_fillRate;
	m_target = target;
	if (immediately)
	{
		m_level = target;
		UpdateRenderableFill();
	}
}

// The renderable hears about the fill on the render thread: a water task (from the water manager) calls its UpdateFill
// with the debug flags, the inverse fill slope and the top of the fill (level plus slope). Setting the renderable sends
// it the fill at once.
void Water13SimulationProperties::UpdateRenderableFill()
{
	Water13Renderable* const renderable = m_renderable.Get();
	if (renderable == 0)
	{
		return;
	}
	// (the original's task is 48 bytes; the rate added makes it a 16-byte block larger)
	const unsigned int size = (sizeof(ClassWaterTaskHeader) + sizeof(RenderableFillTask) + 15) & ~15u;
	const WaterTaskLock lock;
	ClassWaterTaskHeader* const header = static_cast<ClassWaterTaskHeader*>(WaterManager::ms_pSE_RTTI_SINGLETON->AllocTask(size));
	RenderableFillTask* const task = new (header + 1) RenderableFillTask(renderable);
	header->m_dataOffset = offsetof(RenderableFillTask, m_fill);
	header->m_size = size;
	task->m_fill.m_debugFlags = m_debugFlags;
	task->m_fill.m_invSlope = 1.0f / m_fillSlope;
	task->m_fill.m_top = m_level + m_fillSlope;
	// not in the original: the level steps every physics step toward its target; the frame, drawn behind the newest
	// step, draws it moved back at this rate (Water13Quad_FillVertices)
	task->m_fill.m_rate = m_level < m_target ? m_fillRate : (m_target < m_level ? -m_drainRate : 0.0f);
}

void Water13SimulationProperties::SetRenderable(const SlResPtr<Water13Renderable>& renderable)
{
	m_renderable = renderable;
	UpdateRenderableFill();
}

// the most the water fills to, its full offset and the trough (target and level), refilled when
// flagged
void Water13SimulationProperties::SetMaxFillValue(float value)
{
	m_maxFillValue = value;
	m_fullOffset = (value + m_fillSlope) * m_fillScale;
	const float trough = 0.0f - m_fillDelay * m_fillRate;
	m_target = trough;
	m_level = trough;
	if ((m_flags & kFlag_AlwaysFilled) != 0)
	{
		Fill(true);
	}
}
