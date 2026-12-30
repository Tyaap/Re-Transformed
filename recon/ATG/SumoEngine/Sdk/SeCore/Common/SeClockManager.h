#pragma once
#include "SeClockManagerTypes.h"
#include "Se_TDataArray.h"
#include "SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeClockManager : public SeManagerBase
{
public:
	virtual ~SeClockManager(); // 0x0050C070
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0050BC40
	virtual int OnReset() override; // 0x0050BDC0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x0050BF50
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0050BF50
	virtual SeManagerBase* GetManager() const; // 0x0050BF60
	virtual int GetManagerListVisible(); // 0x0050BF80
	virtual unsigned int GetMetaFileSerialise() const; // 0x0050BF90
	virtual void SetMetaFileSerialise(unsigned int); // 0x0050BFA0
	virtual int OnOpen() override; // 0x0050BC50
	virtual void OnClose() override; // 0x0050BD60
	virtual void OnSynchronisedUpdateClock(); // 0x0050C0B0
	virtual void SyncTimeStep() {} // 0x0075B850
	virtual void ResetFrameLength(); // 0x0050BFB0
	// Guessed: the name. The mode it replaces is kept as the previous one
	void SetStepMode(int mode)
	{
		if (m_prevStepMode != m_stepMode)
		{
			m_prevStepMode = m_stepMode;
		}
		m_stepMode = mode;
	}

	static SeClockManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A36C
	static SE_RTTI m_SE_RTTI;  // 0x00EB6570

	void Pause();  // 0x0050BB20
	void Resume();  // 0x0050BB40
	SeClockManager();  // 0x0050BE10
	int IsFrameStepping() const;  // 0x00653260

	SePerformanceTimer m_timer; // +0xD0
	unsigned int m_unknownF0; // +0xF0
	unsigned int m_updateTicks; // +0xF4
	unsigned int m_historySize; // +0xF8
	unsigned int m_historyIndex; // +0xFC
	Se_TDataArray<float> m_history; // +0x100
	char m_unknown118[0x8];
	unsigned int m_fixedTimeStepDebugMode; // +0x120  Guessed: the name.
	unsigned int m_savedNoSync; // +0x124  Guessed: the name.
	float m_savedMaxFrameTime; // +0x128  Guessed: the name.
	unsigned int m_savedHistorySize; // +0x12C  Guessed: the name.
	float m_measuredFrameTime; // +0x130
	float m_frameTime; // +0x134
	float m_time; // +0x138
	float m_invFrameTime; // +0x13C
	float m_realFrameTime; // +0x140
	float m_minFrameTime; // +0x144
	SeClockTime m_clock; // +0x148
	int m_stepMode; // +0x150
	int m_prevStepMode; // +0x154
	unsigned int m_stepModeChanged; // +0x158
	float m_timeScale; // +0x15C
	float m_maxFrameTime; // +0x160
	unsigned int m_noSync; // +0x164
	unsigned int m_paused; // +0x168
	unsigned int m_running; // +0x16C
	float m_lockCarry; // +0x170
	unsigned int m_lock60th; // +0x174
	unsigned int m_frameSteps; // +0x178
	int m_stepRequested; // +0x17C
};

// Not from the original game: the whole update at the tick rate (SeTickRate.h). The clock steps once a
// 60 Hz tick, at its first tick (SeApp::RunTickGroupFrame), as the original's did once an update. While a tick runs, its
// frame fields (m_frameTime, m_time, m_invFrameTime, m_realFrameTime, m_measuredFrameTime, m_frameSteps) are the
// tick's share of that; between ticks they are the 60 Hz tick's own.
// the step just computed is the 60 Hz tick's
void SeClockManager_SaveBaseTick();
// the share of the tick about to run, which runs steps physics steps
void SeClockManager_ShowTick(unsigned int steps);
// back to the 60 Hz tick's, once the tick has run
void SeClockManager_ShowBaseTick();

// the 60 Hz tick's frame time (the clock's outside the tick loop)
float SeClockManager_BaseFrameTime();
// a tick's even share of it, for clocks that only show (in slow motion a tick's own frame time is uneven: its
// whole steps)
float SeClockManager_EvenFrameTime();
