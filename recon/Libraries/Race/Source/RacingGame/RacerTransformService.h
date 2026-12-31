#pragma once
#include "TransformCommand.h"
#include "eVehicleTypes.h"
#include "eDriveMode.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Message;
class Racer;

// Guessed: the names (behaviour). The vehicle transform of a racer in m_state; Racer::GetTransformState returns it, 0 when
// the racer has no transform service.
enum RacerTransformState
{
	RacerTransformState_Idle = 1,
	RacerTransformState_Animating = 2,  // the transform animation plays
	RacerTransformState_Switching = 3,  // the vehicle swaps
};

class RacerTransformService : public ServiceBase
{
public:
	// a transform command's flags. Guessed: the names.
	enum
	{
		kCommand_SwitchModel = 2,
		kCommand_Complete = 4,
		kCommand_SwitchPhysics = 8
	};

	// RequestTransform's vehicle (the MSG_TRANSFORM_ message and respot request it sends). Guessed: the names.
	enum
	{
		kTransform_Car = 0,
		kTransform_Boat = 1,
		kTransform_Plane = 2
	};

	virtual ~RacerTransformService(); // 0x007C6270
	virtual void OnMsg(Message*) override; // 0x0068CB30
	virtual void InitialiseService(); // 0x0075B850
	virtual void SetServiceObject(void* object); // 0x007C6060
	virtual void UpdateService(float); // 0x0068CB30
	virtual void SynchronisedUpdateService(); // 0x0075B850

	void RequestTransform(int vehicle);

	void SwitchOverDriveMode(eDriveMode mode);  // 0x007C6100
	void FlushCommandQueue();  // 0x007C61D0
	RacerTransformService();  // 0x007C6220
	void SwitchOverPhysics(eVehicleTypes type);  // 0x007C62B0
	void DispatchTransformCommand(int flags, unsigned int vehicleType, unsigned int);  // 0x007C6D60
	void UpdateTransformCommandQueue();  // 0x007C6E20
	void AddTransformCommand(float delay, int flags, unsigned int vehicleType, unsigned int param);  // 0x007C6EE0
	void UpdateVehicleTransformation();  // 0x007C6FA0
	void ResetCurrentModel();  // 0x007C70D0
	void StartVehicleTransform(eDriveMode mode, unsigned int withEffect, unsigned int instant);  // 0x007C7110
	void AnimViewerSwitchVehicle(eVehicleTypes type);  // 0x007C7280

	eVehicleTypes m_model; // +0x14
	int m_current; // +0x18
	unsigned int m_targetVehicle; // +0x1C
	unsigned int m_previous; // +0x20
	unsigned int m_resetModel; // +0x24
	RacerTransformState m_state; // +0x28
	Racer* m_pRacer; // +0x2C
	int m_pendingReset; // +0x30
	float m_settleTime; // +0x34
	int m_completeReceived; // +0x38
	int m_completePending; // +0x3C
	int m_completeAtOnce; // +0x40
	TransformCommand* m_pQueueHead; // +0x44
	TransformCommand* m_pQueueTail; // +0x48
};
