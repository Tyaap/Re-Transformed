#pragma once
// Hand-written: the user data written with a leaderboard record (SumoNet::NetBoards::UserData, 0x28 bytes, copied
// whole). What each word holds is up to the board: the race boards keep the finishing place + 1 and the grand prix
// number, the matchmaking boards the races played, won and finished in the top three in words 2 to 4.
namespace SumoNet
{
	namespace NetBoards
	{
		class UserData
		{
		public:
			unsigned int m_values[10];                                      // +0x00
		};
	}
}
