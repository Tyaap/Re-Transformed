// The tidal wave.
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
#include "Water13SurfaceWaves.h"
#include "Water13TidalWave.h"
#include "WaterSceneTaskGuard.h"
#include "WaterSceneThread.h"
#include "WaterWaveTypes.h"
#include "Water13SplashDefinition.h"
#include "SePostFx/Common/SlLensFlareState.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>
#include <new>
#include "WaterSceneThread.h"

namespace
{
	const __declspec(align(16)) unsigned int kTidalFrontLanes[4] = { 0xFFFFFFFF, 0xFFFFFFFF, 0, 0 };  // 0x00AABA30
	const __declspec(align(16)) unsigned int kTidalLiftLanes[4] = { 0, 0xFFFFFFFF, 0xFFFFFFFF, 0 };  // 0x00AABA60

	const __declspec(align(16)) unsigned int kTidalSineLanes[4] = { 0, 0xFFFFFFFF, 0xFFFFFFFF, 0 };  // 0x00AA3330
	// the cosine and sine series (1, x^2, x^4, x^6 and x, x^3, x^5, x^7; the sine's first is 1)
	const __declspec(align(16)) float kTidalCosine[4] = { 1.0f, -0.495348f, 0.0387826f, -0.00092458795f };  // 0x00AA2780
	const __declspec(align(16)) float kTidalSine[4] = { 1.0f, -0.16652186f, 0.008199913f, -0.00016147594f };  // 0x00AA2770
}

// A tidal wave: the plane through the simulation coordinate along Direction moves at Speed;
// its height follows the attack / sustain / decay envelope. Each of the four vectors below holds
// (trailing, trailing, leading, leading) or the like: the code works on the wave's two sides at once.
unsigned int Water13TidalWave::Splash::GetClassUid() const
{
	return SlStringIdHash<17>::Calc("Water13TidalWave", kFnvOffsetBasis);
}

Water13TidalWave::Splash::Splash(const Water13TidalWave::Definition& definition, const SlSimdMath::SlVector4& coordinate)
{
	const float trailingScale = kPi / (definition.m_trailingWidth * 2.0f);
	const float leadingScale = kPi / (definition.m_leadingWidth * 2.0f);
	SlSimdMath::SlVec(trailingScale, trailingScale, leadingScale, leadingScale).Store(m_widthScale);
	SlSimdMath::SlVec(definition.m_trailingPow - 1.0f, definition.m_trailingPow, definition.m_leadingPow, definition.m_leadingPow - 1.0f).Store(m_powers);
	const SlSimdMath::SlVec zero = SlSimdMath::SlVec::Zero();
	zero.Store(m_age);
	SlSimdMath::SlVec(0.0f, definition.m_attackTime, definition.m_sustainTime + definition.m_attackTime,
		definition.m_sustainTime + definition.m_attackTime + definition.m_decayTime).Store(m_envelopeTimes);
	const float decayRate = definition.m_decayTime != 0.0f ? -1.0f / definition.m_decayTime : 0.0f;
	const float attackRate = definition.m_attackTime != 0.0f ? 1.0f / definition.m_attackTime : 0.0f;
	SlSimdMath::SlVec(0.0f, 1.0f, 1.0f, 0.0f).Store(m_envelopeBases);
	SlSimdMath::SlVec(attackRate, 0.0f, decayRate, 0.0f).Store(m_envelopeRates);
	zero.Store(m_height);
	zero.Store(m_renderHeight);
	const float amplitude = -definition.m_amplitude;
	SlSimdMath::SlVec(amplitude * definition.m_trailingPow * kPi / (definition.m_trailingWidth * 2.0f),
		definition.m_amplitude, definition.m_amplitude,
		static_cast<float>(amplitude * definition.m_leadingPow * static_cast<double>(kPi) / (definition.m_leadingWidth * 2.0))).Store(m_slopeScale);
	SlSimdMath::SlVec(definition.m_trailingWidth, definition.m_trailingWidth, definition.m_leadingWidth, definition.m_leadingWidth).Store(m_widths);
	const float angle = definition.m_direction * kDegreesToRadians;
	const float sine = sinf(angle);
	const float cosine = cosf(angle);
	SlSimdMath::SlVec(cosine, 0.0f, sine, 0.0f).Store(m_plane);
	const SlSimdMath::SlVec distance = SlSimdMath::SplatX(SlSimdMath::Dot4(m_plane, coordinate));
	(SlSimdMath::SlVec(m_plane) - distance * SlSimdMath::SlVec(g_SlVector4_Origin)).Store(m_plane);
	m_renderData = m_plane;
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, definition.m_speed).Store(m_velocity);
	SlSimdMath::SlVec::Zero().Store(m_renderVelocity);
	m_previousPlane = m_plane;
	m_previousHeight = m_height;
	zero.Store(m_planeVelocity);
}

// the render thread's copy of the wave (OnUpdate) follows the callback
struct TidalWaveUpdateTask
{
	typedef ClassWaterCallback<Water13TidalWave::Splash> Callback;

	TidalWaveUpdateTask(Water13TidalWave::Splash* splash) : m_callback(splash, &Water13TidalWave::Splash::OnUpdate)
	{
	}

	Callback m_callback;
	unsigned int m_reserved;
	Water13TidalWave::Splash::UpdateData m_data;
};

bool Water13TidalWave::Splash::PreIntergrate(const SlSimdMath::SlVector4& step, const SlSimdMath::SlVector4& inverseStep)
{
	(SlSimdMath::SlVec(step) + m_age).Store(m_age);
	m_previousPlane = m_plane;
	m_previousHeight = m_height;
	(SlSimdMath::SlVec(inverseStep) * SlSimdMath::SlVec(SlSimdMath::cWAxis)).Store(m_planeVelocity);
	(SlSimdMath::SlVec(m_velocity) * step + m_plane).Store(m_plane);
	const SlSimdMath::SlVec age(m_age);
	const SlSimdMath::SlVec times(m_envelopeTimes);
	// the part of the envelope the age is in: the last lane only closes the ring
	const SlSimdMath::SlVec inside = SlSimdMath::And(SlSimdMath::CmpLt(age, SlSimdMath::Swizzle<0x39>(times)), SlSimdMath::CmpLe(times, age));
	if ((SlSimdMath::MoveMask(inside) & 7) == 0)
	{
		return false;
	}
	const SlSimdMath::SlVec envelope = (age - times) * m_envelopeRates + m_envelopeBases;
	SlSimdMath::Xor(SlSimdMath::And(SlSimdMath::Xor(envelope, g_SlVector4_Zero), inside), g_SlVector4_Zero).Store(m_height);
	SlSimdMath::SplatX(SlSimdMath::Dot4(m_height, g_SlVector4_One)).Store(m_height);
	(SlSimdMath::SlVec(m_slopeScale) * m_height).Store(m_height);
	// (not in the original: 80 bytes with the velocity)
	const WaterTaskLock lock;
	ClassWaterTaskHeader* const header = static_cast<ClassWaterTaskHeader*>(WaterManager::ms_pSE_RTTI_SINGLETON->AllocTask(sizeof(ClassWaterTaskHeader) + sizeof(TidalWaveUpdateTask)));
	TidalWaveUpdateTask* const task = new (header + 1) TidalWaveUpdateTask(this);
	header->m_dataOffset = offsetof(TidalWaveUpdateTask, m_data);
	header->m_size = sizeof(ClassWaterTaskHeader) + sizeof(TidalWaveUpdateTask);
	task->m_data.m_position = m_plane;
	task->m_data.m_height = m_height;
	task->m_data.m_velocity = m_velocity;
	return true;
}

// a render task PreIntergrate queues: the wave's position and (splatted) height, as the main
// thread had them, become what is drawn
void Water13TidalWave::Splash::OnUpdate(void* task)
{
	const UpdateData* const data = static_cast<const UpdateData*>(task);
	m_renderData = data->m_position;
	m_renderHeight = data->m_height;
	m_renderVelocity = data->m_velocity;  // not in the original
}

// the height of the wave at a position: the y of its displacement there
float Water13TidalWave::Splash::GetHeight(const SlSimdMath::SlVector4& position) const
{
	SlSimdMath::SlVector4 displacement = SlSimdMath::SlVec::Zero();
	Apply(position, displacement);
	return displacement.Y();
}

// A wave's displacement, for many positions at once. Each position is measured against the wave's plane;
// four lanes give the shape: in lanes 0 and 3 sin * cos pushes along the plane's normal, in lanes 1 and 2
// cos * cos lifts the water. Lanes 0 and 1 are in effect in front of the plane, 2 and 3 behind it, each
// only within its width.
// One position: the push along the plane's normal and the lift (w cleared) added to the displacement, and the
// plane's velocity times how much the lift grew since the previous plane (whose shape has no sine). Lanes are
// chosen by xor / and / xor; outside its width or on the other side a lane is zero.
void Water13TidalWave::Splash::Apply(const SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& displacement) const
{
	using namespace SlSimdMath;
	const SlVec normalLanes = SlVec(g_SlVector4_Origin) + SlVec(g_SlVector4_XAxis);
	const SlVec point = SetW(SlVec(position), SlVec(g_SlVector4_Origin));
	const SlVec previousDistance = SplatX(Dot4(SlVec(m_previousPlane), point));
	const SlVec plane(m_plane);
	const SlVec distance = SplatX(Dot4(plane, point));
	const SlVec cosine = ConstantAt(kTidalCosine);
	const SlVec sine = ConstantAt(kTidalSine);
	const SlVec zero = SlVec::Zero();
	const SlVec widths(m_widths);

	const SlVec previousAngle = SlVec(m_widthScale) * previousDistance;
	const SlVec previousAngle2 = previousAngle * previousAngle;
	const SlVec previousAngle4 = previousAngle2 * previousAngle2;
	const SlVec previousCos = SplatY(cosine) * previousAngle2 + SplatX(cosine) + SplatZ(cosine) * previousAngle4
		+ previousAngle4 * previousAngle2 * SplatW(cosine);
	const SlVec angle = SlVec(m_widthScale) * distance;
	const SlVec angle2 = angle * angle;
	const SlVec angle4 = angle2 * angle2;
	const SlVec waveCos = SplatY(cosine) * angle2 + SplatX(cosine) + SplatZ(cosine) * angle4 + angle4 * angle2 * SplatW(cosine);
	const SlVec angle3 = angle2 * angle;
	const SlVec angle5 = angle3 * angle2;
	const SlVec waveSin = Swizzle<0xE4>(SplatY(sine) * angle3 + angle + SplatZ(sine) * angle5 + SplatW(sine) * (angle5 * angle2));

	const SlVec previousShape = Xor(And(Xor(previousCos * previousCos, previousCos), ConstantAt(kTidalLiftLanes)), previousCos)
		* SlVec(m_previousHeight);
	const SlVec previousIn = And(Xor(CmpLe(previousDistance, zero), ConstantAt(kTidalFrontLanes)), CmpLe(Abs(previousDistance), widths));
	const SlVec previous = Xor(And(Xor(previousShape, zero), previousIn), zero);
	const SlVec one = SlVec(cOne);
	const SlVec shape = Xor(And(Xor(waveCos * waveCos, waveCos), ConstantAt(kTidalLiftLanes)), waveCos) * SlVec(m_height)
		* Xor(And(Xor(Swizzle<0xE4>(one), waveSin), ConstantAt(kTidalSineLanes)), waveSin);
	const SlVec in = And(Xor(CmpLe(distance, zero), ConstantAt(kTidalFrontLanes)), CmpLe(Abs(distance), widths));
	const SlVec current = Xor(And(Xor(shape, zero), in), zero);

	const SlVec along = current * normalLanes;
	const SlVec lift = Dot4(current - along, one);
	const SlVec growth = lift - Dot4(previous - previous * normalLanes, one);
	(ClearW(SplatX(Dot4(current, normalLanes)) * plane + SplatX(lift) * SlVec(g_SlVector4_YAxis)) + SlVec(displacement) + SplatX(growth) * SlVec(m_planeVelocity))
		.Store(displacement);
}

void Water13TidalWave::Splash::Apply(const Water13Renderable_Platform::SimulationJobData& job) const
{
	using namespace SlSimdMath;
	const SlVec frontLanes = ConstantAt(kTidalFrontLanes);
	const SlVec one = SlVec(cOne);
	const SlVec liftLanes = ConstantAt(kTidalLiftLanes);
	const SlVec normalLanes = SlVec(g_SlVector4_Origin) + SlVec(g_SlVector4_XAxis);
	const SlVec zero = SlVec::Zero();
	// not in the original: the front at the frame's time (moved back from the newest step, g_WaterSceneTask_StepBehind)
	SlVector4 plane;
	(SlVec(m_renderData) - SlVec(m_renderVelocity) * SlVec::Splat(g_WaterSceneTask_StepBehind)).Store(plane);
	for (unsigned int i = 0; i < job.m_count; ++i)
	{
		const SlVec cosine = ConstantAt(kTidalCosine);
		const SlVec sine = ConstantAt(kTidalSine);
		const SlVec distance = SplatX(Dot4(SetW(SlVec(job.m_pPositions[i]), SlVec(g_SlVector4_Origin)), SlVec(plane)));
		const SlVec angle = SlVec(m_widthScale) * distance;
		const SlVec angle2 = angle * angle;
		const SlVec angle4 = angle2 * angle2;
		const SlVec waveCos = SplatY(cosine) * angle2 + SplatX(cosine) + SplatZ(cosine) * angle4 + angle4 * angle2 * SplatW(cosine);
		const SlVec angle3 = angle2 * angle;
		const SlVec angle5 = angle3 * angle2;
		const SlVec waveSin = Swizzle<0xE4>(SplatY(sine) * angle3 + angle + SplatZ(sine) * angle5 + (angle5 * angle2) * SplatW(sine));
		const SlVec shape = Xor(And(Xor(waveCos * waveCos, waveCos), liftLanes), waveCos) * SlVec(m_renderHeight)
			* Xor(And(Xor(Swizzle<0xE4>(one), waveSin), ConstantAt(kTidalSineLanes)), waveSin);
		const SlVec in = And(CmpLe(Abs(distance), SlVec(m_widths)), Xor(CmpLe(distance, zero), frontLanes));
		const SlVec current = Xor(And(Xor(shape, zero), in), zero);
		const SlVec along = current * normalLanes;
		const SlVec lift = Dot4(current - along, one);
		job.m_pBulges[i] = (SplatX(Dot4(current, normalLanes)) * SlVec(plane) + SplatX(lift) * SlVec(g_SlVector4_YAxis) + SlVec(job.m_pBulges[i])).m;
	}
}

// 0x0046BB30
const void* Water13TidalWave::Splash::GetRenderData() const
{
	return &m_renderData;
}
