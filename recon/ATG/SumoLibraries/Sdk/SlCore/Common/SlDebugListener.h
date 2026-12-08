#pragma once
// A receiver of debug text: SlDebugListenerList::Notify calls Output for every line.
class SlDebugListener
{
public:
	virtual ~SlDebugListener() {}
	virtual void Output(unsigned int level, const char* prefix, const char* text, int channel) = 0;
};
