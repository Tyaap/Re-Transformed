#pragma once
// The boost effects of a racer: one set per drive mode, each with the drift boost particles and a
// slipstream; the speed lines are one node.
//
// Guessed: the member names other than the original's ones. No RTTI for this class in the PC build.
#include "GameEffectDriftBoostParticles.h"
#include "SeCore/Common/SePtr.h"

class Racer;
class SeDefinitionNodeSlipstream;
class SeInstanceEntityNode;
class SeInstanceNode;
class SeInstanceNodeSlipstream;
class VehicleModel;

class GameEffectBoost
{
public:
	// a drive mode's effects
	class Vehicle
	{
	public:
		Vehicle() : m_trailsOn(0)
		{
		}

		void EnableBoostTrails(unsigned int on)
		{
			m_trailsOn = on;
			if (on == 0)
			{
				m_particles.ResetEffect();
			}
		}

		void Update(float amount, Racer* racer, float dt);                                // 0x008812C0
		void InitBoostTrails(SeInstanceNode* node);                                       // 0x00881C30
		void InitSlipStream(VehicleModel* model, Racer* racer, const char* prefix);     // 0x00882640

		GameEffectDriftBoostParticles m_particles;                // +0x000
		SePtr<SeDefinitionNodeSlipstream> m_slipstreamDefinition;  // +0x450
		SePtr<SeInstanceNodeSlipstream> m_slipstream;          // +0x458
		unsigned int m_trailsOn;                                    // +0x460
	};

	GameEffectBoost();                                  // 0x00882D40
	~GameEffectBoost();                                 // 0x00881DD0

	void TriggerFail(float time);                       // 0x008811A0
	void EnableBoostTrails(unsigned int on);            // 0x00881210
	void Reset();                                       // 0x00881430
	void ToggleAirEffects(unsigned int on);             // 0x008814A0
	void ToggleLandEffects(unsigned int on);            // 0x008814C0
	void ToggleBoatEffects(unsigned int on);            // 0x008814E0
	void InitForViewport();                             // 0x00881800
	void FollowRacer();                                 // 0x00881B40
	void UpdateBoostSpeedLines();                       // 0x00881900
	void Destroy();                                     // 0x00881F10
	void UpdatePostIntegrate(float dt);                 // 0x00881FF0
	void Update(float dt);                              // 0x00882000
	void InitBoostSpeedLines();                         // 0x00882240
	void Init(Racer* racer);                          // 0x00882E00

	Racer* m_pRacer;                                  // +0x00
	int m_initialised;                                  // +0x04
	int m_boosting;                                     // +0x08
	float m_amount;                                     // +0x0C
	SePtr<SeInstanceEntityNode> m_speedLines;      // +0x10
	Vehicle m_car;                                      // +0x18
	Vehicle m_boat;                                     // +0x47C
	Vehicle m_plane;                                    // +0x8E0
};
