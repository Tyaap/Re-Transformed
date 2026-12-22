// The surface waves: four waves over the whole water.
#include "Water13SurfaceWaves.h"
#include "ClassWaterCallback.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "Water13Renderable.h"
#include "Water13SplashTypes.h"
#include "WaterManager.h"
#include "SlSceneManager/Common/SlSceneManager.inl"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlSimdTrig.h"
#include "Water13CircularSplash.h"
#include "Water13Quad.h"
#include "Water13TidalWave.h"
#include "WaterSceneTaskGuard.h"
#include "WaterSceneThread.h"
#include "WaterWaveTypes.h"
#include "Water13SplashDefinition.h"
#include "Libraries/Race/Source/WaveGen.h"
#include <math.h>
#include "WaterSceneThread.h"
#include <new>

unsigned int Water13SurfaceWaves::Splash::GetClassUid() const
{
	return SlStringIdHash<20>::Calc("Water13SurfaceWaves", kFnvOffsetBasis);
}

// every kind of splash hands out its render data the same way
const void* Water13SurfaceWaves::Splash::GetRenderData() const
{
	return &m_renderData;
}

// a surface wave set laid on the water (Water13Simulation::SetSurfaceWaves makes it): starts at
// the definition with no blend
Water13SurfaceWaves::Splash::Splash(const Water13SurfaceWaves::Definition& definition)
{
	SlSimdMath::SlVec::Zero().Store(m_time);
	SlSimdMath::SlVec::Zero().Store(m_phase);
	SlSimdMath::SlVec::Zero().Store(m_renderPhase);
	SlSimdMath::SlVec::Zero().Store(m_renderPhaseSpeed);
	OnUpdateDefinition(definition, 0.0f);
}

// Surface waves. A steepness mask says, one bit per wave, which waves have that steepness; the
// table turns the bits into lane masks.
namespace
{
	union __declspec(align(16)) WaveLaneMask
	{
		unsigned int m_bits[4];
		float m_floats[4];
	};

	const unsigned int kAll = 0xFFFFFFFFu;

	// 0x00AABA00
	const WaveLaneMask kWaveLaneMasks[16] =
	{
		{ { 0, 0, 0, 0 } },{ { kAll, 0, 0, 0 } },{ { 0, kAll, 0, 0 } },{ { kAll, kAll, 0, 0 } },
		{ { 0, 0, kAll, 0 } },{ { kAll, 0, kAll, 0 } },{ { 0, kAll, kAll, 0 } },{ { kAll, kAll, kAll, 0 } },
		{ { 0, 0, 0, kAll } },{ { kAll, 0, 0, kAll } },{ { 0, kAll, 0, kAll } },{ { kAll, kAll, 0, kAll } },
		{ { 0, 0, kAll, kAll } },{ { kAll, 0, kAll, kAll } },{ { 0, kAll, kAll, kAll } },{ { kAll, kAll, kAll, kAll } }
	};

	// what the water's render thread gets each step
	struct SurfaceWavesUpdateTask
	{
		typedef ClassWaterCallback<Water13SurfaceWaves::Splash> Callback;

		SurfaceWavesUpdateTask(Water13SurfaceWaves::Splash* splash) : m_callback(splash, &Water13SurfaceWaves::Splash::OnUpdate)
		{
		}

		Callback m_callback;
		unsigned int m_reserved;
		SlSimdMath::SlVector4 m_phase;
		SlSimdMath::SlVector4 m_phaseSpeed;  // not in the original
	};
}

// Everything the wave shader needs from the amplitudes, frequencies and steepnesses. A wave's
// steepness 1, 2, 4 or 8 comes out of the lanes as a power of two.
void Water13SurfaceWaves::Splash::UpdateWaveConstants()
{
	typedef SlSimdMath::SlVec Vec;
	Vec(kWaveLaneMasks[m_steepnessMasks[0]].m_floats).Store(m_steepnessLanes[0]);
	const Vec lanes0(m_steepnessLanes[0]);
	Vec(kWaveLaneMasks[m_steepnessMasks[1]].m_floats).Store(m_steepnessLanes[1]);
	const Vec lanes1(m_steepnessLanes[1]);
	Vec(kWaveLaneMasks[m_steepnessMasks[2]].m_floats).Store(m_steepnessLanes[2]);
	const Vec lanes2(m_steepnessLanes[2]);

	const Vec half = SlSimdMath::SlVec(SlSimdMath::cHalf);
	const Vec one = SlSimdMath::SlVec(SlSimdMath::cOne);
	// the scale chosen lane by lane in the member (stored and read back after each choice)
	SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(half, one), lanes0), one).Store(m_steepnessScale);
	SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(Vec(0.125f, 0.125f, 0.125f, 0.125f), Vec(m_steepnessScale)), lanes1), Vec(m_steepnessScale)).Store(m_steepnessScale);
	const Vec scale = SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(Vec(0.0078125f, 0.0078125f, 0.0078125f, 0.0078125f), Vec(m_steepnessScale)), lanes2), Vec(m_steepnessScale));
	scale.Store(m_steepnessScale);
	(scale * half).Store(m_halfSteepnessScale);

	Vec power = SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(Vec(2.0f, 2.0f, 2.0f, 2.0f), one), lanes0), one);
	power = SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(Vec(4.0f, 4.0f, 4.0f, 4.0f), power), lanes1), power);
	power = SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(Vec(8.0f, 8.0f, 8.0f, 8.0f), power), lanes2), power);

	const Vec amplitude(m_renderData);
	(amplitude * half).Store(m_halfAmplitude);
	(Vec(m_frequency) * power).Store(m_slopeCos);
	(Vec(m_slopeCos) * Vec(m_halfAmplitude)).Store(m_slopeCos);
	(Vec(m_directionSin) * Vec(m_slopeCos)).Store(m_slopeSin);
	(Vec(m_directionCos) * Vec(m_slopeCos)).Store(m_slopeCos);

	// a float buffer, stored whole
	__declspec(align(16)) float powers[4];
	power.Store(powers);
	m_heightScale.X() = static_cast<float>(pow(0.5, static_cast<double>(powers[0])));
	m_heightScale.Y() = static_cast<float>(pow(0.5, static_cast<double>(powers[1])));
	m_heightScale.Z() = static_cast<float>(pow(0.5, static_cast<double>(powers[2])));
	m_heightScale.W() = static_cast<float>(pow(0.5, static_cast<double>(powers[3])));
	(Vec(m_phaseSpeed) * (Vec(m_heightScale) * amplitude * power)).Store(m_heightScale);
}

// At once, or (with a blend time) one wave after the other: each lane's timer starts one later
// than the last and the wave changes as its timer passes one.
void Water13SurfaceWaves::Splash::OnUpdateDefinition(const Water13SurfaceWaves::Definition& definition, float blendTime)
{
	typedef SlSimdMath::SlVec Vec;
	if (blendTime <= 0.0f)
	{
		Vec(definition.m_amplitude).Store(m_renderData);
		Vec(definition.m_directionCos).Store(m_directionCos);
		Vec(definition.m_directionSin).Store(m_directionSin);
		Vec(definition.m_frequency).Store(m_frequency);
		Vec(definition.m_amplitude).Store(m_amplitude);
		Vec(definition.m_phaseSpeed).Store(m_phaseSpeed);
		m_steepnessMasks[0] = definition.m_steepnessMasks[0];
		m_steepnessMasks[1] = definition.m_steepnessMasks[1];
		m_steepnessMasks[2] = definition.m_steepnessMasks[2];
		Vec(definition.m_directionCos).Store(m_targetDirectionCos);
		Vec(definition.m_directionSin).Store(m_targetDirectionSin);
		Vec(definition.m_frequency).Store(m_targetFrequency);
		Vec(definition.m_amplitude).Store(m_targetAmplitude);
		Vec(definition.m_phaseSpeed).Store(m_targetPhaseSpeed);
		m_targetSteepnessMasks[0] = definition.m_steepnessMasks[0];
		m_targetSteepnessMasks[1] = definition.m_steepnessMasks[1];
		m_targetSteepnessMasks[2] = definition.m_steepnessMasks[2];
		const Vec zero = Vec::Zero();
		zero.Store(m_blendRate);
		zero.Store(m_blendTimers);
		UpdateWaveConstants();
		return;
	}
	const float rate = static_cast<float>(5.0 / blendTime);
	Vec(definition.m_directionCos).Store(m_targetDirectionCos);
	Vec(definition.m_directionSin).Store(m_targetDirectionSin);
	Vec(definition.m_frequency).Store(m_targetFrequency);
	Vec(definition.m_phaseSpeed).Store(m_targetPhaseSpeed);
	Vec(definition.m_amplitude).Store(m_targetAmplitude);
	m_targetSteepnessMasks[0] = definition.m_steepnessMasks[0];
	m_targetSteepnessMasks[1] = definition.m_steepnessMasks[1];
	m_targetSteepnessMasks[2] = definition.m_steepnessMasks[2];
	Vec::Splat(rate).Store(m_blendRate);
	Vec(2.0f, 3.0f, 4.0f, 5.0f).Store(m_blendTimers);
}

// The waves' clock, the blend of any waves still changing, and the phases for the render thread.
// The z lane of the clock holds the inverse step.
bool Water13SurfaceWaves::Splash::PreIntergrate(const SlSimdMath::SlVector4& step, const SlSimdMath::SlVector4& inverseStep)
{
	typedef SlSimdMath::SlVec Vec;
	SlSimdMath::SplatX(Vec(m_time)).Store(m_time);
	(Vec(step) * SlSimdMath::SlVec(g_SlVector4_XAxis) + Vec(m_time)).Store(m_time);
	const Vec time(m_time);
	SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(SlSimdMath::Swizzle<0xC4>(Vec(inverseStep)), SlSimdMath::Swizzle<0xC4>(time)),
		Vec(kWaveLaneMasks[4].m_floats)), SlSimdMath::Swizzle<0xC4>(time)).Store(m_time);
	if (SlSimdMath::MoveMask(SlSimdMath::CmpLt(Vec::Zero(), Vec(m_blendTimers))) != 0)
	{
		(Vec(m_blendTimers) - Vec(m_blendRate) * step).Store(m_blendTimers);
		const Vec left = Vec(m_blendTimers) - SlSimdMath::SlVec(g_SlVector4_One);
		// a lane whose timer is still over one keeps its old wave
		const Vec waiting = SlSimdMath::CmpLt(Vec::Zero(), left);
		SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(Vec(m_directionCos), Vec(m_targetDirectionCos)), waiting), Vec(m_targetDirectionCos)).Store(m_directionCos);
		SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(Vec(m_directionSin), Vec(m_targetDirectionSin)), waiting), Vec(m_targetDirectionSin)).Store(m_directionSin);
		SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(Vec(m_frequency), Vec(m_targetFrequency)), waiting), Vec(m_targetFrequency)).Store(m_frequency);
		SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(Vec(m_amplitude), Vec(m_targetAmplitude)), waiting), Vec(m_targetAmplitude)).Store(m_amplitude);
		SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(Vec(m_phaseSpeed), Vec(m_targetPhaseSpeed)), waiting), Vec(m_targetPhaseSpeed)).Store(m_phaseSpeed);
		const unsigned int waitingBits = static_cast<unsigned int>(SlSimdMath::MoveMask(waiting));
		for (unsigned int i = 0; i < 3; ++i)
		{
			m_steepnessMasks[i] = (m_targetSteepnessMasks[i] & ~waitingBits) | (m_steepnessMasks[i] & waitingBits);
		}
		(SlSimdMath::Min(SlSimdMath::SlVec(g_SlVector4_One), SlSimdMath::Abs(left)) * m_amplitude).Store(m_renderData);
		UpdateWaveConstants();
	}
	SlSimdMath::SplatX(Vec(m_time)).Store(m_phase);
	(Vec(m_phaseSpeed) * m_phase).Store(m_phase);
	// (not in the original: 64 bytes with the phase speeds)
	const WaterTaskLock lock;
	ClassWaterTaskHeader* const header = static_cast<ClassWaterTaskHeader*>(WaterManager::ms_pSE_RTTI_SINGLETON->AllocTask(sizeof(ClassWaterTaskHeader) + sizeof(SurfaceWavesUpdateTask)));
	SurfaceWavesUpdateTask* const task = new (header + 1) SurfaceWavesUpdateTask(this);
	header->m_dataOffset = offsetof(SurfaceWavesUpdateTask, m_phase);
	header->m_size = sizeof(ClassWaterTaskHeader) + sizeof(SurfaceWavesUpdateTask);
	Vec(m_phase).Store(task->m_phase);
	Vec(m_phaseSpeed).Store(task->m_phaseSpeed);
	return true;
}

// the render thread's copy of the phases (the task PreIntergrate sends)
void Water13SurfaceWaves::Splash::OnUpdate(void* data)
{
	m_renderPhase = static_cast<const SlSimdMath::SlVector4*>(data)[0];
	m_renderPhaseSpeed = static_cast<const SlSimdMath::SlVector4*>(data)[1];  // not in the original
}

// the height of the four waves at a point (the simulation's phases): each wave's sine, lifted to
// 0..2 and raised to its steepness power, scaled by its lift and the point's height, summed
float Water13SurfaceWaves::Splash::GetHeight(const SlSimdMath::SlVector4& point) const
{
	using namespace SlSimdMath;
	const SlVec position(point);
	SlVector4 lift;
	(SlVec(m_renderData) * SplatY(position)).Store(lift);
	const SlVec angle
		= (SlVec(m_directionSin) * SplatZ(position) + SlVec(m_directionCos) * SplatX(position)) * SlVec(m_frequency) + SlVec(m_phase);
	const SlVec one = SlVec(cOne);
	const SlVec s1 = Sin(angle) + one;
	const SlVec power1 = Xor(And(Xor(s1, one), SlVec(m_steepnessLanes[0])), one);
	const SlVec s2 = s1 * s1;
	const SlVec s3 = s2 * s1;
	const SlVec s7 = s2 * s2 * s3;
	const SlVec power3 = Xor(And(Xor(s3, power1), SlVec(m_steepnessLanes[1])), power1);
	const SlVec power = Xor(And(Xor(s7, power3), SlVec(m_steepnessLanes[2])), power3);
	const SlVec up = power * s1 * SlVec(m_halfSteepnessScale) * SlVec(lift);
	const SlVec pairs = Swizzle<0x4E>(up) + up;
	return (Swizzle<0xB1>(pairs) + pairs).X();
}

// The surface waves on the render thread: for each vertex the four waves' phase (the position
// along each wave's direction times its frequency plus the phase), and from its sine and cosine
// the wave's steepness power of (1 + sine) (the lanes pick 1, s, s^3 or s^7); the push along x and
// z (the direction's slope cosine / sine), the lift (half the steepness scale times the height
// scale) and the slope's height change, each summed over the four waves, are added to the bulge.
void Water13SurfaceWaves::Splash::Apply(const Water13Renderable_Platform::SimulationJobData& job) const
{
	using namespace SlSimdMath;
	// not in the original: the phases at the frame's time (the water thread's view, g_WaterSceneTask_StepBehind)
	SlVector4 phase;
	(SlVec(m_renderPhase) - SlVec(m_renderPhaseSpeed) * SlVec::Splat(g_WaterSceneTask_StepBehind)).Store(phase);
	for (unsigned int i = 0; i < job.m_count; ++i)
	{
		const SlVec position(job.m_pPositions[i]);
		const SlVec y = SplatY(position);
		SlVector4 lift;
		(SlVec(m_renderData) * y).Store(lift);
		SlVector4 height;
		(SlVec(m_heightScale) * y).Store(height);
		SlVector4 angle;
		((SlVec(m_directionSin) * SplatZ(position) + SlVec(m_directionCos) * SplatX(position)) * SlVec(m_frequency)
			+ SlVec(phase)).Store(angle);
		SlVector4 sine;
		SlVector4 cosine;
		SlVector4_Fast_SetSinCos4(sine, cosine, angle);
		const SlVec one = SlVec(cOne);
		const SlVec s1 = SlVec(sine) + one;
		const SlVec power1 = Xor(And(Xor(s1, one), SlVec(m_steepnessLanes[0])), one);
		const SlVec s2 = s1 * s1;
		const SlVec s3 = s2 * s1;
		const SlVec s7 = s2 * s2 * s3;
		const SlVec power3 = Xor(And(Xor(s3, power1), SlVec(m_steepnessLanes[1])), power1);
		const SlVec power = Xor(And(Xor(s7, power3), SlVec(m_steepnessLanes[2])), power3);
		const SlVec slope = SlVec(m_steepnessScale) * power * SlVec(cosine);
		const SlVec rise = SlVec(cosine) * power * SlVec(height);
		const SlVec up = power * s1 * SlVec(m_halfSteepnessScale) * SlVec(lift);
		const SlVec alongZ = SlVec(m_slopeSin) * slope;
		const SlVec alongX = SlVec(m_slopeCos) * slope;
		const SlVec risePairs = Swizzle<0x4E>(rise) + rise;
		const SlVec upPairs = Swizzle<0x4E>(up) + up;
		const SlVec zPairs = Swizzle<0x4E>(alongZ) + alongZ;
		const SlVec xPairs = Swizzle<0x4E>(alongX) + alongX;
		const SlVec xUp = Shuffle<0>(Swizzle<0xB1>(xPairs) + xPairs, Swizzle<0xB1>(upPairs) + upPairs);
		const SlVec zRise = Shuffle<0>(Swizzle<0xB1>(zPairs) + zPairs, Swizzle<0xB1>(risePairs) + risePairs);
		job.m_pBulges[i] = (Shuffle<0x88>(xUp, zRise) + SlVec(job.m_pBulges[i])).m;
	}
}

// The same for one position on the main thread (the simulation's phases): the four waves' push
// along x and z, lift and slope height change, summed, are added to the displacement.
void Water13SurfaceWaves::Splash::Apply(const SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& displacement) const
{
	using namespace SlSimdMath;
	const SlVec position(point);
	const SlVec y = SplatY(position);
	SlVector4 lift;
	(SlVec(m_renderData) * y).Store(lift);
	SlVector4 height;
	(SlVec(m_heightScale) * y).Store(height);
	SlVector4 angle;
	((SlVec(m_directionSin) * SplatZ(position) + SlVec(m_directionCos) * SplatX(position)) * SlVec(m_frequency) + SlVec(m_phase)).Store(angle);
	SlVector4 sine;
	SlVector4 cosine;
	SlVector4_Fast_SetSinCos4(sine, cosine, angle);
	const SlVec one = SlVec(cOne);
	const SlVec s1 = SlVec(sine) + one;
	const SlVec power1 = Xor(And(Xor(s1, one), SlVec(m_steepnessLanes[0])), one);
	const SlVec s2 = s1 * s1;
	const SlVec s3 = s2 * s1;
	const SlVec s7 = s2 * s2 * s3;
	const SlVec power3 = Xor(And(Xor(s3, power1), SlVec(m_steepnessLanes[1])), power1);
	const SlVec power = Xor(And(Xor(s7, power3), SlVec(m_steepnessLanes[2])), power3);
	const SlVec slope = SlVec(m_steepnessScale) * power * SlVec(cosine);
	const SlVec rise = SlVec(cosine) * power * SlVec(height);
	const SlVec up = power * s1 * SlVec(m_halfSteepnessScale) * SlVec(lift);
	const SlVec alongZ = SlVec(m_slopeSin) * slope;
	const SlVec alongX = SlVec(m_slopeCos) * slope;
	const SlVec risePairs = Swizzle<0x4E>(rise) + rise;
	const SlVec upPairs = Swizzle<0x4E>(up) + up;
	const SlVec zPairs = Swizzle<0x4E>(alongZ) + alongZ;
	const SlVec xPairs = Swizzle<0x4E>(alongX) + alongX;
	const SlVec xUp = Shuffle<0>(Swizzle<0xB1>(xPairs) + xPairs, Swizzle<0xB1>(upPairs) + upPairs);
	const SlVec zRise = Shuffle<0>(Swizzle<0xB1>(zPairs) + zPairs, Swizzle<0xB1>(risePairs) + risePairs);
	(Shuffle<0x88>(xUp, zRise) + SlVec(displacement)).Store(displacement);
}
