class SlXMLAttribute;

// Hand-written (docs/Overrides.csv: nested), pasted into WeaponPodMagnetSetup's body by the generator.
// WeaponPodMagnetSetup::VehicleParams (0x10 bytes): the magnet's cone for one drive mode.
class VehicleParams
{
public:
	void Serialise(SlXMLAttribute*, unsigned int, const char*);  // 0x006E5EA0

	unsigned int m_enabled;    // +0x0
	float m_coneAngle;         // +0x4
	float m_coneHeight;        // +0x8
	float m_coneOffset;        // +0xC
};
