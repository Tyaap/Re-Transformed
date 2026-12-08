#pragma once
// The error a CRI Movie call reports (0 = none; the easy player clears it on entry
// and writes -1 on failure).

class CriError
{
public:
	int m_code;
};
