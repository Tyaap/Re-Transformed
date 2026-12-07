#pragma once
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvEasy/CriMvSystemTimerInterface.h"

// No vtable of its own survives in the image (abstract or fully inlined);
// its virtual slot count is unknown.
class CriSmpMvSystemTimer : public CriMvSystemTimerInterface
{
};
