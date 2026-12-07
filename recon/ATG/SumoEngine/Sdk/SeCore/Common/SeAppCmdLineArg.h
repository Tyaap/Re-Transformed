#pragma once
// Hand-written. A command line argument of the application (the original's symbol
// Se_TDataArray<SeAppCmdLineArg>::Add): its name and the values given after it. SeApp keeps them in
// a Se_TDataArray<SeAppCmdLineArg> (SeApp::FindCommandLineArg looks one up by name, case ignored).
// Known (the constructor, the copy, the destructor, AddValue, the 0x40 byte stride of
// SeApp::FindCommandLineArg): the name, then the values (a Se_TDataArray<SlStringT<char>>). The last
// words are never touched. Member names other than the original's are descriptive. Not verified
// against the running game.
#include "SeCore/Common/Se_TDataArray.h"
#include "SlCore/Common/SlStringT.h"

class SeAppCmdLineArg
{
public:
	explicit SeAppCmdLineArg(const char* name);         // 0x00506BB0
	SeAppCmdLineArg(const SeAppCmdLineArg& other);      // 0x00506720
	~SeAppCmdLineArg();                                 // 0x00506560

	void AddValue(const char* value);                   // 0x00507110

	unsigned int GetValueCount() const
	{
		return m_values.GetSize();
	}

	const SlStringT<char>& GetValue(unsigned int index) const
	{
		return m_values[index];
	}

	SlStringT<char> m_name;                           // +0x00
	Se_TDataArray<SlStringT<char> > m_values;      // +0x20
	char m_unknown38[0x8];
};
