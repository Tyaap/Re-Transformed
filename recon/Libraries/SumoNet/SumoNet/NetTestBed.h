#pragma once

namespace SumoNet {
class NetTestBed
{
public:
    enum StateType { StateType_Idle = 0, StateType_ReliableTestStartup = 1, StateType_ReliableTest = 2, StateType_Done = 4 };  // the values: NetManager::Update's dispatch (1 / 2 by the Update functions' names, 4 nothing); Idle, Done guessed
    void UpdateReliableTestStartup();  // 0x00484AD0
    static void UpdateReliableTest();  // 0x00484D40

    StateType m_state; // +0x0
};
}
