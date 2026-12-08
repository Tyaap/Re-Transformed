// The editor attribute table of Water13SurfaceWavesDefNode: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "Water13SplashDefinitions.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "WaterManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>
#include <stdlib.h>

class SeMenu;

namespace
{
	// a float attribute's steps and range, set inside the AddChild expression.
	inline void SetSteps(SeAttribute* attribute, float smallStep, float largeStep, float minValue, float maxValue)
	{
		attribute->m_type.m_fStep = smallStep;
		attribute->m_type.m_fScale = largeStep;
		attribute->m_type.m_fMin = minValue;
		attribute->m_type.m_fMax = maxValue;
	}
}

void Water13SurfaceWavesDefNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("Wave_0", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, 1, -1, -1, 0);
	attributes->AddChild("Enabled_0", SeDataType(0x305, 0, 0x7FFFFFFF), &m_sources[0].m_enabled, 1, -1, -1, 0);
	SetSteps(attributes->AddChild("Wavelength_0", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[0].m_wavelength, 1, -1, -1, 0), 1.0f, 10.0f, 0.0f, 10000.0f);
	SetSteps(attributes->AddChild("Direction_0", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[0].m_direction, 1, -1, -1, 0), 0.1f, 10.0f, 0.0f, 360.0f);
	SetSteps(attributes->AddChild("Amplitude_0", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[0].m_amplitude, 1, -1, -1, 0), 0.01f, 0.1f, 0.0f, 100.0f);
	SetSteps(attributes->AddChild("Speed_0", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[0].m_speed, 1, -1, -1, 0), 1.0f, 100.0f, -100000.0f, 100000.0f);
	SeAttribute* const steepness0 = attributes->AddChild("Steepness_0", SeDataType(0x505, 0, 0x7FFFFFFF), &m_sources[0].m_steepness, 1, -1, -1, 0);
	steepness0->AddEnumValue("1", 1);
	steepness0->AddEnumValue("2", 2);
	steepness0->AddEnumValue("4", 4);
	steepness0->AddEnumValue("8", 8);
	attributes->AddChild("Wave_1", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, 1, -1, -1, 0);
	attributes->AddChild("Enabled_1", SeDataType(0x305, 0, 0x7FFFFFFF), &m_sources[1].m_enabled, 1, -1, -1, 0);
	SetSteps(attributes->AddChild("Wavelength_1", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[1].m_wavelength, 1, -1, -1, 0), 1.0f, 10.0f, 0.0f, 10000.0f);
	SetSteps(attributes->AddChild("Direction_1", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[1].m_direction, 1, -1, -1, 0), 0.1f, 10.0f, 0.0f, 360.0f);
	SetSteps(attributes->AddChild("Amplitude_1", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[1].m_amplitude, 1, -1, -1, 0), 0.01f, 0.1f, 0.0f, 100.0f);
	SetSteps(attributes->AddChild("Speed_1", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[1].m_speed, 1, -1, -1, 0), 1.0f, 100.0f, -100000.0f, 100000.0f);
	SeAttribute* const steepness1 = attributes->AddChild("Steepness_1", SeDataType(0x505, 0, 0x7FFFFFFF), &m_sources[1].m_steepness, 1, -1, -1, 0);
	steepness1->AddEnumValue("1", 1);
	steepness1->AddEnumValue("2", 2);
	steepness1->AddEnumValue("4", 4);
	steepness1->AddEnumValue("8", 8);
	attributes->AddChild("Wave_2", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, 1, -1, -1, 0);
	attributes->AddChild("Enabled_2", SeDataType(0x305, 0, 0x7FFFFFFF), &m_sources[2].m_enabled, 1, -1, -1, 0);
	SetSteps(attributes->AddChild("Wavelength_2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[2].m_wavelength, 1, -1, -1, 0), 1.0f, 10.0f, 0.0f, 10000.0f);
	SetSteps(attributes->AddChild("Direction_2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[2].m_direction, 1, -1, -1, 0), 0.1f, 10.0f, 0.0f, 360.0f);
	SetSteps(attributes->AddChild("Amplitude_2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[2].m_amplitude, 1, -1, -1, 0), 0.01f, 0.1f, 0.0f, 100.0f);
	SetSteps(attributes->AddChild("Speed_2", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[2].m_speed, 1, -1, -1, 0), 1.0f, 100.0f, -100000.0f, 100000.0f);
	SeAttribute* const steepness2 = attributes->AddChild("Steepness_2", SeDataType(0x505, 0, 0x7FFFFFFF), &m_sources[2].m_steepness, 1, -1, -1, 0);
	steepness2->AddEnumValue("1", 1);
	steepness2->AddEnumValue("2", 2);
	steepness2->AddEnumValue("4", 4);
	steepness2->AddEnumValue("8", 8);
	attributes->AddChild("Wave_3", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, 1, -1, -1, 0);
	attributes->AddChild("Enabled_3", SeDataType(0x305, 0, 0x7FFFFFFF), &m_sources[3].m_enabled, 1, -1, -1, 0);
	SetSteps(attributes->AddChild("Wavelength_3", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[3].m_wavelength, 1, -1, -1, 0), 1.0f, 10.0f, 0.0f, 10000.0f);
	SetSteps(attributes->AddChild("Direction_3", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[3].m_direction, 1, -1, -1, 0), 0.1f, 10.0f, 0.0f, 360.0f);
	SetSteps(attributes->AddChild("Amplitude_3", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[3].m_amplitude, 1, -1, -1, 0), 0.01f, 0.1f, 0.0f, 100.0f);
	SetSteps(attributes->AddChild("Speed_3", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_sources[3].m_speed, 1, -1, -1, 0), 1.0f, 100.0f, -100000.0f, 100000.0f);
	SeAttribute* const steepness3 = attributes->AddChild("Steepness_3", SeDataType(0x505, 0, 0x7FFFFFFF), &m_sources[3].m_steepness, 1, -1, -1, 0);
	steepness3->AddEnumValue("1", 1);
	steepness3->AddEnumValue("2", 2);
	steepness3->AddEnumValue("4", 4);
	steepness3->AddEnumValue("8", 8);
	attributes->AddChild("Version", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_version, 1, -1, -1, 0);
}

Water13SurfaceWavesDefNode::~Water13SurfaceWavesDefNode()
{
}

//  four waves, each shorter and lower than the one before
Water13SurfaceWavesDefNode::Water13SurfaceWavesDefNode()
	: m_version(2)
{
	float wavelength = 200.0f;
	float amplitude = 3.0f;
	float speed = 5.0f;
	float direction = 0.0f;
	Water13WaveSource* source = m_sources;
	for (int i = 4; i != 0; --i, ++source)
	{
		source->m_steepness = 2;
		source->m_wavelength = wavelength;
		source->m_enabled = 0;
		source->m_direction = direction;
		source->m_amplitude = amplitude;
		source->m_speed = speed;
		wavelength *= 0.73473245f;
		amplitude *= 0.73473245f;
		speed *= 0.73473245f;
		direction += 67.345f;
	}
	UpdateWaveSet();
}

int Water13SurfaceWavesDefNode::OnPostLoadResolve()
{
	if (SeGraphNode::OnPostLoadResolve() == 0)
	{
		return 0;
	}
	UpdateWaveSet();
	return 1;
}

//  the constants of the four waves; a disabled one is flat and counts as the least steep
void Water13SurfaceWavesDefNode::UpdateWaveSet()
{
	m_waves.m_steepnessMasks[2] = 0;
	m_waves.m_steepnessMasks[1] = 0;
	m_waves.m_steepnessMasks[0] = 0;
	unsigned int bit = 1;
	const Water13WaveSource* wave = m_sources;
	for (int i = 0; i < 4; ++i, ++wave)
	{
		const Water13WaveSource& source = *wave;
		if (source.m_enabled != 0)
		{
			const float frequency = static_cast<float>(static_cast<double>(kTwoPi) / source.m_wavelength);
			const float phaseSpeed = source.m_speed * frequency;
			const float angle = static_cast<float>(source.m_direction * static_cast<double>(kDegreesToRadians));
			m_waves.m_amplitude[i] = source.m_amplitude;
			m_waves.m_directionCos[i] = cos(angle);
			m_waves.m_directionSin[i] = sin(angle);
			m_waves.m_frequency[i] = frequency;
			m_waves.m_phaseSpeed[i] = phaseSpeed;
			const unsigned int steepness = source.m_steepness;
			if (steepness > 6)
			{
				m_waves.m_steepnessMasks[2] |= bit;
			}
			else if (steepness > 3)
			{
				m_waves.m_steepnessMasks[1] |= bit;
			}
			else if (steepness > 1)
			{
				m_waves.m_steepnessMasks[0] |= bit;
			}
		}
		else
		{
			m_waves.m_amplitude[i] = 0.0f;
			m_waves.m_directionCos[i] = 0.0f;
			m_waves.m_phaseSpeed[i] = 0.0f;
			m_waves.m_directionSin[i] = 1.0f;
			m_waves.m_frequency[i] = 1.0f;
			m_waves.m_steepnessMasks[0] |= bit;
		}
		bit = _rotl(bit, 1);
	}
}

SE_RTTI* Water13SurfaceWavesDefNode::GetSE_RTTI() const  // 0x00456010
{
	return &Water13SurfaceWavesDefNode::m_SE_RTTI;
}

SE_RTTI* Water13SurfaceWavesDefNode::GetSE_RTTIPtr() const
{
	return &Water13SurfaceWavesDefNode::m_SE_RTTI;
}

SeManagerBase* Water13SurfaceWavesDefNode::GetManager() const  // 0x00456020
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int Water13SurfaceWavesDefNode::GetManagerListVisible()  // 0x00456040
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int Water13SurfaceWavesDefNode::GetMetaFileSerialise() const  // 0x00456050
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void Water13SurfaceWavesDefNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00456060
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}
