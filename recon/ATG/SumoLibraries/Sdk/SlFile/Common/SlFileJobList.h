#pragma once
// Hand-written. A file handle's job list and the library's spare-job list and per-priority job
// queues: a std::list<SlAsyncFileJob *> (0xC bytes: sentinel node, element count, the empty
// allocator), guarded by SlFile::ms_ClassMutex.
// Guessed: the name (the console build declares the members as std::list<SlAsyncFileJob*>*).
#include "SlFile.h"
#include <list>

class SlAsyncFileJob;

class SlFileJobList : public std::list<SlAsyncFileJob*>
{
};
