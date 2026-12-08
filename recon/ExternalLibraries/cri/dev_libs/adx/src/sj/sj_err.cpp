// CRI SJ: the stream joint errors.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"

extern "C"
{
	void SVM_CallErr1(const char* message);
}

extern "C"
{
	// passes the message on to the SVM error callback
	void SJERR_CallErr(const char* message)
	{
		SVM_CallErr1(message);
	}
}  // extern "C"
