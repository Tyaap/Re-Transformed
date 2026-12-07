#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeParticle/Common/SeParticleEmitter.h"
#include "SeParticle/Common/SeParticleStyle.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "SeSceneGraph/Common/SeGraphNode.h"

#include "SeParticle/Common/SeParticleSystem.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "SeCore/Common/SeNodeBase.h"

// The editor attributes of the particle emitter nodes: each AddChild names a member, gives its
// data type (SeDataType: a type id in the low byte plus flags; 0x700 starts a group with no data)
// and the bit to edit for flag words (the fifth argument; -1 for whole values). The definition node
// finds the particle system it belongs to when it is loaded.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than the name, type and data pointer, AddEnumValue / AddPickerType
// (unnamed helpers, see the request files), SeDefinitionParticleSystemNode::m_SE_RTTI (the RTTI block
// the emitters look for; its class is inferred from the use).

class SeMenu;

// the nearest ancestor whose class derives from rtti (DerivesFrom, slot 55)
SeGraphNode* SeGraphNode::FindAncestorThatDerivesFrom(const SE_RTTI& rtti)
{
	const SeGraphNode* node = this;
	for (;;)
	{
		node = node->GetParent();
		if (node == 0)
		{
			return 0;
		}
		if (node->DerivesFrom(rtti) != 0)
		{
			return const_cast<SeGraphNode*>(node);
		}
	}
}

int SeDefinitionParticleEmitterNode::OnCreatedObjectFromFile()
{
	SeGraphNode* const system = FindAncestorThatDerivesFrom(SeDefinitionParticleSystemNode::m_SE_RTTI);
	m_pSystemNode = system;
	OnCreate();
	ReflectAttributeChanges();
	return 1;
}

void SeInstanceParticleEmitterNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("SpawnRateModifier", SeDataType(7, 0, 0x7FFFFFFF), &m_fSpawnRateModifier, 1, -1, -1, 0);
	attributes->AddChild("Scale_Mul", SeDataType(16, 0, 0x7FFFFFFF), &m_scaleMul, 1, -1, -1, 0);
	attributes->AddChild("Life_Mul", SeDataType(7, 0, 0x7FFFFFFF), &m_fLifeMul, 1, -1, -1, 0);
	attributes->AddChild("Colour_Mul", SeDataType(16, 0, 0x7FFFFFFF), &m_colourMul, 1, -1, -1, 0);
	attributes->AddChild("Velocity_Mul", SeDataType(16, 0, 0x7FFFFFFF), &m_velocityMul, 1, -1, -1, 0);
	attributes->AddChild("OffsetU", SeDataType(7, 0, 0x7FFFFFFF), &m_fOffsetU, 1, -1, -1, 0);
	attributes->AddChild("OffsetV", SeDataType(7, 0, 0x7FFFFFFF), &m_fOffsetV, 1, -1, -1, 0);
	SeAttribute* const child8 = attributes->AddChild("NoiseOffset", SeDataType(7, 0, 0x7FFFFFFF), &m_fNoiseOffset, 1, -1, -1, 0);
	child8->m_type.m_fMin = 0.0f;
	child8->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("m_AnimParams_m_iSpawnRateChannel", SeDataType(0x30005, 0, 0x7FFFFFFF), &m_iSpawnRateChannel, 1, -1, -1, 0);
	attributes->AddChild("m_AnimParams_m_iSpawnSpeedChannel", SeDataType(0x30005, 0, 0x7FFFFFFF), &m_iSpawnSpeedChannel, 1, -1, -1, 0);
}

// Made from a file: the particle system instance above is found and, with a definition and no
// emitter yet, the emitter is made in its library system; without the system that is left for
// later (reported).
int SeInstanceParticleEmitterNode::OnCreatedObjectFromFile()
{
	SeGraphNode* const system = FindAncestorThatDerivesFrom(SeInstanceParticleSystemNode::m_SE_RTTI);
	m_pSystemNode = system;
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return 1;
	}
	SeDefinitionParticleEmitterNode* const definition = static_cast<SeDefinitionParticleEmitterNode*>(m_pDefinition.Get());
	if (definition == 0 || m_pEmitter != 0)
	{
		return 1;
	}
	SlInstanceParticleSystem* library;
	if (m_pSystemNode != 0 && (library = static_cast<SeInstanceParticleSystemNode*>(m_pSystemNode.Get())->m_pSystem) != 0)
	{
		SlInstanceParticleEmitter* const emitter = definition->m_pEmitter->CreateInstance(library);
		m_pEmitter = emitter;
		return 1;
	}
	SlDebugPrintf(SlDebugLevel_Info, "Instance (%s). Definition not resolved yet. Should Happen later.", GetName());
	return 1;
}

void SeDefinitionParticleEmitterNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_metaFileSerialise = 1;
	attributes->AddChild("Style Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child2 = attributes->AddChild("ParticleStyle", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_style, 1, -1, -1, 0);
	child2->AddPickerType(SeDefinitionParticleStyleNode::m_SE_RTTI.m_pName);
	attributes->AddChild("m_localStyleUIDHash", SeDataType(0x8050005, 0, 0x7FFFFFFF), &m_uStyleHash, 1, -1, -1, 0);
	attributes->AddChild("ParticleStyleName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_styleName, 1, -1, -1, 0);
	attributes->AddChild("Timing Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("ConstantSpawn", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_timingParams.m_uiFlags, 1, 0, -1, 0);
	attributes->AddChild("WaitForTrigger", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_timingParams.m_uiFlags, 1, 1, -1, 0);
	attributes->AddChild("SpawnRateNoise", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_timingParams.m_uiFlags, 1, 3, -1, 0);
	SeAttribute* const child9 = attributes->AddChild("SpawnRate", SeDataType(7, 0, 0x7FFFFFFF), &m_timingParams.m_fSpawnRate, 1, -1, -1, 0);
	child9->m_type.m_fMin = 0.0f;
	child9->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child10 = attributes->AddChild("SpawnDuration", SeDataType(7, 0, 0x7FFFFFFF), &m_timingParams.m_fSpawnDuration, 1, -1, -1, 0);
	child10->m_type.m_fMin = 0.0f;
	child10->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child11 = attributes->AddChild("SpawnDuration_Random", SeDataType(7, 0, 0x7FFFFFFF), &m_timingParams.m_fSpawnDurationRandom, 1, -1, -1, 0);
	child11->m_type.m_fMin = 0.0f;
	child11->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child12 = attributes->AddChild("SpawnDelay", SeDataType(7, 0, 0x7FFFFFFF), &m_timingParams.m_fSpawnDelay, 1, -1, -1, 0);
	child12->m_type.m_fMin = 0.0f;
	child12->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child13 = attributes->AddChild("SpawnDelay_Random", SeDataType(7, 0, 0x7FFFFFFF), &m_timingParams.m_fSpawnDelayRandom, 1, -1, -1, 0);
	child13->m_type.m_fMin = 0.0f;
	child13->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("InitialDelay", SeDataType(7, 0, 0x7FFFFFFF), &m_timingParams.m_fInitialDelay, 1, -1, -1, 0);
	attributes->AddChild("InitialDelay_Random", SeDataType(7, 0, 0x7FFFFFFF), &m_timingParams.m_fInitialDelayRandom, 1, -1, -1, 0);
	SeAttribute* const child16 = attributes->AddChild("NumSpawns", SeDataType(6, 0, 0x7FFFFFFF), &m_timingParams.m_iNumSpawns, 1, -1, -1, 0);
	child16->m_type.m_iMin = -1;
	child16->m_type.m_iMax = 0x7FFFFFFF;
	attributes->AddChild("InterFrameInterpolation", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_spawnParams.m_flags, 1, 1, -1, 0);
	attributes->AddChild("ParticlesPerMetre", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_timingParams.m_uiFlags, 1, 2, -1, 0);
	SeAttribute* const child19 = attributes->AddChild("PPM", SeDataType(7, 0, 0x7FFFFFFF), &m_timingParams.m_fPPM, 1, -1, -1, 0);
	child19->m_type.m_fMin = 0.0f;
	child19->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("SpawnRateNoiseAdd", SeDataType(7, 0, 0x7FFFFFFF), &m_timingParams.m_fSpawnRateNoiseAdd, 1, -1, -1, 0);
	attributes->AddChild("SpawnRateNoiseSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_timingParams.m_fSpawnRateNoiseSpeed, 1, -1, -1, 0);
	attributes->AddChild("Shape Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child23 = attributes->AddChild("EmitterShape", SeDataType(1285, 0, 0x7FFFFFFF), &m_spawnParams.m_shape, 1, -1, -1, 0);
	child23->AddEnumValue("Default", 0);
	child23->AddEnumValue("Eliptical", 1);
	child23->AddEnumValue("BoxFrameXY", 2);
	attributes->AddChild("PositionAngle", SeDataType(16, 0, 0x7FFFFFFF), &m_spawnParams.m_positionAngle, 1, -1, -1, 0);
	attributes->AddChild("PositionAngle_Random", SeDataType(16, 0, 0x7FFFFFFF), &m_spawnParams.m_positionAngleRandom, 1, -1, -1, 0);
	attributes->AddChild("LinkPosAndVel", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_spawnParams.m_flags, 1, 0, -1, 0);
	attributes->AddChild("VelocitySpin", SeDataType(16, 0, 0x7FFFFFFF), &m_spawnParams.m_velocitySpin, 1, -1, -1, 0);
	attributes->AddChild("VelocitySpin_Random", SeDataType(16, 0, 0x7FFFFFFF), &m_spawnParams.m_velocitySpinRandom, 1, -1, -1, 0);
	attributes->AddChild("NormaliseVelocity", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_spawnParams.m_flags, 1, 3, -1, 0);
	attributes->AddChild("EmitterVelocity", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_spawnParams.m_flags, 1, 2, -1, 0);
	attributes->AddChild("EmitterVelocityMul", SeDataType(7, 0, 0x7FFFFFFF), &m_spawnParams.m_emitterVelocityMul, 1, -1, -1, 0);
	attributes->AddChild("Eliptical Shape Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child33 = attributes->AddChild("Radius_A", SeDataType(7, 0, 0x7FFFFFFF), &m_spawnParams.m_radiusA, 1, -1, -1, 0);
	child33->m_type.m_fMin = 0.0f;
	child33->m_type.m_fMax = 1.0f;
	SeAttribute* const child34 = attributes->AddChild("Radius_B", SeDataType(7, 0, 0x7FFFFFFF), &m_spawnParams.m_radiusB, 1, -1, -1, 0);
	child34->m_type.m_fMin = 0.0f;
	child34->m_type.m_fMax = 1.0f;
	SeAttribute* const child35 = attributes->AddChild("Radial_Start", SeDataType(7, 0, 0x7FFFFFFF), &m_spawnParams.m_radialStart, 1, -1, -1, 0);
	child35->m_type.m_fMin = 0.0f;
	child35->m_type.m_fMax = 1.0f;
	SeAttribute* const child36 = attributes->AddChild("Radial_Size", SeDataType(7, 0, 0x7FFFFFFF), &m_spawnParams.m_radialSize, 1, -1, -1, 0);
	child36->m_type.m_fMin = 0.0f;
	child36->m_type.m_fMax = 1.0f;
	SeAttribute* const child37 = attributes->AddChild("Polar_Start", SeDataType(7, 0, 0x7FFFFFFF), &m_spawnParams.m_polarStart, 1, -1, -1, 0);
	child37->m_type.m_fMin = 0.0f;
	child37->m_type.m_fMax = 1.0f;
	SeAttribute* const child38 = attributes->AddChild("Polar_Size", SeDataType(7, 0, 0x7FFFFFFF), &m_spawnParams.m_polarSize, 1, -1, -1, 0);
	child38->m_type.m_fMin = 0.0f;
	child38->m_type.m_fMax = 1.0f;
	attributes->AddChild("UV Offset", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child40 = attributes->AddChild("OffsetU", SeDataType(7, 0, 0x7FFFFFFF), &m_spawnParams.m_offsetU, 1, -1, -1, 0);
	child40->m_type.m_fMin = -1.0f;
	child40->m_type.m_fMax = 1.0f;
	SeAttribute* const child41 = attributes->AddChild("OffsetV", SeDataType(7, 0, 0x7FFFFFFF), &m_spawnParams.m_offsetV, 1, -1, -1, 0);
	child41->m_type.m_fMin = -1.0f;
	child41->m_type.m_fMax = 1.0f;
	attributes->AddChild("m_uiSlParticleEmitterTimingParams_Flags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_timingParams.m_uiFlags, 1, -1, -1, 0);
	attributes->AddChild("SpawnParamsFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_spawnParams.m_flags, 1, -1, -1, 0);
}
