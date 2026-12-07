#pragma once
// Hand-written. How a race ended (RaceHandler::m_eGameResult, NetMessage_RaceComplete's
// result, sent as 0-4). RaceHandler::UpdateGameOverCheck sends Complete when every racer (or every human)
// has finished and TimeOut when the time limit runs out; OnNetMessage_RaceComplete runs
// PerformTimeOutAction for TimeOut; ForceRaceComplete sets Complete. 0 is a race still running.
// 2 and 4 are never sent.
// Known: the values 0, 1 and 3 and what sends them. Assumed: the names.
enum eGameResult
{
	eGameResult_None = 0,
	eGameResult_Complete = 1,
	eGameResult_TimeOut = 3,
};
