#pragma once
// Hand-written (docs/Overrides.csv: include). The values and patron lists of the Wwise environments
// (SeAudio_Wwise_Environment_Node.cpp).
// Known: the original's name EnvironmentVal (SlAudio_Wwise::SetEnvironmentsValues, laid out as the
// sound engine's AkAuxSendValue: the environment's id and its value); the patron pairs (the node id
// GetPatronId gives and the node's environment object, AddPatron); the arrays sit in 0x20-byte blocks
// (the patron list's allocation in OnPostLoadResolve, the environment object's two arrays) whose last
// two words nothing touches, deleted through the shared scalar deleting destructor. Assumed: the names
// other than EnvironmentVal. Not verified against the running game.
#include "SeCore/Common/Se_TDataArray.h"

class SeAudio_Wwise_Environment_Object;

// an environment's value for one game object
class EnvironmentVal
{
public:
	unsigned int m_environment;   // +0x0 (the environment's Wwise id)
	float m_value;                // +0x4
};

// a node that takes part in an environment
struct SeAudio_Wwise_EnvironmentPatron
{
	unsigned int m_nodeId;                                 // +0x0 (the node's uid)
	SeAudio_Wwise_Environment_Object* m_pObject;         // +0x4
};

template <class T>
class SeAudio_WwisePairArray : public Se_TDataArray<T>
{
public:
	unsigned int m_unknown18;   // +0x18
	unsigned int m_unknown1C;   // +0x1C
};

typedef SeAudio_WwisePairArray<EnvironmentVal > SeAudio_WwiseEnvironmentValues;
typedef SeAudio_WwisePairArray<SeAudio_Wwise_EnvironmentPatron > SeAudio_WwiseEnvironmentPatrons;
