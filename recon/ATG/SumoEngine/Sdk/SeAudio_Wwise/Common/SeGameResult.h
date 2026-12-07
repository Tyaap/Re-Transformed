#pragma once
// Hand-written. What SeNodeBase::OnGameStart / OnGameStop return: a class type, not a plain unsigned
// int (the caller passes the address of a word, the callee fills it and returns that address).
// Known: the name SeOnGameResult and Wait = 2 (the event node's debug string "returning
// SeOnGameResult::Wait" where it stores 2); one 32-bit word of flags: SeApp's GameStop loop calls
// again on Wait and reports a failure for 1 and 3; GameManager::OnGameStop adds Wait when it quit a
// running race. Guessed: Ok, Fail, m_flags. Assumed: the empty destructor.
// No constructor: `SeOnGameResult()` is not zeroed for a class with a user destructor, so a
// result is always declared and its flags set (`result.m_flags = 0;`) before it is returned.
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
