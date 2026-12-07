// CRI SVM: the error callback.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"

// The SVM error callback and its last message: a null message only calls back; any other is copied
// (255 characters at most) and also goes to the CRI error handler. SJERR_CallErr (sj_err.cpp) is a
// thunk of it.
extern "C"
{
	typedef void (*SvmErrorFn)(void* object, const char* message);

	SvmErrorFn g_svm_ErrorFunc;                                     // 0x00E98D18
	void* g_svm_ErrorObject;                                        // 0x00E98D1C
	char g_svm_ErrorMessage[0x100];                                 // 0x00EECC80
}

extern "C"
{
	void SVM_CallErr1(const char* message)
	{
		if (message == 0)
		{
			g_svm_ErrorFunc(g_svm_ErrorObject, 0);
			return;
		}
		criStr_CopyN(g_svm_ErrorMessage, 0x100, message, 0xFF);
		if (g_svm_ErrorFunc != 0)
		{
			g_svm_ErrorFunc(g_svm_ErrorObject, g_svm_ErrorMessage);
		}
		CRIERR_CallErr(g_svm_ErrorMessage);
	}
}  // extern "C"
