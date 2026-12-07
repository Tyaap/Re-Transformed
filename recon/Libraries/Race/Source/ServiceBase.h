#pragma once
#include "MessageReceiver.h"

class Message;

// No vtable of its own (abstract); its virtual function count is unknown.
class ServiceBase : public MessageReceiver
{
public:
    virtual void OnMsg(Message *message) {}
    virtual void InitialiseService() {}
    virtual void SetServiceObject(void *object) {}
    virtual void PreUpdateService(float dt) {}
    virtual void UpdateService(float dt) {}
    virtual void PostUpdateService(float dt) {}
    virtual void UpdateServicePreIntegrate(float dt) {}
    virtual void UpdateServicePostIntegrate(float dt) {}
    virtual void SynchronisedUpdateService() {}
    virtual void Render() {}
    virtual void OnGameStop() {}
};
