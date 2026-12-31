#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlSimd.h"
#include "GameEffectDriftBoostParticles.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"
#include "eVehicleTypes.h"
#include "WeaponSurfaceTypes.h"

class GameEffectAnimation;
class GameEffectParticleSystem;
class Racer;
class WeaponLaunchProperties;
class WeaponObject;
class WeaponSetup_Blast;
namespace SlSimdMath { class SlVector4; }

class WeaponObject_Blast
{
public:
	virtual ~WeaponObject_Blast() {} // 0x006C4320
	virtual void CreateExplosionEffects(); // 0x007EC730
	virtual void UpdateExplosionEffects(const SlSimdMath::SlMatrix4& matrix, float); // 0x007EC740
	virtual void EndExplosionEffects(); // 0x007EB9D0

	// the names after the InitState_ functions (Boost, Explosion, Implosion), Finished guessed
	enum StateType
	{
		StateType_Boost = 0,
		StateType_Explosion = 1,
		StateType_Implosion = 2,
		StateType_Finished = 3
	};
	void ChangeParent(SePtr<SeInstanceTransformNode> parent, SePtr<SeInstanceTransformNode> child);
	void SetupForSurfaceType();

	void Destroy();  // 0x007EA8C0
	void GetAnimsForModel(unsigned int model, unsigned int* anims);  // 0x007EA900
	void UpdateAnimEffect(GameEffectAnimation* animation, WeaponObject*);  // 0x007EA990
	SlSimdMath::SlVector4 GetPosition();  // 0x007EA9F0
	float GetTimeRemaining();  // 0x007EAA10
	void SendDetonateRequest(unsigned int detonated);  // 0x007EAA20
	int GetDriverStatusAnim();  // 0x007EAA60
	float GetDriverStatusDuration();  // 0x007EAA70
	int GetModelForOwner();  // 0x007EAA80
	void InitState_Explosion();  // 0x007EAAD0
	void InitState_Implosion();  // 0x007EACF0
	void UpdatePFX(float height, float dt);  // 0x007EAE20
	GameEffectAnimation* CreateCountdownAnimEffect(WeaponObject* weapon);  // 0x007EB1E0
	float CalcHitRadiusMin();  // 0x007EB370
	float CalcHitRadiusMax();  // 0x007EB3A0
	float CalcHitStrengthMin();  // 0x007EB3D0
	float CalcHitStrengthMax();  // 0x007EB410
	int CheckDetonate();  // 0x007EB450
	void EndState_Boost();  // 0x007EB500
	int Update_Water(float);  // 0x007EB5F0
	int Update_Land(float);  // 0x007EB770
	int Update_Air(float);  // 0x007EB8D0
	void OnDetonateRequest(unsigned int explode);  // 0x007EB9A0
	WeaponObject_Blast();  // 0x007EBAC0
	void InitState_Boost();  // 0x007EBC80
	void UpdateState_Explosion(float dt);  // 0x007EBDD0
	void AddExplosionEffects(unsigned int imploded);  // 0x007EBF80
	SlSimdMath::SlMatrix4A GenerateLocatorOffset(eVehicleTypes vehicle);  // 0x007EC100
	void AddBoostEffects();  // 0x007EC820
	void CheckForParentChange();  // 0x007ECAC0
	int UpdateLocatorMatrix();  // 0x007ECBF0
	void ConfigureLocators(Racer* racer);  // 0x007ECD40
	void UpdateHotRodModel();  // 0x007ECE60
	void Init_Blast(WeaponLaunchProperties*);  // 0x007ED040
	void UpdateState_Boost(float dt);  // 0x007ED1F0
	void Update(float dt);  // 0x007ED6B0

	WeaponSetup_Blast* m_pSetup; // +0x10
	WeaponSurfaceTypes m_surface; // +0x14
	WeaponObject* m_pWeaponObject; // +0x18
	GameEffectParticleSystem* m_pExplosionSystem; // +0x1C
	unsigned int m_explosionOnLocator; // +0x20
	GameEffectParticleSystem* m_boostSystems[6]; // +0x24
	GameEffectParticleSystem* m_pOverheatSystem; // +0x3C
	StateType m_state; // +0x40
	float m_speed; // +0x44
	SlSimdMath::SlVector4 m_direction; // +0x50
	SlSimdMath::SlVector4 m_position; // +0x60
	int m_pickupsTaken; // +0x70
	SePtr<SeInstanceNode> m_locators[4]; // +0x74
	int m_stageDone[3]; // +0x94
	GameEffectDriftBoostParticles m_driftParticles; // +0xA0
	float m_boostTime; // +0x4F0
	int m_warningBeepPlayed; // +0x4F4
	SlSimdMath::SlMatrix4 m_locatorFrom; // +0x500
	SlSimdMath::SlMatrix4 m_locatorTo; // +0x540
	float m_explosionTime; // +0x580
	float m_implosionTime; // +0x584
	float m_duration; // +0x588
};
