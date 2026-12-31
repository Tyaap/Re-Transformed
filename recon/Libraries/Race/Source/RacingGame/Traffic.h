#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlMaths/Common/SlMatrix4.h"

class SeAudio_Wwise_Event_InstanceNode;
class SeInstanceNode;
class SeInstanceSplineNode;
class TriggerPhantomInstanceNode;

class Traffic
{
public:
	// the kinds (m_kind); Guessed: the names, from the behaviour and the engine events
	enum Kind
	{
		kKind_Plain,
		kKind_Weaver,
		kKind_Blocker,
		kKind_Unused3,
		kKind_JSRBus,
		kKind_JSRSuv,
		kKind_JSRCar,
		kKind_Bus,
		kKind_Car,
		kKind_Suv,
		kKind_Taxi
	};

	void Destroy();  // 0x0075B850 (folded empty body; called by TrafficManagerInstanceNode::OnDelete)
	void PlayEngineAudio(unsigned int play);  // 0x0073BBA0
	float GetTrackDistEX(float distance);  // 0x0073BCF0
	void Explode(unsigned int withEffect);  // 0x0073BD70
	Traffic();  // 0x0073BEC0
	~Traffic();  // 0x0073C000
	void SpawnSpline(int model, float height, float speed, float along, SeInstanceSplineNode* spline, int outRun);  // 0x0073C0E0
	void SetActive(unsigned int active);  // 0x0073C740
	void UpdatePhantom(float dt);  // 0x0073C7C0
	void Traffic:: Init(unsigned int definitionHash, unsigned int visible);  // 0x0073CC00
	void UpdateSpline(float dt, unsigned int snapToGround);  // 0x0073CE80
	void ResetSplinePos();  // 0x0073D160
	void Spawn(int model, float height, float speed, float ahead, Traffic* follow, float rate, int wave);  // 0x0073D270
	void Update(float dt);  // 0x0073D810

	SePtr<TriggerPhantomInstanceNode> m_node; // +0x0
	SePtr<SeInstanceNode> m_model; // +0x8
	SeAudio_Wwise_Event_InstanceNode* m_pEngine; // +0x10
	NavRacingLineTracker m_tracker; // +0x20
	SlCollisionRay m_ray; // +0x1F0
	SlSimdMath::SlMatrix4 m_frame; // +0x440
	float m_height; // +0x480
	int m_active; // +0x484
	int m_lap; // +0x488
	unsigned int m_passedMask; // +0x48C
	unsigned int m_flaggedMask; // +0x490
	float m_speed; // +0x494
	float m_sway; // +0x498
	int m_kind; // +0x49C
	float m_rate; // +0x4A0
	Traffic* m_pLinked; // +0x4A4
	int m_wave; // +0x4A8
	int m_link; // +0x4AC
	int m_extra; // +0x4B0
	int m_justSpawned; // +0x4B4
	float m_explodeTimer; // +0x4B8
	float m_hornDelay; // +0x4BC
	unsigned int m_enginePlaying; // +0x4C0
	SeInstanceSplineNode* m_pSpline; // +0x4C4
	float m_scaleShown; // +0x4C8
	float m_scale; // +0x4CC
};
