#pragma once
// Hand-written (docs/Overrides.csv: hand). The engine's limbo (SeApp): nodes on their way out are parked
// here until they can be deleted.
// The nodes still busy (each says when it may go; Empty moves them on).
// Three arrays of nodes waiting to be deleted, filled by turns (a field picks the one AddNode fills;
// Empty(i) deletes array i's nodes, Empty(-1) all of them).
// Open (set by the constructor, cleared by Close).
// The lock AddNode and Empty take.
// Known from: the constructor and destructor (in SeApp.cpp), PreAllocate, AddNode, Empty, Close,
// Advance. Guessed: the names (the original's SeLimbo::PreAllocate/AddNode/Empty/Close). Not verified
// against the running game.
#include "SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"

class SeLimbo
{
public:
	SeLimbo()
	{
		m_open = 1;
		m_emptying = 1;
		m_current = 0;
		PreAllocate();
	}

	~SeLimbo()
	{
	}

	void PreAllocate();                                 // 0x00500470
	void AddNode(SeNodeBase* node);                   // 0x00501060
	void Empty(int which);                              // 0x00501570
	void Close();                                       // 0x00501710
	int HasNodes() const;                               // 0x00500990
	void Advance();                                     // 0x00501810

	Se_TPointerArray<SeNodeBase > m_busy;                 // +0x00
	Se_TPointerArray<SeNodeBase > m_waiting[3];           // +0x18
	int m_open;                                         // +0x60
	SlMutex m_mutex;                                  // +0x64
	unsigned int m_emptying;                            // +0x80 the array the next Advance empties
	unsigned int m_current;                             // +0x84
};
