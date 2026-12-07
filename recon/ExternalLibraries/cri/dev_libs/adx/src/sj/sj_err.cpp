// CRI SJ: the stream joint errors.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"

extern "C"
{
	void SVM_CallErr1(const char* message);
}

extern "C"
{
	// a thunk of the SVM error callback (0x00912000 jumps to 0x00928640)
	void SJERR_CallErr(const char* message)
	{
		SVM_CallErr1(message);
	}
}  // extern "C"
