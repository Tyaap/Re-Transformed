// The rankings writer (the original's SumoNet::NetBoardsRankingsWrite) keeps a table of teams, each a
// few words and its players. A player has its net id; the rankings build ten teams of one player each.
#include "SlMemory/Common/SlMemory.h"
#include "Player.h"

namespace SumoNet
{
	// a player row starts with no id (the rest is filled when the row is written)
	NetBoardsRankingsWrite::Player::Player()
	{
	}
}
