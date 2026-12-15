#pragma once
#include "SeCore/Common/SePtr.h"
#include "kRumbleType.h"
#include "ServiceBase.h"

class Message;
class Racer;
class SeAudio_Wwise_ParamControl_InstanceNode;

class MotionFXRumble : public ServiceBase
{
public:
	virtual ~MotionFXRumble(); // 0x007AF980
	virtual void OnMsg(Message*) override; // 0x007AF930
	virtual void InitialiseService(); // 0x0075B850
	virtual void SetServiceObject(void* value) { m_pRacer = static_cast<Racer*>(value); } // 0x00609E60
	virtual void UpdateService(float); // 0x0068CB30
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): updates nothing (an empty
	// update)
	virtual unsigned int UpdatesEveryTick() const { return 1; }

	void Setup();  // 0x007AF7C0
	void StopParamControl();  // 0x007AF5A0

	static int GetEventId(int, int);  // 0x007AF550
	void PostRumbleEvent(kRumbleType, int);  // 0x007AF560
	MotionFXRumble();  // 0x007AF5B0
	void SetEnabled(unsigned int);  // 0x007AF620

	int m_enabled; // +0x14
	Racer* m_pRacer; // +0x18
	SePtr<SeAudio_Wwise_ParamControl_InstanceNode> m_control; // +0x1C
};
