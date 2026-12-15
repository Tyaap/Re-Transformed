#pragma once
#include "SeCore/Common/SePtr.h"
#include "GameEffectBoat.h"
#include "Libraries/Race/Source/RacingGame/GameEffectBoost.h"
#include "ManagedParticleSystem.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SlCore/Common/SlColourf.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"
#include "ServiceBase.h"

class GameEffect;
class GameEffectAllStar;
class GameEffectTransform;
class Inventory;
namespace SlSimdMath { class SlVector4; }

class RacerEffects : public ServiceBase
{
public:
	virtual ~RacerEffects(); // 0x007610F0
	virtual void InitialiseService(); // 0x00761130
	virtual void SetServiceObject(void*); // 0x0075F760
	virtual void UpdateService(float); // 0x0075FEF0
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its effects' timers and blends
	// run on dt (the motion blur's per tick blend converted), the particle systems it places step at the display
	// frames (SeParticleManager_Frame); only the boat's water trail emits at the 60 Hz tick (GameEffectBoat::Update)
	virtual unsigned int UpdatesEveryTick() const { return 1; }
	virtual void UpdateServicePostIntegrate(float); // 0x0075F790

	void DisableAllStarEffects();

	void EnableLandEffects();  // 0x0075F7E0
	void DisableLandEffects();  // 0x0075F890
	void EnableWaterEffects();  // 0x0075F920
	void DisableWaterEffects();  // 0x0075F980
	void StartTransformEffect(eDriveMode, eDriveMode);  // 0x0075F9D0
	int GetMotionBlurParams(SlColourf<0, 1, 2, 3>*);  // 0x0075FA50
	void TriggerBoostFailEffect(float);  // 0x0075FA80
	void TriggerWaterSplashEffect(float, const SlSimdMath::SlVector4&);  // 0x0075FAA0
	void EnableBoostTrails(unsigned int);  // 0x0075FAE0
	void ResetBoosteffects();  // 0x0075FAF0
	void InitForViewport();  // 0x0075FB00
	void EnableAirEffects();  // 0x0075FB20
	void DisableAirEffects();  // 0x0075FC00
	void EffectsTransform(eDriveMode, eDriveMode);  // 0x0075FCC0
	void DoRespot();  // 0x0075FD20
	void UpdateEffects(float);  // 0x0075FD60
	void DestroyEffects();  // 0x0075FF10
	void AttachAircraftWake();  // 0x00760020
	RacerEffects();  // 0x00760110
	void InitEffects();  // 0x007603C0

	Racer* m_pRacer; // +0x14
	Inventory* m_pInventory; // +0x18
	unsigned char m_unknown1C; // +0x1C
	unsigned int m_initialised; // +0x20
	SlColourf<0, 1, 2, 3> m_blurColour; // +0x24
	int m_blurOn; // +0x34
	SePtr<SeDefinitionNodeVapourTrail> m_contrailDefinition; // +0x38
	SePtr<SeInstanceNodeVapourTrail> m_contrails[2]; // +0x40
	GameEffect* m_pAirDust; // +0x50
	GameEffect* m_pAirEngines[2]; // +0x54
	GameEffect* m_pStuntEffectA; // +0x5C
	GameEffect* m_pStuntEffectB; // +0x60
	SePtr<SeNodeBase> m_node64; // +0x64
	SePtr<SeGraphNode> m_graphNode6C; // +0x6C
	unsigned int m_unknown74; // +0x74
	SePtr<SeInstanceTransformNode> m_pAircraftWake; // +0x78
	float m_unknown80; // +0x80
	float m_unknown84; // +0x84
	char m_unknown88[0x18];
	SePtr<SeNodeBase> m_nodeA0; // +0xA0
	// +0xA8..+0xB4: the matched symbol CreateAircraftSplash makes the three systems (SplashFizz,
	// LargeSplash_02_Small, WaterSplashSmall) and sets m_aircraftSplashCreated. Guessed: the names.
	GameEffectParticleSystem* m_pSplashFizz; // +0xA8
	GameEffectParticleSystem* m_pLargeSplash; // +0xAC
	GameEffectParticleSystem* m_pWaterSplash; // +0xB0
	int m_aircraftSplashCreated; // +0xB4
	unsigned long m_playSplashes; // +0xB8
	unsigned long m_playWaterSurfaces; // +0xBC
	unsigned long m_stopWaterSurfaces; // +0xC0
	GameEffect* m_pLandEffectC4; // +0xC4
	GameEffect* m_pLandEffectC8; // +0xC8
	GameEffect* m_pLandEffectCC; // +0xCC
	ManagedParticleSystem m_particles[2]; // +0xD0
	GameEffect* m_pCollisionSparks; // +0x108
	GameEffect* m_pCollisionImpact; // +0x10C
	GameEffectBoost m_boost; // +0x110
	GameEffectBoat m_boat; // +0xE54
	GameEffectAllStar* m_pAllStar; // +0xF24
	GameEffectTransform* m_pTransform; // +0xF28
	char m_unknownF2C[0x4]; // up to the class size 0xF30
};
