#pragma once
#include "Animator.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SlMaths/Common/SlMatrix4.h"

class SeInstanceAnimatorNode;
class SeInstanceTransformNode;
class SeNodeBase;

class HeadTrackingProcNode
{
public:
	~HeadTrackingProcNode();
	void Init(SePtr<SeInstanceTransformNode>, SePtr<SeInstanceAnimatorNode> animator, const char* bone);
	void SetTarget(SlSimdMath::SlVector4& target);  // 0x0046A6D0
	void SetActive(bool active);  // 0x007611F0
	void SetNewTarget();  // 0x00761200
	bool IsTargetInRange(const SlSimdMath::SlVector4& target);  // 0x00761210
	unsigned char IsCapable();  // 0x00761880
	HeadTrackingProcNode();  // 0x007621B0

	SePtr<SeInstanceAnimatorNode> m_animatorNode; // +0x0
	int m_boneIndex; // +0x8
	SlSimdMath::SlVector4 m_target; // +0x10
	unsigned int m_hasTarget; // +0x20
	// the names of +0x24..+0x44 follow the matched symbols' code: BlendIn/BlendOut move m_blendWeight by
	// m_blendRate, ApplyBlend scales m_pitch and m_yaw by it, Update eases them toward the target angles at
	// m_pitchRate and m_yawRate
	float m_blendWeight; // +0x24
	float m_blendRate; // +0x28
	float m_pitchLimit; // +0x2C
	float m_unknown30; // +0x30
	float m_yawLimit; // +0x34
	float m_pitch; // +0x38
	float m_yaw; // +0x3C
	float m_pitchRate; // +0x40
	float m_yawRate; // +0x44
	char m_unknown48[0x38];
	SlSimdMath::SlVector4 m_headPosition; // +0x80
	char m_unknown90[0x40];
	SlSimdMath::SlMatrix4 m_localSpace; // +0xD0
	bool m_active; // +0x110
};

class DriverModelInfo
{
public:
	~DriverModelInfo();
	DriverModelInfo();  // 0x00762290
	void DestructorBody();  // 0x00762320

	SlStringT<char> m_modelName; // +0x0
	SlStringT<char> m_entityName; // +0x20
	SePtr<SeInstanceTransformNode> m_model; // +0x40
	Animator m_animator; // +0x48
	HeadTrackingProcNode m_headTracking; // +0x650
	SeNodeBase* m_pEntity; // +0x770
	const char* m_locatorName; // +0x774
};

namespace SlSimdMath { class SlVector4; }

#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "GenHashTable_AnimationHashes.h"

class DriverCreation;
class Racer;
class RacerInfo;
class SeFile;
class SeGraphNode;
class SeInstanceNode;

class Driver
{
public:
	virtual ~Driver(); // 0x007626D0

	void Update(float);  // 0x0068CB30
	void SynchronisedUpdate();  // 0x0075B850
	void OnUpdateNodeTransform();  // 0x0075B850
	void OnPreIntegrate(float);  // 0x0068CB30
	HeadTrackingProcNode* GetHeadTrackingProcNode();  // 0x00761140
	DriverModelInfo* GetDriverModelInfo();

	void SetAnimParams(void* params);  // 0x00761160
	void UpdateAnimations();  // 0x007611A0
	Animator* GetMyAnimator();  // 0x00761640
	SeInstanceNode* GetDriverModel();  // 0x00761670
	SeInstanceNode* GetAltDriverModel();  // 0x00761690
	void SetDefaultAnimation();  // 0x007616A0
	void RemoveFromWorld();  // 0x00761760
	void RequestAnimation(GenHashTable_AnimationHashes state);  // 0x00761810
	void Destroy();  // 0x007618A0
	void Enable(unsigned int models, unsigned int alternate);  // 0x00761AA0
	void Disable(unsigned int models, unsigned int alternate);  // 0x00761B60
	void AddToWorld(eVehicleTypes type, SeInstanceNode* entity, SeInstanceNode* parentNode);  // 0x00761C20
	void SwitchVehicle(eVehicleTypes type);  // 0x00762010
	void DestructorBody();  // 0x007623E0
	void InitHeadTracking(const char* bone);  // 0x007624B0
	void CreateDriverModel(eVehicleTypes type, SlStringT<char>& path, const char* scene, const char* model, const char* animations, RacerAnimParams* params);  // 0x00762710
	void Create(RacerAnimParams* params, SePtr<SeFile> file);  // 0x00762D30
	void LinkDriverAnimatorToVehicleAnimator(Animator* vehicleAnimator);  // 0x00762FE0
	Driver(DriverCreation& creation, RacerInfo* info);  // 0x00763050

	Racer* m_pRacer; // +0x10
	RacerInfo* m_pInfo; // +0x14
	unsigned int m_unknown18; // +0x18
	unsigned int m_unknown1C; // +0x1C
	SePtr<SeFile> m_pFile; // +0x20
	DriverModelInfo m_models[4]; // +0x30
	DriverModelInfo m_altModel; // +0x1E30
	SePtr<SeGraphNode> m_pExtraNode; // +0x25B0
	SlStringT<char> m_modelPath; // +0x25B8
	SlStringT<char> m_name; // +0x25D8
};

void SlMatrix4_PreRotateX(SlSimdMath::SlMatrix4* matrix, float angle);  // 0x00761310
void SlMatrix4_PreRotateY(SlSimdMath::SlMatrix4* matrix, float angle);  // 0x007614A0
