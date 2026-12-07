class SlBody;
namespace SlSimdMath { class SlVector4; }

// what the vehicle response hands ChooseBest / Process / PostSolve (the car builds it in OnPostSolve)
class Input
{
public:
	SlBody* m_pBody;                      // +0x00
	SlSimdMath::SlVector4 m_up;           // +0x10 the track up vector
	float m_scrapeTime;                     // +0x20 against the wall parameters' scrape times (the response's +0x4)
	float m_clearance;                      // +0x24 how far the body may sit in front of a wall behind the chosen one
	float m_steerAngle;                     // +0x28 the steering angle
	float m_holdBack;                       // +0x2C how much of the response is held back (the brake)
	float m_stickSide;                      // +0x30 the sideways stick
	float m_throttle;                       // +0x34
	float m_stickUp;                        // +0x38 the up/down stick
};
