#pragma once
#include "SeCore/Common/SeApp.h"

class SeMessageBase;
class SlThreadCreationParams;

class RaceApp : public SeApp
{
public:
    virtual ~RaceApp(); // 0x00404180
    virtual void OnDelete() override; // 0x00404300
    virtual void OnUpdate() override; // 0x00404310
    virtual void OnMessage(SeMessageBase*) override; // 0x004042B0
    virtual void PreExecute() override; // 0x004041C0
    virtual int OpenApplication() override; // 0x004041D0
    virtual int CloseApplication() override; // 0x004042E0
    virtual int OpenApplication_Platform(); // 0x00417900
    virtual int CloseApplication_Platform() { return 1; } // 0x0052CCC0
    virtual void OnMessage_Platform(SeMessageBase*); // 0x0068CB30
    virtual void OnUpdate_Platform(); // 0x0075B850
    virtual void OnDelete_Platform(); // 0x0075B850

    RaceApp();
    static void ThreadTweakFunc(SlThreadCreationParams &params, const char *name);
};
