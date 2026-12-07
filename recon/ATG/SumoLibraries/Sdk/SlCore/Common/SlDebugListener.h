#pragma once
// A receiver of debug text (SlDebugListenerList::Notify calls it for every line). No listener class is
// registered, so only the call the list uses is known; the first virtual is taken to be
// the virtual destructor. Written by hand.
class SlDebugListener
{
public:
	virtual ~SlDebugListener() {}
	virtual void Output(unsigned int level, const char* prefix, const char* text, int channel) = 0;
};
