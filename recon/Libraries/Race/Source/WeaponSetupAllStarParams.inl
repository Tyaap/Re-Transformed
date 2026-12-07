// Included inside class WeaponSetup_AllStar: the nested parameter block has to be complete for the
// by-value member. Names from the XML keys in Serialise.
class AllStarSetupParams
{
public:
	AllStarSetupParams();                                                   // 0x007F1800
	void Serialise(SlXMLAttribute* parent, unsigned int flags);

	AllStarGenericFxSetupParams m_launcherFx;     // +0x00
	AllStarGenericFxSetupParams m_objectFx;       // +0x10
	WeaponHitResult m_weaponHit;                  // +0x20
	WeaponHitResult m_hit28;                      // +0x28 set (3, 3) by the constructor, nothing else
	WeaponHitResult m_explosionHit;               // +0x30
	VapourTrailParams m_trail;                    // +0x40 (16-aligned: +0x38 is padding)
	unsigned int m_hideDriverOnLaunch;              // +0x90
};
