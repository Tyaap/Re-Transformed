#pragma once
#include "StateID.h"

class Message;
class StateMachine;

class StateBase
{
public:
    virtual ~StateBase() {} // 0x00705110
    virtual void OnMsg(Message*); // 0x0068CB30
    virtual void OnLoadResources() {} // 0x0075B850
    virtual void OnEnter(); // 0x0075B850
    virtual void OnUpdate(); // 0x0075B850
    virtual void OnSynchronisedUpdate() {} // 0x0075B850
    virtual void OnRender(); // 0x0075B850
    virtual void OnExit(); // 0x0075B850
    virtual void OnReturn() {} // 0x0075B850
    virtual void OnGosub() {} // 0x0075B850

    StateBase();  // 0x00704460 [callgraph3]
    static char * GetStateName(StateID);  // 0x00704480
    void * GetOwnerObject() const;  // 0x00704B70 [callgraph2]
    int ProcessMachineStateChanges();  // 0x00705530
    static void * Create(StateID, StateMachine*);  // 0x00705650 [vtable-ref]
    void Goto(StateID);  // 0x00706650

    StateID m_id; // +0x4
    StateBase * m_below; // +0x8
    StateMachine * m_machine; // +0xC
};
