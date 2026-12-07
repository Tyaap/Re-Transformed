#pragma once
class Racer;
class RacerInfo;
namespace HUD
{
	class NameTagParams;
	class NavTagParams;
	class HomingBoltReticuleParams;
	class HomingReticulePosition;
	class HUDQueuedTextCallback;
	class WarningIndicatorParams;
}

// Hand-written: one parameter of a HUD message (HUD::HUDManager::HandleMessage takes an array of them and
// a count): a word read as an integer or a float by the message. Its default constructor clears the word;
// arrays of parameters are built with the vector constructor iterator (ResourceList::ResourceList uses it
// too). Guessed: the names.
namespace HUD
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
		explicit MsgParam(float value)
		{
			m_float = value;
		}
		explicit MsgParam(const char* value)
		{
			m_string = value;
		}
		explicit MsgParam(float* value)
		{
			m_pFloatResult = value;
		}
		explicit MsgParam(int* value)
		{
			m_pInt = value;
		}
		explicit MsgParam(Racer* value)
		{
			m_pRacer = value;
		}
		explicit MsgParam(RacerInfo* value)
		{
			m_pRacerInfo = value;
		}
		explicit MsgParam(const HUD::NameTagParams* value)
		{
			m_pNameTag = value;
		}
		explicit MsgParam(const HUD::NavTagParams* value)
		{
			m_pNavTags = value;
		}
		explicit MsgParam(HUD::HUDQueuedTextCallback* value)
		{
			m_pTextCallback = value;
		}

		union
		{
			int m_int;      // +0x0
			float m_float;  // +0x0
			const char* m_string;  // +0x0 (HUD overlay text message)
			int* m_pResult;                                     // an answer the receiver writes back
			float* m_pFloatResult;
			const void* m_pData;                                // a block only the receiving object reads
			int* m_pInt;                                        // a value the receiver writes back
			const HUD::NavTagParams* m_pNavTags;              // an array of nav tags
			Racer* m_pRacer;
			RacerInfo* m_pRacerInfo;
			const HUD::NameTagParams* m_pNameTag;
			const HUD::HomingBoltReticuleParams* m_pHomingBolt;
			const HUD::HomingReticulePosition* m_pReticulePosition;
			HUD::HUDQueuedTextCallback* m_pTextCallback;
			const HUD::WarningIndicatorParams* m_pMarkers;    // an array of incoming markers
		};
	};
}
