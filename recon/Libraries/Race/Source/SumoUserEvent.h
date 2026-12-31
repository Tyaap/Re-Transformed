#pragma once
// SumoUserCallbackData: what the platform passes to the user callbacks.
class SumoUser;

struct SumoUserCallbackData
{
	SumoUser* m_user;
	int m_kind;
};
