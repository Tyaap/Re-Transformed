#pragma once
// What SeNodeBase::OnGameStart / OnGameStop return: a class type, not a plain unsigned int (the caller passes the
// address of a word, the callee fills it and returns that address). Guessed: Ok, Fail, m_flags. Guessed: the empty destructor.
struct SeOnGameResult
{
	enum
	{
		Ok = 0,
		Fail = 1,
		Wait = 2
	};

	unsigned int m_flags;

	~SeOnGameResult() {}
};
