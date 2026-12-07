#pragma once
// Hand-written (docs/Overrides.csv: hand). The message a time line event sends when it starts or
// ends (SeTimeLineEvents.cpp, SeTimeLineNodes.cpp): where it goes (m_destination: none, the
// system, the children, a node, a nearby instance), which message (m_message: trigger, stop
// trigger, enable, disable, enable / disable render, enable / disable update), a value, and the
// destination node (by id until it is resolved). Two of them sit in a timeline event definition (0x20 bytes each).
// Known: the offsets the code reads and the constructor's values. Assumed: every name; the last
// two words are not read by this code. Not verified against the running game.
#include "SeCore/Common/SePtr.h"

class SeAttribute;
class SeMessageBase;
class SeNodeBase;

class TimeLineEventMessage
{
public:
	enum
	{
		kDestination_None = 0,
		kDestination_System = 1,
		kDestination_Children = 2,
		kDestination_Node = 3,
		kDestination_NearbyInstance = 4
	};

	// m_message values; names from the editor combo strings (g_TimeLineEventMessage_MessageNames)
	enum
	{
		kMessage_Trigger = 0,
		kMessage_StopTrigger = 1,
		kMessage_Enable = 2,
		kMessage_Disable = 3,
		kMessage_EnableRender = 4,
		kMessage_DisableRender = 5,
		kMessage_EnableUpdate = 6,
		kMessage_DisableUpdate = 7
	};

	TimeLineEventMessage()
	{
		m_destination = kDestination_Node;
		m_message = 9;
		m_value = 0;
		m_destinationNode = static_cast<SeNodeBase*>(0);
		m_destinationUid = 0;
	}

	void SetUpMessageParams(SeMessageBase* message);                                         // 0x00578270
	bool SendMessage(SePtr<SeNodeBase > event, SePtr<SeNodeBase > destination);      // 0x00578370
	void AddDestinationComboStrings(SeAttribute* attribute);                                 // 0x005784E0
	void AddMessageComboStrings(SeAttribute* attribute);                                     // 0x005787B0

	int m_destination;                              // +0x00
	int m_message;                                  // +0x04
	int m_value;                                    // +0x08
	unsigned int m_destinationUid;                  // +0x0C
	SePtr<SeNodeBase > m_destinationNode;      // +0x10
	unsigned int m_unknown18[2];
};
