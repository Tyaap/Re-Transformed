#pragma once
#include "GameEffectParticleSystem.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Racer;
class SeInstanceNode;
class SeInstanceTransformNode;

class RacerGhost : public ServiceBase
{
public:
	virtual ~RacerGhost(); // 0x007BF950
	virtual void InitialiseService(); // 0x007BF1D0
	virtual void SetServiceObject(void*); // 0x007BEF10
	virtual void UpdateService(float); // 0x007BF480
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its height eases on dt and the
	// particle system it places steps at the display frames (SeParticleManager_Frame)
	virtual unsigned int UpdatesEveryTick() const { return 1; }

	void Disable();  // 0x007BEF20
	void UpdateLifeContainer();  // 0x007BEF90
	RacerGhost();  // 0x007BF000
	void UpdateTransform();  // 0x007BF570
	void Enable(unsigned int);  // 0x007BF870

	char m_unknown14[0xC];
	GameEffectParticleSystem m_ghostEffect; // +0x20
	GameEffectParticleSystem m_intoGhostEffect; // +0x100
	SePtr<SeInstanceNode> m_lifeNodes[3]; // +0x1E0
	SePtr<SeInstanceTransformNode> m_pModel; // +0x1F8
	Racer* m_pRacer; // +0x200
	unsigned char m_livesShown; // +0x204
	unsigned char m_enabled; // +0x205
	unsigned short m_pad206; // +0x206
	float m_trailLength; // +0x208
	float m_trailLengthBoat; // +0x20C
	float m_trailLengthPlane; // +0x210
	float m_height; // +0x214
	char m_unknown218[0x8]; // up to the class size 0x220
};
