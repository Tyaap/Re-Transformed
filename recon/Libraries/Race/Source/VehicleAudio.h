#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "GameManager.h"
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "VehicleAudioDefNodes.h"
#include "Libraries/Race/Source/RacingGame/CollisionThresholds.h"
#include "VehicleAudioParams.h"

class Racer;
class RacerCollisionListener;
class SeAudio_Wwise_ParamControl_InstanceNode;
class SeDefinitionNode;
class VehicleAudio_InstanceMap;

class VehicleAudioBase
{
public:
	virtual ~VehicleAudioBase(); // 0x00684D00
	virtual void UpdateEngine(float) = 0;
	virtual void UpdateEngineParams(float first, float second, float third); // 0x006851F0
	virtual void UpdateSurfaceContact(float) = 0;
	virtual float GetCollisionThreshold(CollisionThresholds) = 0;
	virtual void UpdateCollisions(float dt); // 0x00683F80
	virtual RacerCollisionListener* GetCollisionListener(); // 0x00683BD0
	virtual SeAudio_Wwise_ParamControl_InstanceNode* GetClosestContactPoint(unsigned int); // 0x00683ED0
	virtual void UpdateSuspension(float) = 0;
	virtual void ResetVars() = 0;

	SeAudio_Wwise_ParamControl_InstanceNode* GetInstance(VehicleAudioDefNodes node, int index);  // 0x00684B40
	void DestroyNodes();  // 0x00684510
	void ForceUpdateOfNodes();  // 0x00684FC0
	void Update(float dt);  // 0x006850E0
	unsigned int GetAudioMaterialSwitch(unsigned int surfaceType, int& material);  // 0x00683C00

	unsigned int GetTransformSwitch(int from, int to);  // 0x00683B40
	unsigned int GetAudioMaterialGroup();  // 0x00683E20
	float GetTimeInAir();  // 0x00683E30
	unsigned int GetCollisionSwitch();  // 0x00683E60
	void AddParamMap(VehicleAudioParams param, const char* name);  // 0x00683EF0
	void SetParam(SeAudio_Wwise_ParamControl_InstanceNode* control, VehicleAudioParams param);  // 0x00683F20
	int GetNumInstances(VehicleAudioDefNodes node);  // 0x00683F60
	void CreateInstanceNodes(VehicleAudio_InstanceMap* map);  // 0x00684330
	VehicleAudioBase(Racer* racer, eVehicleTypes type);  // 0x006845B0
	void Transform(int from, int to);  // 0x00684810
	void EngineSwitch(bool on);  // 0x00684910
	void SetListenersMask(VehicleAudioDefNodes node, unsigned int listeners);  // 0x00684C00
	void Reset();  // 0x00684DB0
	void KillSwitch(unsigned int kill);  // 0x00684EB0
	void SetVolume(float volume);  // 0x00685010
	void Enable();  // 0x00685420
	void Disable();  // 0x00685440
	SePtr<SeDefinitionNode> GetDefinition(VehicleAudioDefNodes node);  // 0x0075E4B0

	Racer* m_pRacer; // +0x4
	SePtr<SeDefinitionNode> m_definitions[3]; // +0x8
	SlStringT<char> m_paramNames[14]; // +0x20
	float m_paramValues[14]; // +0x1E0
	union { unsigned int m_unknown218; bool m_wasOnWater; }; // +0x218
	unsigned short m_unknown21C; // +0x21C
	char m_enabled; // +0x21E
	eVehicleTypes m_vehicleType; // +0x220
	StateTimer m_collisionTimer; // +0x224
	char m_unknown230[0x4];
	float m_timeInAir; // +0x234
	int m_landed; // +0x238
	float m_volume; // +0x23C
	int m_stuntsSounded; // +0x240
	unsigned int m_lastTransforming; // +0x244
	static unsigned char ms_bUpdateWheels;  // 0x00B64E7C
	static unsigned char ms_bUpdateEngine;  // 0x00B64E7D
	static unsigned char ms_bUpdateCollision;  // 0x00B64E7E
	int m_flipSounded; // not in the original: the landing of the flip under way has sounded
};

class VehicleAudioGeneral_Tweaks
{
public:
	VehicleAudioGeneral_Tweaks();  // 0x00683B20

	float m_unknown0; // +0x0
	float m_unknown4; // +0x4
	float m_unknown8; // +0x8
};
