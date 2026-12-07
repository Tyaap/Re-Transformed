#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }

// Hand-written: one ring of the ring race (Race_GameTypeRingRace::m_pRings, 0x60 bytes each): where it lies along the track,
// its matrix (facing back along the track; the position row is the point on the racing line) and whether it is a checkpoint (a
// "time gate": more time, a bigger radius). Guessed: the names.
struct RingRaceRing
{
	// not placed yet: no distance, the identity, not a checkpoint (SetupRings' new[])
	RingRaceRing()
	{
		m_trackDist = 0.0f;
		// the identity row by row: four literal rows here (only SetupRings), while SlMat::Identity() is used in its other
		// callers (SlCollShape::SlCollShape)
		m_matrix.row[0] = SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f);
		m_matrix.row[1] = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
		m_matrix.row[2] = SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f);
		m_matrix.row[3] = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f);
		m_checkpoint = 0;
	}

	float m_trackDist;                          // +0x00
	SlSimdMath::SlMatrix4 m_matrix;           // +0x10 (row 3, +0x40: the position)
	int m_checkpoint;                           // +0x50
	char m_unknown54[0xC];
};

// the mode's tuning (Race_GameTypeRingRace::m_Setup, 0x58 bytes), read from its setup worksheet column (PopulateSetup)
struct RingRaceSetup
{
	float m_ringRadius;                      // +0x00 "Ring_Radius"
	int m_ringCombo;                         // +0x04 "Ring_Combo"
	int m_initialTime;                       // +0x08 "Initial_Time"
	float m_missPenalty;                     // +0x0C "Miss_Penalty"
	float m_checkpointRadius;                // +0x10 "Checkpoint_Radius"
	float m_checkpointTimeAdd;               // +0x14 "Checkpoint_TimeAdd"
	int m_checkpointRings[16];               // +0x18 "Checkpoint_Rings_1" .. "Checkpoint_Rings_16"
};
