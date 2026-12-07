#pragma once
// Hand-written (docs/Overrides.csv: hand). The scrolling news ticker of the PC front end
// (Libraries/Race, TickerMessage.cpp): a queue of messages, each a text (or a text hash), how long
// it holds, its colour and its scroll state. The head message scrolls in, holds, scrolls out and
// is popped; the "TICKER_TEXT" scene lives while there is a message.
//
// Known: the sizes (stTickerObject 0x34, MessageManager 0x388), the offsets, the class, function
// and constructor names (the original's symbols: stTickerObject(int), stTickerObject(const SlStringT<char>&,
// float, SlColour<0,1,2,3>), StaticQueue<Ticker::stTickerObject, 16u>, MessageManager() and
// ~MessageManager()). The text occupies 0x20 bytes, the two words after the string never copied
// (SlStringT<char>). Assumed: the member names. Not verified against the running game.
#include "SlCore/Common/SlColour.h"
#include "SlCore/Common/SlStringT.h"
#include "StaticQueue.h"

class MessageManager;

class CSizedStringGen;

namespace Ticker
{
	class stTickerObject
	{
	public:
		// the steps of a message on screen (m_state); Guessed: the names
		enum State
		{
			kState_Start,
			kState_ScrollOn,
			kState_Hold,
			kState_ScrollOff,
			kState_Done
		};

		// a message of a text hash (0: none; also the queue's empty item)
		stTickerObject(int hash = 0)
			: m_hash(hash), m_text(""), m_holdTime(5.0f), m_colour(0xFFFFFFFF), m_state(kState_Start), m_timer(0.0f)
		{
		}

		// a plain text message
		stTickerObject(const SlStringT<char>& text, float holdTime, SlColour<0, 1, 2, 3> colour)
			: m_hash(0xFFFFFFFF), m_text(text), m_holdTime(holdTime), m_colour(colour), m_state(kState_Start), m_timer(0.0f)
		{
		}

		void GetString(char* out);                      // 0x0070F800

		unsigned int m_hash;                            // +0x00 the text's hash (0 or -1: the text below)
		SlStringT<char> m_text;                     // +0x04
		float m_holdTime;                               // +0x24 seconds shown between scrolling on and off
		SlColour<0, 1, 2, 3> m_colour;                // +0x28
		int m_state;                                    // +0x2C State
		float m_timer;                                  // +0x30 seconds held
	};

	// StaticQueue<stTickerObject, 16> fills its items with the empty item's hash when it clears them
	inline int StaticQueueFill(const stTickerObject& empty)
	{
		return static_cast<int>(empty.m_hash);
	}

	class MessageManager
	{
	public:
		MessageManager();                               // 0x007100C0
		~MessageManager();                              // 0x0070F9B0
		void Clear();                                   // 0x0070F8B0
		unsigned int AddMessage(const SlStringT<char>& text, float holdTime, unsigned int colour);  // 0x0070FBE0
		void Update(float dt);                          // 0x0070FCB0

		StaticQueue<stTickerObject, 16> m_queue;      // +0x000
		CSizedStringGen* m_pGenerator;                // +0x384 the shown text
	};
}
