// What VehicleAudioBase::CreateInstanceNodes makes instances for: which of the three definitions, the name suffix and
// the parent nodes. Its destructor is implicit.
#pragma once
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"

class SeInstanceNode;

class VehicleAudio_InstanceMap
{
public:
	VehicleAudio_InstanceMap(int definition, int suffix) : m_definition(definition), m_suffix(suffix) {}

	int m_definition;                                   // +0x00 index into VehicleAudioBase::m_definitions
	int m_suffix;                                       // +0x04 index into the name suffixes
	Se_TPointerArray<SeInstanceNode > m_parents;          // +0x08
};
