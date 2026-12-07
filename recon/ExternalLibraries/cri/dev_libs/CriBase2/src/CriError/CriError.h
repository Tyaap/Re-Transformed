#pragma once
// Hand-written: the error a CRI Movie call reports (0 = none; the easy player clears it on entry
// and writes -1 on failure). The member name is descriptive.

class CriError
{
public:
	int m_code;
};
