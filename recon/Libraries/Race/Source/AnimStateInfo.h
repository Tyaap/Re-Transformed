#pragma once
// The animation state definitions AnimationManager builds from the animation
// workbook (Libraries/Race/Source/AnimationManager.cpp) and the database entries that keep them, one
// per vehicle type and animation file prefix. Animator::Create and VehicleModel::Create take the
// definitions (sAnimStateInfo); AnimationControllerStream::Create copies one stream's info.
// Guessed: every name.
#include "SeCore/Common/SePtr.h"

class SeNodeBase;

// One animation stream of a state: the column's name hash, the animation name and the
// "AnimParams" sheet's priority, looping flag and queue time. A list ends with the hash
// 0x609726EB.
class AnimationControllerStreamInfo
{
public:
	unsigned int m_nameHash; // +0x00
	const char* m_animName; // +0x04
	int m_priority; // +0x08
	unsigned int m_looping; // +0x0C
	float m_queueTime; // +0x10
};

// One animation state: its streams, the state's hash (0x49014267 ends the table), the stream
// count and the two priorities of the state table's row.
class AnimStateDef
{
public:
	AnimationControllerStreamInfo* m_pStreams; // +0x00
	unsigned int m_hash; // +0x04
	short m_streamCount; // +0x08
	unsigned char m_priority; // +0x0A
	unsigned char m_altPriority; // +0x0B  Guessed: the name.
};

// The state definitions of one animation set and the file prefix they belong to; returned by value, so no constructor.
class sAnimStateInfo
{
public:
	AnimStateDef* m_pStates; // +0x00
	const char* m_pFilePrefix; // +0x04
};

// One entry of the animation database (a std::vector of them): the racer hash, the
// vehicle type ("driver", "car", ...), the animation file prefix, the scene path and the state
// definitions; GetAnimDefs looks entries up by type and prefix.
class AnimationDatabaseEntry
{
public:
	unsigned int m_racerHash; // +0x00 the RacerInfo hash
	const char* m_type; // +0x04
	unsigned int m_unknown8; // +0x08 only copied, never set
	const char* m_pFilePrefix; // +0x0C
	const char* m_scenePath; // +0x10
	sAnimStateInfo m_info; // +0x14
	SePtr<SeNodeBase> m_node; // +0x1C never set here
	bool m_loaded; // +0x24 cleared on creation
};
