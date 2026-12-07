// The classes are laid out in SlParticle/Common/SlParticleAffectorClasses.h. A definition's instance
// works out its strength each update: the definition's, or noisy from the shared noise table
// as its time runs. The collision definitions' Instance is the basic one's code.
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleAffector.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
#include "SlParticleAffectorClasses.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <new>
#include <xmmintrin.h>

#include "SlParticleAllocator.h"
#include "SlParticle/Common/SlParticle.h"
extern const float g_SlParticle_NoiseTable[256] = { -0.819608f, 0.827451f, -0.427451f, -0.615686f, 0.239216f, -0.490196f, 0.262745f, -0.286274f, -0.835294f, -0.694118f, 0.678431f, -0.623529f, -0.858824f, -0.960784f, 0.529412f, 0.709804f, 0.796078f, -0.160784f, -0.168627f, -0.803922f, -0.121569f, 0.364706f, 0.858824f, -0.411765f, 0.647059f, 0.380392f, -0.662745f, -0.631373f, 0.85098f, 0.152941f, -0.717647f, 0.811765f, 0.552941f, -0.976471f, 0.388235f, -0.47451f, -0.184314f, -0.098039f, -0.419608f, 0.2f, 0.419608f, -0.215686f, 0.176471f, -0.176471f, 0.231373f, -0.670588f, -0.372549f, 0.615686f, 0.443137f, 0.466667f, -0.709804f, -0.262745f, -0.87451f, 0.866667f, 0.192157f, -0.113725f, -0.05098f, 0.717647f, 0.32549f, -0.192157f, -0.145098f, 0.45098f, 0.764706f, 0.780392f, -0.317647f, -0.513726f, 0.098039f, -0.356863f, 0.952941f, -0.247059f, 0.662745f, 0.019608f, -0.654902f, 0.011765f, -0.756863f, -0.270588f, -0.043137f, -0.584314f, -0.74902f, -0.952941f, -0.780392f, 0.435294f, 0.482353f, 0.003922f, 0.6f, -0.992157f, -0.764706f, 0.223529f, -0.866667f, -0.945098f, -0.301961f, -0.152941f, -0.521569f, 0.623529f, -0.294118f, -0.890196f, 0.913725f, -0.223529f, -0.741176f, -0.090196f, 0.066667f, 0.043137f, 0.270588f, 0.129412f, 0.921569f, 0.254902f, 0.341177f, -0.011765f, 0.803922f, -0.396078f, 0.490196f, -0.796078f, 0.686275f, 0.937255f, -0.2f, 0.505882f, -0.341176f, -0.6f, 0.584314f, 0.184314f, 0.458824f, -0.529412f, -0.72549f, 0.427451f, 0.403922f, 0.945098f, 0.835294f, -0.537255f, 0.411765f, -0.066667f, 0.576471f, 0.215686f, -0.686275f, 0.513726f, -0.592157f, 0.756863f, -0.058824f, 0.882353f, -0.388235f, 0.247059f, 0.121569f, 0.090196f, -0.403922f, -0.498039f, -0.105882f, -0.913725f, 0.898039f, 0.207843f, -0.811765f, -0.576471f, 0.317647f, 0.560784f, -0.568627f, -0.333333f, 0.521569f, 0.301961f, -0.035294f, -0.898039f, 0.058824f, -0.32549f, -0.45098f, 0.113726f, -0.380392f, 0.545098f, 0.87451f, 0.654902f, 0.278431f, 0.890196f, -0.505882f, 0.537255f, 0.819608f, 0.592157f, -0.443137f, 0.137255f, 0.960784f, -0.364706f, -0.85098f, -0.788235f, 0.07451f, 0.72549f, 0.498039f, -0.231373f, -0.701961f, 0.843137f, 0.968627f, 0.168628f, -0.552941f, 0.694118f, -0.827451f, -0.435294f, -0.254902f, -0.07451f, 0.976471f, 0.34902f, 0.984314f, 0.733333f, -0.019608f, 0.992157f, -0.239216f, -0.921569f, 0.670588f, 1.0f, 0.160784f, 0.788235f, 0.47451f, 0.286275f, -0.003922f, 0.309804f, 0.145098f, -0.458824f, -0.560784f, 0.772549f, -0.639216f, 0.082353f, 0.294118f, -0.984314f, 0.05098f, 0.333333f, 0.741176f, -1.0f, 0.639216f, -0.278431f, 0.631373f, 0.105882f, 0.027451f, 0.701961f, -0.027451f, -0.968627f, -0.843137f, -0.929412f, -0.733333f, -0.607843f, -0.34902f, -0.882353f, -0.647059f, 0.929412f, 0.035294f, 0.74902f, -0.482353f, 0.396078f, -0.545098f, -0.309804f, 0.905882f, -0.905882f, 0.607843f, 0.372549f, -0.466667f, -0.678431f, -0.772549f, 0.356863f, -0.137255f, -0.937255f, -0.207843f, -0.082353f, -0.129412f, 0.568627f }; // 0x009F4608

namespace
{
	const unsigned int kContainerReserve = 0x10;
}

SlDefinitionParticleAffector_Collision::SlDefinitionParticleAffector_Collision()
{
	m_shape = Shape_Sphere;
	m_response = Response_Kill;
	m_minX = 0.0f;
	m_minY = 0.0f;
	m_maxX = 0.0f;
	m_maxY = 0.0f;
	m_type = kType_Collision;
	m_unknown98 = kFill;
	m_unknown9C = kFill;
}

SlDefinitionParticleAffector::SlDefinitionParticleAffector()
	: m_type(kType_None)
{
	SlSimdMath::SlMat::Identity().Store(m_transform);
	m_tuning.m_unknown1C = 0;
	m_tuning.m_strength = 1.0f;
	m_tuning.m_noiseSpeed = 1.0f;
	m_tuning.m_falloff = SlParticleAffectorFalloff_None;
	m_styleBit = 0;
	m_tuning.m_noiseAmplitude = 0.0f;
	m_tuning.m_falloffExponent = 1.0f;
	m_tuning.m_range = 1.0f;
	m_tuning.m_unknown18 = 1.0f;
	m_pSystem = 0;
}

SlDefinitionParticleAffector_Basic::SlDefinitionParticleAffector_Basic()
{
	m_type = kType_Basic;
	m_kind = SlParticleAffectorForce_Gravity;
	m_unknown84 = kFill;
	m_unknown88 = kFill;
	m_unknown8C = kFill;
}

SlDefinitionParticleAffector_Turbulance::SlDefinitionParticleAffector_Turbulance()
{
	m_type = kType_Turbulance;
	const __m128 one = _mm_set1_ps(1.0f);
	SlSimdMath::SlVec(one).Store(m_magnitude);
	SlSimdMath::SlVec(one).Store(m_speed);
	SlSimdMath::SlVec(one).Store(m_frequency);
}

// the strength this frame: the definition's, or with noise from the shared table as the time runs
void SlInstanceParticleAffector::Update(float dt)
{
	if (m_enabled == 0)
	{
		return;
	}
	const SlDefinitionParticleAffector* const definition = m_pDefinition;
	const SlParticleAffectorTuning& tuning = definition->m_tuning;
	if (tuning.m_noiseAmplitude == 0.0f)
	{
		m_strength = tuning.m_strength * m_scale;
		return;
	}
	const float time = tuning.m_noiseSpeed * dt + m_time;
	m_time = time;
	const unsigned int index = static_cast<unsigned int>(static_cast<int>(time));
	const float fraction = time - static_cast<float>(floor(time));
	const float noise = fraction * g_SlParticle_NoiseTable[(index + 1) & 0xFF] + (1.0f - fraction) * g_SlParticle_NoiseTable[index & 0xFF];
	m_strength = ((noise * 0.5f + 0.5f) * tuning.m_noiseAmplitude + tuning.m_strength) * m_scale;
}

// the strength, then the velocity of the noise offset moved on by the definition's speed
void SlInstanceParticleAffector_Turbulance::Update(float dt)
{
	SlInstanceParticleAffector::Update(dt);
	const SlDefinitionParticleAffector_Turbulance* const definition = static_cast<const SlDefinitionParticleAffector_Turbulance*>(m_pDefinition.Get());
	const __m128 velocity = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(dt), SlSimdMath::SlVec(definition->m_speed).m), SlSimdMath::SlVec(m_velocity).m);
	SlSimdMath::SlVec(velocity).Store(m_velocity);
}

// the system's affector list without this one (the last takes its place)
void SlInstanceParticleSystem::RemoveAffector(SlInstanceParticleAffector* affector)
{
	SePointerArray& affectors = m_affectors;
	void** item = affectors.m_ppData;
	if (item == 0)
	{
		return;
	}
	void** const end = item + affectors.m_uCount;
	int index = 0;
	if (item == end)
	{
		return;
	}
	while (*item != affector)
	{
		++item;
		++index;
		if (item == end)
		{
			return;
		}
	}
	if (index != -1)
	{
		affectors.m_ppData[index] = affectors.m_ppData[affectors.m_uCount - 1];
		--affectors.m_uCount;
	}
}

SlInstanceParticleAffector::SlInstanceParticleAffector()
	: m_enabled(1), m_time(0.0f), m_scale(1.0f), m_strength(0.0f)
{
	SlSimdMath::SlMat::Identity().Store(m_transform);
}

void SlInstanceParticleAffector::Trigger()
{
	m_enabled = 1;
	ResetVars();
}

void SlInstanceParticleAffector::ResetVars()
{
	m_time = 0.0f;
}

void SlInstanceParticleAffector::Shutdown()
{
	SlInstanceParticleSystem* const system = m_pSystem;
	if (system != 0)
	{
		system->RemoveAffector(this);
		m_pSystem = 0;
	}
}

void SlInstanceParticleAffector_Turbulance::ResetVars()
{
	m_time = 0.0f;
	SlSimdMath::SlVec(_mm_load_ps(&static_cast<const SlDefinitionParticleAffector_Turbulance*>(m_pDefinition.Get())->m_offset.X())).Store(m_velocity);
}

// the definition's transform, room for 16 containers, and a place in the system's affectors
void SlInstanceParticleAffector::Init(SlDefinitionParticleAffector* definition, SlInstanceParticleSystem* system)
{
	if (definition == 0 || system == 0)
	{
		return;
	}
	m_pDefinition = definition;
	SlSimdMath::CopyMatrix(m_transform, definition->m_transform);
	m_containers.Reserve(kContainerReserve);
	m_containers.m_uGrowBy = kContainerReserve;
	if (m_pSystem == 0)
	{
		system->m_affectors.Add(this);
		m_pSystem = system;
	}
}

// the instances made for a system
SlInstanceParticleAffector* SlDefinitionParticleAffector_Basic::Instance(SlInstanceParticleSystem* system)
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlInstanceParticleAffector_Basic), 0x10);
	if (memory == 0)
	{
		return 0;
	}
	SlInstanceParticleAffector* const affector = new (memory) SlInstanceParticleAffector_Basic();
	affector->Init(this, system);
	return affector;
}

SlInstanceParticleAffector* SlDefinitionParticleAffector_Collision::Instance(SlInstanceParticleSystem* system)
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlInstanceParticleAffector_Collision), 0x10);
	if (memory == 0)
	{
		return 0;
	}
	SlInstanceParticleAffector* const affector = new (memory) SlInstanceParticleAffector_Collision();
	affector->Init(this, system);
	return affector;
}

SlInstanceParticleAffector* SlDefinitionParticleAffector_Turbulance::Instance(SlInstanceParticleSystem* system)
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlInstanceParticleAffector_Turbulance), 0x10);
	if (memory == 0)
	{
		return 0;
	}
	SlInstanceParticleAffector* const affector = new (memory) SlInstanceParticleAffector_Turbulance();
	affector->Init(this, system);
	return affector;
}
