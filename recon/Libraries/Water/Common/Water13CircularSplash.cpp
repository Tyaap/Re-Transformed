// The circular splash: an outward ring round its centre.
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
#include "Libraries/Race/Source/WaveGen.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>
#include <new>
#include "WaterSceneThread.h"

// the y and w lanes set (a select mask)
extern const __declspec(align(16)) unsigned int g_SlVector4_MaskYW[4] = { 0u, 0xFFFFFFFFu, 0u, 0xFFFFFFFFu };  // 0x00AA33A0

// each kind of splash is told apart by the hash of its owner's name
unsigned int Water13CircularSplash::Splash::GetClassUid() const
{
	return SlStringIdHash<22>::Calc("Water13CircularSplash", kFnvOffsetBasis);
}

// a circular splash: an outward wave round the centre that loses amplitude with the radius
Water13CircularSplash::Splash::Splash(const Water13CircularSplash::Definition& definition, const SlSimdMath::SlVector4& coordinate)
{
	const float amplitudeOverRange = definition.m_amplitude / definition.m_range;
	SlSimdMath::SlVec::Splat(definition.m_range).Store(m_range);
	SlSimdMath::Select(SlSimdMath::Swizzle<0xE4>(coordinate), SlSimdMath::Swizzle<0xE4>(SlSimdMath::SlVec(g_SlVector4_Origin)),
		SlSimdMath::ConstantAt(g_SlVector4_MaskYW)).Store(m_centre);
	const SlSimdMath::SlVec state(definition.m_phase, definition.m_amplitude, definition.m_phase, definition.m_amplitude);
	state.Store(m_state);
	state.Store(m_renderData);
	SlSimdMath::SlVec(definition.m_width, -amplitudeOverRange, 0.0f, 0.0f).Store(m_decay);
	SlSimdMath::SlVec::Zero().Store(m_renderDecay);
	SlSimdMath::SlVec(0.0f, -definition.m_damping, 0.0f, 0.0f).Store(m_damping);
	const float wavelength = definition.m_length + definition.m_length;
	SlSimdMath::SlVec(1.0f / wavelength, -1.0f / definition.m_speed, definition.m_speed / definition.m_speed, wavelength * definition.m_speed).Store(m_coefficients);
}

Water13Splash::~Water13Splash()
{
}

// A circular splash ages until its time is up (then it is removed): the wave spreads at its speed, which
// slows to nothing under its damping, and the render thread gets the new state.
namespace
{
	const __declspec(align(16)) unsigned int kCircularSpeedLane[4] = { 0xFFFFFFFF, 0, 0, 0 };  // 0x00AABA10

	struct CircularSplashUpdateTask
	{
		typedef ClassWaterCallback<Water13CircularSplash::Splash> Callback;

		explicit CircularSplashUpdateTask(Water13CircularSplash::Splash* splash) : m_callback(splash, &Water13CircularSplash::Splash::OnUpdate)
		{
		}

		Callback m_callback;
		unsigned int m_reserved;
		SlSimdMath::SlVector4 m_state;
		SlSimdMath::SlVector4 m_decay;  // not in the original
	};

	// pi, 2 pi, 1 / pi, 1 / 2 pi
	static const SlSimdConst::Vec4 kCircularPiConstants = { { 3.1415927f, 6.2831855f, 0.31830987f, 0.15915494f } };
	static const __declspec(align(16)) unsigned int kCircularMaskYW[4] = { 0, 0xFFFFFFFF, 0, 0xFFFFFFFF };

	// mask ? b : a, by xor
	inline SlSimdMath::SlVec XorSelect(const SlSimdMath::SlVec& a, const SlSimdMath::SlVec& b, const SlSimdMath::SlVec& mask)
	{
		using namespace SlSimdMath;
		const SlVec first = Swizzle<0xE4>(a);
		return Xor(And(Xor(Swizzle<0xE4>(b), first), mask), first);
	}
}

void Water13CircularSplash::Splash::OnUpdate(void* task)
{
	m_renderData = static_cast<const SlSimdMath::SlVector4*>(task)[0];
	m_renderDecay = static_cast<const SlSimdMath::SlVector4*>(task)[1];  // not in the original
}

bool Water13CircularSplash::Splash::PreIntergrate(const SlSimdMath::SlVector4& step, const SlSimdMath::SlVector4& inverseStep)
{
	using namespace SlSimdMath;
	(SlVec(m_range) - SlVec(step)).Store(m_range);
	if (MoveMask(CmpLt(SlVec::Zero(), SlVec(m_range))) != 0xF)
	{
		return false;
	}
	Swizzle<0x44>(SlVec(m_state)).Store(m_state);
	const SlVec decay(m_decay);
	Select(decay, Max(SlVec(g_SlVector4_Zero), SlVec(m_damping) * step + decay), ConstantAt(kCircularSpeedLane)).Store(m_decay);
	(SplatY(SlVec(m_damping)) * step * SlVec(cXAxis) + m_damping).Store(m_damping);
	(SlVec(step) * m_decay + m_state).Store(m_state);
	SetW(SlVec(m_coefficients), SlVec(inverseStep)).Store(m_coefficients);

	// (not in the original: 64 bytes with the rate)
	const WaterTaskLock lock;
	ClassWaterTaskHeader* const header = static_cast<ClassWaterTaskHeader*>(WaterManager::ms_pSE_RTTI_SINGLETON->AllocTask(sizeof(ClassWaterTaskHeader) + sizeof(CircularSplashUpdateTask)));
	CircularSplashUpdateTask* const task = new (header + 1) CircularSplashUpdateTask(this);
	header->m_dataOffset = offsetof(CircularSplashUpdateTask, m_state);
	header->m_size = sizeof(ClassWaterTaskHeader) + sizeof(CircularSplashUpdateTask);
	task->m_state = m_state;
	task->m_decay = m_decay;
	return true;
}

// The circular splash's height at a position: a ring around its centre (flat, the y of the position
// does not count), a sine squared across the ring, its top scaled by a ramp clamped to 0..1.
// (The original took the state's lanes the wrong way round, the height as the radius and the radius as the height, so what
// floats on the water did not follow the ring that is drawn; 0x0046A6E0.)
float Water13CircularSplash::Splash::GetHeight(const SlSimdMath::SlVector4& position) const
{
	using namespace SlSimdMath;
	// the position on the water plane: its y and w from (0, 0, 0, 1)
	const SlVec offset = Select(Swizzle<0xE4>(SlVec(position)), Swizzle<0xE4>(SlVec(g_SlVector4_Origin)), ConstantAt(g_SlVector4_MaskYW)) - SlVec(m_centre);
	const float distance = Sqrt(LengthSq3(offset)).X();
	const float across = (m_state.X() - distance) * m_coefficients.X();
	const float angle = static_cast<float>(static_cast<double>(kPi) - across * static_cast<double>(kPi));
	// past the crest (across above 1) the ramp falls off along y * across + z
	const float scale = across > 1.0f ? m_coefficients.Y() : 1.0f;
	const float bias = across > 1.0f ? m_coefficients.Z() : 0.0f;
	float ramp = across * scale + bias;
	ramp = ramp < 1.0f ? ramp : 1.0f;
	ramp = ramp > 0.0f ? ramp : 0.0f;
	const float sine = sinf(angle);
	return ramp * m_state.Y() * sine * sine;
}

void Water13CircularSplash::Splash::Apply(const Water13Renderable_Platform::SimulationJobData& job) const
{
	using namespace SlSimdMath;
	// not in the original: the ring at the frame's time (moved back from the newest step, g_WaterSceneTask_StepBehind)
	const SlVec state = SlVec(m_renderData) - SlVec(m_renderDecay) * SlVec::Splat(g_WaterSceneTask_StepBehind);
	const SlVec cull(job.m_cullSphere);
	const SlVec reach = state + SplatW(cull);
	const SlVec toCentre = SlVec(m_centre) - cull;
	const SlVec centreDistanceSq = SplatX(Dot3(toCentre, toCentre));
	if ((MoveMask(CmpLt(reach * reach, centreDistanceSq)) & 1) != 0)
	{
		return;
	}
	const SlVec piConstants = ConstantAt(&kCircularPiConstants);
	const SlVec one = SlVec(cOne);
	const SlVec radius = SplatX(state);
	const SlVec height = SplatY(state);
	const SlVec pi = SplatX(piConstants);
	const SlVec coefficients(m_coefficients);
	const SlVec scale = SplatX(coefficients);
	const SlVec slopeScale = SlVec(cZero) - scale * SplatY(piConstants);
	const SlVec rampSlope = SplatY(coefficients);
	const SlVec rampOffset = SplatZ(coefficients);
	const SlVec zero = SlVec::Zero();
	for (unsigned int i = 0; i < job.m_count; ++i)
	{
		SlVector4 offset;
		(XorSelect(SlVec(job.m_pPositions[i]), SlVec(cWAxis), ConstantAt(kCircularMaskYW)) - SlVec(m_centre)).Store(offset);
		const SlVec offsetSq = SlVec(offset) * SlVec(offset);
		const SlVec pairs = Swizzle<0x4E>(offsetSq) + offsetSq;
		const SlVec distanceSq = Swizzle<0xB1>(pairs) + pairs;
		const __m128 estimate = _mm_rsqrt_ss(distanceSq.m);
		const __m128 newton = _mm_sub_ss(_mm_set_ss(3.0f), _mm_mul_ss(_mm_mul_ss(distanceSq.m, estimate), estimate));
		SlVector4 inverse;
		SplatX(SlVec(_mm_mul_ss(_mm_mul_ss(_mm_set_ss(0.5f), estimate), newton))).Store(inverse);
		const SlVec distance = SplatX(SlVec(_mm_mul_ss(distanceSq.m, SlVec(inverse).m)));
		const SlVec across = (radius - distance) * scale;
		SlVector4 angle;
		(across * pi + pi).Store(angle);
		const SlVec inside = CmpLe(across, one);
		SlVector4 amplitude;
		(Max(Min(XorSelect(rampSlope, one, inside) * across + XorSelect(rampOffset, zero, inside), one), zero) * height).Store(amplitude);
		SlVector4 sine;
		SlVector4 cosine;
		SlVector4_Fast_SetSinCos4(sine, cosine, angle);
		const SlVec s(sine);
		job.m_pBulges[i] = (s * s * SlVec(amplitude) * SlVec(cYAxis) + SlVec(job.m_pBulges[i])).m;
		job.m_pBulges[i] = (SlVec(cosine) * SlVec(amplitude) * s * (SlVec(inverse) * SlVec(offset)) * slopeScale + SlVec(job.m_pBulges[i])).m;
	}
}

// The circular splash at one position, on the main thread: the same ring as the render thread's
// (above) from the splash's own state, whose lanes, rotated one up (radius in lane 1), give the
// distance across per lane and scale the ramp. The push along the flat direction and the lift
// (lane 1) are added to the displacement; w gets the lift's growth from lane 1 to lane 3 (the
// previous ring) times m_coefficients.w (1 / step).
void Water13CircularSplash::Splash::Apply(const SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& displacement) const
{
	using namespace SlSimdMath;
	const SlVec piConstants = ConstantAt(&kCircularPiConstants);
	const SlVec pi = SplatX(piConstants);
	const SlVec zero = SlVec::Zero();
	const SlVec coefficients(m_coefficients);
	const SlVec rampOffset = SplatZ(coefficients);
	const SlVec scale = SplatX(coefficients);
	const SlVec rampSlope = SplatY(coefficients);
	const SlVec slopeScale = SlVec(cZero) - scale * SplatY(piConstants);
	const SlVec offset = XorSelect(SlVec(position), SlVec(cWAxis), ConstantAt(kCircularMaskYW)) - SlVec(m_centre);
	const SlVec offsetSq = offset * offset;
	const SlVec pairs = Swizzle<0x4E>(offsetSq) + offsetSq;
	const SlVec distanceSq = Swizzle<0xB1>(pairs) + pairs;
	const __m128 estimate = _mm_rsqrt_ss(distanceSq.m);
	const __m128 newton = _mm_sub_ss(_mm_set_ss(3.0f), _mm_mul_ss(_mm_mul_ss(distanceSq.m, estimate), estimate));
	const SlVec inverse = SplatX(SlVec(_mm_mul_ss(_mm_mul_ss(_mm_set_ss(0.5f), estimate), newton)));
	const SlVec direction = inverse * offset;
	const SlVec distance = SplatX(SlVec(_mm_mul_ss(distanceSq.m, inverse.m)));
	const SlVec state(m_state);
	const SlVec across = (Swizzle<0x93>(state) - distance) * scale;
	const SlVec angle = across * pi + pi;
	const SlVec one = SlVec(cOne);
	const SlVec inside = CmpLe(across, one);
	const SlVec amplitude = Max(Min(XorSelect(rampSlope, one, inside) * across + XorSelect(rampOffset, zero, inside), one), zero) * state;
	const SlVec sine = Sin(angle);
	const SlVec cosine = Cos(angle);
	const SlVec push = SplatY(cosine * amplitude * sine) * direction * slopeScale;
	const SlVec lift = sine * sine * amplitude;
	const SlVec growth = (SplatY(lift) - lift) * coefficients;
	(XorSelect(push, SetW(lift, growth), ConstantAt(kCircularMaskYW)) + SlVec(displacement)).Store(displacement);
}

// every kind of splash hands out its render data the same way: on the PC the copy kept is
// Water13SurfaceWaves::Splash::GetRenderData (identical code)
const void* Water13CircularSplash::Splash::GetRenderData() const
{
	return &m_renderData;
}
