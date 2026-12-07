class Racer;
class SeInstanceTransformNode;
class TriggerPhantomInstanceNode;
namespace SlSimdMath { class SlVector4; }

// Hand-written (docs/Overrides.csv: nested), pasted into Racer's body by the generator.
// Racer::DelayedTeleportSettings (Racer +0xD760): a teleport through a trigger phantom that waits
// for a fade out (state 1), moves the racer, then fades back in (state 2) before it ends (state 0).
// The original also has its constructor, destructor, SetRacer, Start and Stop; the PC build inlined them.
class DelayedTeleportSettings
{
public:
	void Update(float dt);  // 0x006BC310

	SlSimdMath::SlVector4 m_position;             // +0x00 where the racer is put
	SlSimdMath::SlVector4 m_side;                 // +0x10
	SlSimdMath::SlVector4 m_forward;              // +0x20
	TriggerPhantomInstanceNode* m_pEntry;         // +0x30
	SeInstanceTransformNode* m_pExit;             // +0x34
	float m_timer;                                  // +0x38 the time left in this state
	int m_state;                                    // +0x3C
	Racer* m_pRacer;                              // +0x40
	float m_fade;                                   // +0x44
};
