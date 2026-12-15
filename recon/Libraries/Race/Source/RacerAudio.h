#pragma once
#include "VehicleAudioDefNodes.h"
#include "ServiceBase.h"
#include "SeCore/Common/SePtr.h"

class Racer;
class VehicleAudioBase;
class SeInstanceTransformNode;
class VehicleAudio_InstanceMap;

class RacerAudio : public ServiceBase
{
public:
	virtual ~RacerAudio(); // 0x0075E2C0
	virtual void InitialiseService(); // 0x0075EAC0
	virtual void SetServiceObject(void*); // 0x00609E50
	virtual void UpdateService(float); // 0x0075E470
	// not in the original: needs a slower tick (60 Hz: UpdateService holds itself): Wwise mixes in audio frames of 1024
	// samples (about 21 ms at 48 kHz), so parameters sent faster than 60 Hz are not heard, and the engine sound
	// simulation steps in whole milliseconds per call

	void KillSwitch(unsigned int);  // 0x0075E0C0
	void SetVolume(float);  // 0x0075E120
	void DoRespot();  // 0x0075E150
	void ResetDriverMode();  // 0x0075E1A0
	void PlayAudioOnRacerEngine(const char*);  // 0x0075E1B0
	void SetListenersMask(VehicleAudioDefNodes, unsigned int);  // 0x0075E210
	RacerAudio();  // 0x0075E240
	void UpdateAudio(float);  // 0x0075E300
	void CreateAudioNodes();  // 0x0075E4E0
	void PopulateAudioNodes();  // 0x0075E710
	void AddEntityIfValid(VehicleAudio_InstanceMap*, SePtr<SeInstanceTransformNode>);

	Racer* m_pRacer; // +0x14
	VehicleAudioBase* m_pVehicles[4]; // +0x18
	int m_state; // +0x28
	unsigned int m_noNameHash; // +0x2C
	unsigned char m_disabled; // +0x30
	int m_created; // +0x34
	int m_podiumMode; // +0x38
	int m_muted; // +0x3C
};
