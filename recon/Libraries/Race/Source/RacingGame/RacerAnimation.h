#pragma once
#include "Libraries/Race/Source/RacerAnimParams.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Racer;
class RacerCollisionListener;
class WeaponEffect_1stPlaceAttack;
class WeaponEffect_Base;
class WeaponEffect_Blast;
class WeaponEffect_Explosion;
class WeaponEffect_Flippy;
class WeaponEffect_HomingMissile;
class WeaponEffect_IceCannon;
class WeaponEffect_SlowdownShunt;
class WeaponEffect_SpinOut;
class WeaponEffect_Squash;
class WeaponEffect_Stun;
class WeaponEffect_UFO;

class RacerAnimation : public ServiceBase
{
public:
	// m_reaction: the timed driver reaction (request bits 11..13), after the animation state each picks.
	// Guessed: the names.
	enum
	{
		kReaction_None = 0,
		kReaction_Dizzy = 1,
		kReaction_Electrocuted = 2,
		kReaction_Sleepy = 3,
		kReaction_Dancing = 4
	};

	virtual ~RacerAnimation(); // 0x008B5930
	virtual void InitialiseService(); // 0x008B52A0
	virtual void SetServiceObject(void*); // 0x008B5450
	virtual void UpdateService(float); // 0x0068CB30
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): updates nothing (an empty
	// update)
	virtual unsigned int UpdatesEveryTick() const { return 1; }
	virtual void SynchronisedUpdateService(); // 0x008B6300

	void UpdateAnimFlags_Collisions(RacerCollisionListener*);  // 0x008B5460
	void CheckWeaponEffects(WeaponEffect_Base*);  // 0x008B54F0
	void ProcessAnimationParams();  // 0x008B5560
	RacerAnimation();  // 0x008B58C0
	void UpdateAnimFlags_Explosions();  // 0x008B5970
	void UpdateAnimationParams();  // 0x008B5CA0

	char m_unknown14[0x4];
	RacerAnimParams m_params; // +0x18
	Racer* m_pRacer; // +0xB0
	WeaponEffect_IceCannon* m_pIceCannon; // +0xB4
	WeaponEffect_Base* m_pExtraEffect; // +0xB8
	WeaponEffect_HomingMissile* m_pHomingMissile; // +0xBC
	WeaponEffect_SpinOut* m_pSpinOut; // +0xC0
	WeaponEffect_Stun* m_pStun; // +0xC4
	WeaponEffect_Explosion* m_pExplosion; // +0xC8
	WeaponEffect_Blast* m_pBlast; // +0xCC
	WeaponEffect_1stPlaceAttack* m_p1stPlaceAttack; // +0xD0
	WeaponEffect_Base* m_pStatus2Effect; // +0xD4
	WeaponEffect_Flippy* m_pFlippy; // +0xD8
	WeaponEffect_Squash* m_pSquash; // +0xDC
	WeaponEffect_SlowdownShunt* m_pSlowdownShunt; // +0xE0
	WeaponEffect_UFO* m_pUfo; // +0xE4
	unsigned int m_poseRequest; // +0xE8
	float m_reactionTimer; // +0xEC
	unsigned int m_reaction; // +0xF0
	char m_unknownF4[0x4]; // up to the class size 0xF8
};
