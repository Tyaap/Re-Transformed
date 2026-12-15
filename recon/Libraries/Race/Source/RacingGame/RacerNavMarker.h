#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlColour.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Racer;
class SeInstanceNode;
namespace SlSimdMath { class SlVector4; }

class RacerNavMarker : public ServiceBase
{
public:
	virtual ~RacerNavMarker(); // 0x007C5D90
	virtual void InitialiseService(); // 0x0075B850
	virtual void SetServiceObject(void*); // 0x005028B0
	virtual void UpdateService(float); // 0x0068CB30
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): updates nothing (an empty
	// update)
	virtual unsigned int UpdatesEveryTick() const { return 1; }
	virtual void UpdateServicePostIntegrate(float); // 0x007C5770

	void Reset();  // 0x007C5700
	unsigned int IsEnabled(unsigned int);  // 0x007C5730
	void SetTargetPosn(const SlSimdMath::SlVector4&, unsigned int);  // 0x007C5750
	void SetTargetRacerID(int);  // 0x007C58C0
	RacerNavMarker();  // 0x007C59F0
	int CreateObject(unsigned int);  // 0x007C5BF0
	void Enable(unsigned int, unsigned int, unsigned int);  // 0x007C5E50
	void Disable(unsigned int);  // 0x007C5F20

	SePtr<SeInstanceNode> m_pArrow; // +0x14
	Racer* m_pRacer; // +0x1C
	SlSimdMath::SlVector4 m_targets[5]; // +0x20
	unsigned int m_distanceScaled[5]; // +0x70
	float m_scales[5]; // +0x84
	unsigned int m_edgeFade[5]; // +0x98
	unsigned int m_icons[5]; // +0xAC
	SlColour<0, 1, 2, 3> m_colours[5]; // +0xC0
	unsigned int m_clampToView[5]; // +0xD4
	unsigned int m_unknownE8; // +0xE8
	int m_racerIndex; // +0xEC
	unsigned int m_enabled[5]; // +0xF0
	unsigned int m_justEnabled[5]; // +0x104
	int m_created; // +0x118
};
