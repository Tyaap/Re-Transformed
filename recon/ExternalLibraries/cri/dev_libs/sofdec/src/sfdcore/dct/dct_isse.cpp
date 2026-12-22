// CRI DCT: the ISSE inverse transform. The original's is MMX (AP-922), which x64 compilers do not have, and gives
// the same pels as the SSE2 one, which the decoder picks on every processor with SSE2.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"

extern "C"
{
	// nothing to set up in this version
	void DCT_IsseInit()
	{
	}

	void mpvidct_TransformXmm(const short* coefficients, short* out, int hasAc)
	{
		mpvidct_TransformSse2(coefficients, out, hasAc);
	}
}  // extern "C"
