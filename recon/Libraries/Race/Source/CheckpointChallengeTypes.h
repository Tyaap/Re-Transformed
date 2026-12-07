#pragma once
// Hand-written: the checkpoint challenge's records (Race_GameTypeCheckpointChallenge).
// CheckpointChallengeItem (+0x130, eight of them): an answer's cube in the track, its trigger volume
// and where it stands. CheckpointChallengePlayer (+0x430, eight of them): a player's score.
// Guessed: the names. Not verified against the running game.
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class CheckpointChallengeItem
{
public:
	CheckpointChallengeItem();                                  // 0x0076D450

	void SetTransform(const SlSimdMath::SlMatrix4& matrix);   // 0x0076D4C0
	TriggerPhantomInstanceNode* CreateTrigger(unsigned int index, unsigned int definition,
		unsigned int message, int numActivations);    // 0x0076D550

	SePtr<SeInstanceTransformNode> m_pNode;                // +0x00 the cube
	SePtr<TriggerPhantomInstanceNode> m_pTrigger;          // +0x08 its trigger volume
	SlSimdMath::SlMatrix4 m_transform;                        // +0x10
	union
	{
		struct
		{
			unsigned char m_active;                             // +0x50 has a trigger
			unsigned char m_shown;                              // +0x51
		};
		unsigned short m_flags;                                 // +0x50 both of them
	};
	unsigned char m_pad52[2];
	float m_shownTime;                                          // +0x54
	unsigned char m_pad58[8];
};

struct CheckpointChallengePlayer
{
	int m_score;                                                // +0x00
	int m_unknown4;                                           // +0x04
	int m_unknown8;                                           // +0x08
	unsigned char m_padC[4];
	int m_unknown10;                                          // +0x10
	unsigned char m_pad14[4];
	unsigned char m_done;                                       // +0x18 answered everything
	unsigned char m_pad19[3];
};
