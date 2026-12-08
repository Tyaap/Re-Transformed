#pragma once

namespace SumoNet
{
class NetTestBed
{
public:
	// Idle, Done guessed
	enum StateType
	{
		StateType_Idle = 0,
		StateType_ReliableTestStartup = 1,
		StateType_ReliableTest = 2,
		StateType_Done = 4
	};
	void UpdateReliableTestStartup();  // 0x00484AD0
	static void UpdateReliableTest();  // 0x00484D40

	StateType m_state; // +0x0
};
}
