#pragma once
class Racer;
class WeaponObject;
class WeaponLaunchProperties;

// Hand-written: one parameter of a scoring (SMS) message (Racer::HandleScoringMessage and ScoringMoveService::HandleMessage take an
// array of them and a count): a word read as an integer, a float or a pointer by the message. The constructors are inline stores of
// the word. Guessed: the names.
namespace SMS
{
	class MsgParam
	{
	public:
		MsgParam()
		{
			m_int = 0;
		}
		explicit MsgParam(int value)
		{
			m_int = value;
		}
		explicit MsgParam(unsigned int value)
		{
			m_uint = value;
		}
		explicit MsgParam(float value)
		{
			m_float = value;
		}
		explicit MsgParam(const void* value)
		{
			m_pData = value;
		}

		union
		{
			int m_int;              // +0x0
			unsigned int m_uint;    // +0x0
			float m_float;          // +0x0
			const char* m_string;   // +0x0 (sticker name)
			const void* m_pData;
			Racer* m_pRacer;
			const WeaponObject* m_pWeapon;
			const WeaponLaunchProperties* m_pLaunch;
		};
	};
}
