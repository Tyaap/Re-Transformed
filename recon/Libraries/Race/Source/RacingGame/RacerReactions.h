#pragma once
#include "RacerPendingReaction.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/GenHashTable_AnimationHashes.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Message;
class SeInstanceTransformNode;

class RacerReactionService : public ServiceBase
{
public:
	virtual ~RacerReactionService(); // 0x007C1600
	virtual void OnMsg(Message*) override; // 0x0068CB30
	virtual void InitialiseService(); // 0x007C11A0
	virtual void SetServiceObject(void*); // 0x007C0920
	virtual void UpdateService(float); // 0x007C1640
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its timers run on dt and its
	// triggers are edges (a place gained); the driver's animations it requests step in the synchronised update
	// (RacerAnimation::SynchronisedUpdateService)
	virtual unsigned int UpdatesEveryTick() const { return 1; }

	bool PlayNextReaction();  // 0x007C0930
	void CalcCanDoReaction();  // 0x007C09F0
	void UpdateReactionStack(float);  // 0x007C0A50
	void Reset();  // 0x007C0AE0
	bool RequestReaction(GenHashTable_AnimationHashes, Racer*, float, unsigned int);  // 0x007C0BD0
	void MonitorReactionTriggers(float);  // 0x007C0DC0
	RacerReactionService();  // 0x007C1070
	SeInstanceTransformNode* FindHeadTrackTarget(SePtr<SeInstanceTransformNode>, float, float);  // 0x007C11B0
	void UpdateHeadTracking(float);  // 0x007C1380

	unsigned int m_count; // +0x14
	unsigned int m_flags; // +0x18
	int m_unknown1C; // +0x1C
	float m_randomTime; // +0x20
	RacerPendingReaction m_stack[8]; // +0x24
	Racer* m_pRacer; // +0xA4
	int m_nextParam; // +0xA8
	unsigned int m_nextState; // +0xAC
	int m_lastPlace; // +0xB0
	int m_unknownB4; // +0xB4
	char m_unknownB8[0x4];
	int m_unknownBC; // +0xBC
	float m_tauntTimer; // +0xC0
	float m_tauntChance; // +0xC4
	unsigned char m_unknownC8; // +0xC8
	char m_padC9[0x3];
	char m_unknownCC[0x4];
	float m_unknownD0; // +0xD0
	int m_unknownD4; // +0xD4
	float m_headTrackHold; // +0xD8
	float m_headTrackTimer; // +0xDC
	SePtr<SeInstanceTransformNode> m_headTarget; // +0xE0
	SePtr<SeInstanceTransformNode> m_lastHeadTarget; // +0xE8
};
