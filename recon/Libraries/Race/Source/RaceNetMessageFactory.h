#pragma once
#include "INetMessageFactory.h"

namespace SumoNet { class NetMessage; }

class RaceNetMessageFactory : public SumoNet::INetMessageFactory
{
public:
	// the race message types (Guessed: the enumerator names)
	enum EMessageType
	{
		kMessage_FillWater = 0,  // a plain SumoNet::NetMessage
		kMessage_LaunchWeapon = 1,
		kMessage_DestroyWeapon = 2,
		kMessage_ContinualFiring = 3,
		kMessage_EndContinualFiring = 4,
		kMessage_RacerEvent = 5,
		kMessage_HandleCollision = 6,
		kMessage_PhantomRacerCollision = 7,
		kMessage_RacerWeaponPodCollision = 8,
		kMessage_RaceModeEvent0 = 9,
		kMessage_RaceModeEvent1 = 10,
		kMessage_RaceModeEvent2 = 11,
		kMessage_RaceModeComplex = 12,
		kMessage_Score = 13,
		kMessage_NextWeapon = 14,
		kMessage_WeaponEffect = 15,
		kMessage_EnableAllStar = 16,
		kMessage_StartAllStar = 17,
		kMessage_StopAllStar = 18,
		kMessage_CancelAllStar = 19,
		kMessage_RacerFinished = 20,
		kMessage_RaceComplete = 21,
		kMessage_RespotRacer = 22,
		kMessage_EvadeWeapon = 23,
		kMessage_RacerChangeNavLine = 24,
		kMessage_WeaponChangeNavLine = 25,
		kMessage_WeaponChangeTarget = 26,
		kMessage_BeginWeaponPodAttract = 27,
		kMessage_EndWeaponPodAttract = 28,
		kMessage_PerformStunt = 29,
		kMessage_DetonateWeapon = 30,
		kMessage_CameoHitRacer = 31,
		kMessage_StartBoostLevel = 32,

		kMessageTypeCount = 33
	};

	virtual ~RaceNetMessageFactory(); // 0x0070F7C0
	virtual SumoNet::NetMessage* CreateMessage(unsigned char) override; // 0x0070F300
	virtual void DestroyMessage(SumoNet::NetMessage*) override; // 0x0070F630

	struct MessageSlot
	{
		void* m_pMemory;
		bool m_inUse;
		char _pad[3];
	};

	void ResetBuffers();  // 0x0070F2E0
	RaceNetMessageFactory();  // 0x0070F690

	MessageSlot m_slots[kMessageTypeCount]; // +0x4
};
