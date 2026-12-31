#pragma once
#include "RacerNetInputChannel.h"
#include "ServiceBase.h"

class NetworkMethodBase;
class Racer;
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMatchPeer; }
namespace SumoNet { class NetOutPacket; }

class RacerNetworkService : public ServiceBase
{
public:
	// Guessed: the names. The quantised controls (m_inputs indices); Racer::UpdateNetworkControls reads them.
	enum
	{
		kControl_Accel = 0,
		kControl_Brake = 1,
		kControl_Steer = 2,
		kControl_Pitch = 3,
		kControl_Drift = 4,
		kControl_Reverse = 5,
		kControl_HandBrake = 6,
		kControl_Clutch = 7,
		kControl_StickX = 8,
		kControl_StickY = 9
	};

	virtual ~RacerNetworkService(); // 0x007D2FD0
	virtual void InitialiseService(); // 0x007D2A30
	virtual void SetServiceObject(void* racer); // 0x007D2A60
	virtual void UpdateServicePostIntegrate(float dt); // 0x007D3060
	virtual void InitNetworkMethod(); // 0x007D2A80
	virtual unsigned int GetUIntTime(); // 0x004DDBA0
	virtual float GetFloatTime(); // 0x007D2EB0
	virtual bool PacketReady(); // 0x007D2ED0

	void WritePacket(SumoNet::NetOutPacket& packet);  // 0x007D2BF0
	void ReadPacket(SumoNet::NetInPacket& packet, SumoNet::NetMatchPeer* peer, bool replay);  // 0x007D2D50
	int IsValidData();  // 0x007D2E80
	RacerNetworkService();  // 0x007D2EE0
	void UpdateControls();  // 0x007D3270

	NetworkMethodBase* m_pMethod; // +0x14
	float m_noPacketTime; // +0x18
	Racer* m_pRacer; // +0x1C
	unsigned int m_time; // +0x20
	unsigned int m_physicsFrame; // +0x24
	unsigned int m_lastPacketTime; // +0x28
	int m_wrongModeFrames; // +0x2C
	int m_remoteDriveMode; // +0x30
	RacerNetInputChannel m_inputs[10]; // +0x34
	int m_gear; // +0xD4
};
