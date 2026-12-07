#pragma once
#include "ATG/SumoLibraries/Sdk/SlDecompress/Common/SlDecompBatchClasses.h"
#include "SlCore/PcDx9/SlThreadGateBank_Platform.h"

class SlThread_Platform;

class SlDecompress
{
public:
    static SlThreadGateBank_Platform ms_ThreadGates;  // 0x00EBEE68
    static int ms_nInitialised;  // 0x00E9A460
    static SlDecompBatch_Base *ms_pFirstBatch;  // 0x00E9A450
    static SlDecompBatch_Base *ms_pLastBatch;  // 0x00E9A454
    static unsigned int ms_uiWakeyMask;  // 0x00E9A458
    static SlMutex ms_BatchMutex;  // 0x00EBEE70
    static SlThread_Platform ms_Threads[2];  // 0x00EBEE38
    static void WakeSleepingThreads(SlDecompBatch_Base* batch) { ms_ThreadGates.SignalMask(static_cast<unsigned int>(InterlockedExchange(&batch->m_wakeMask, 0))); }  // callers hold ms_BatchMutex; in line at every PC site (no PC copy)
    static void AddBatch(SlDecompBatch_Base*);  // 0x00418C90
    static void CancelBatch(SlDecompBatch_Base*);  // 0x00418D00
};
