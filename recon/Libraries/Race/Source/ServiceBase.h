#pragma once
#include "MessageReceiver.h"

class Message;

class ServiceBase : public MessageReceiver
{
public:
	virtual void OnMsg(Message* message) {}
	virtual void InitialiseService() {}
	virtual void SetServiceObject(void* object) {}
	virtual void PreUpdateService(float dt) {}
	virtual void UpdateService(float dt) {}
	virtual void PostUpdateService(float dt) {}
	virtual void UpdateServicePreIntegrate(float dt) {}
	virtual void UpdateServicePostIntegrate(float dt) {}
	virtual void SynchronisedUpdateService() {}
	virtual void Render() {}
	virtual void OnGameStop() {}
	// Not in the original: a physics step, for the services of the physics group (SeTickRate; Racer_StepServices runs
	// it for the active services while physics runs at a fast rate, before the step). A service that takes it does at
	// its steps what its UpdateService did, and its next UpdateService only what the display and the sounds take.
	virtual void StepService(float dt) {}
};
