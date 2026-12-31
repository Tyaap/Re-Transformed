#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "Libraries/Race/Source/ServiceBase.h"
#include "SlPhysics/Common/SlCollisionListener.h"

class Racer;
class SlXMLAttribute;
class WeaponPodInstanceNode;
class WeaponPodMagnetSetup;
namespace SlSimdMath { class SlVector4; }

class PickupMagnet : public ServiceBase, public SlCollisionListener
{
public:
	// m_state: looking for a pod, pulling the chosen one, done (until m_resetTime has passed). Guessed: the names.
	enum
	{
		kState_Search = 0,
		kState_Attract = 1,
		kState_Done = 2
	};

	virtual ~PickupMagnet(); // 0x006E6860
	virtual void InitialiseService(); // 0x006E7490
	virtual void SetServiceObject(void* racer); // 0x006E5E10
	virtual void UpdateServicePostIntegrate(float dt); // 0x006E6920
	virtual int IsEnabled(Racer* racer); // 0x006E5E30
	virtual int IsPodAttractable(const WeaponPodInstanceNode& pod, const Racer&); // 0x006E5E70

	virtual void OnAddResult(const SlCollisionResultInfo& info);  // 0x006E63B0
	virtual void OnAddPoint(SlCollisionPoint* point);  // 0x006E6440

	void SetDone();  // 0x006E5E20
	void Reset();  // 0x006E5F60
	void UpdateLateralAttraction(float);  // 0x006E6100
	void UpdateLongitudinalAttraction(float);  // 0x006E6250
	PickupMagnet(const void* setup);  // 0x006E67C0
	static void SerialiseSetup(SlXMLAttribute* parent, unsigned int mode);  // 0x006E7460

	SlSimdMath::SlVector4 m_contactPosition; // +0x20
	SlSimdMath::SlMatrix4 m_podMatrix; // +0x30
	SlSimdMath::SlVector4 m_target; // +0x70
	SlSimdMath::SlVector4 m_offset; // +0x80
	SlSimdMath::SlVector4 m_podPosition; // +0x90
	SlSimdMath::SlMatrix4 m_frame; // +0xA0
	Racer* m_pRacer; // +0xE0
	int m_hasPhantom; // +0xE4
	const WeaponPodMagnetSetup* m_pSetup; // +0xE8
	int m_state; // +0xEC
	SlCollShapeBox* m_pShape; // +0xF0
	SlCollisionPhantom m_phantom; // +0x100
	float m_contactTimer; // +0x260
	WeaponPodInstanceNode* m_candidates[8]; // +0x264
	unsigned int m_numCandidates; // +0x284
	WeaponPodInstanceNode* m_pPod; // +0x288
	float m_attractTime; // +0x28C
	float m_doneTime; // +0x290
	float m_halfWidth; // +0x294
	float m_lateral; // +0x298
	float m_longitudinal; // +0x29C
};

#include "SeCore/Common/SeCallback.h"
#include "WeaponPodMagnetSetup.h"

class WeaponPodMagnet : public PickupMagnet
{
public:
	virtual ~WeaponPodMagnet() {} // 0x007F9130
	virtual int IsPodAttractable(const WeaponPodInstanceNode&, const Racer&) override; // 0x006E64A0

	WeaponPodMagnet()  // 0x007F9110
		: PickupMagnet(&g_WeaponPodMagnetSetup_WeaponPods)
	{
	}
};
