#pragma once
// SumoUserEvent (hand-written): what the platform passes to the user callbacks.
class SumoUser;

struct SumoUserEvent
{
	SumoUser* m_user;
	int m_kind;
};
