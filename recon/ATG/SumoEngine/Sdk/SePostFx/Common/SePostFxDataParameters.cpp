
#include "SlMemory/Common/SlMemory.h"
#include "SePostFx/Common/SePostFxDataParameters.h"

// the grading switch off, the multipliers and the blend at 1
ColourGradingParameters::ColourGradingParameters()
	: m_unknown0(0),
	m_redMultiply(1.0f),
	m_greenMultiply(1.0f),
	m_blueMultiply(1.0f),
	m_blend(1.0f)
{
}

// the tone mapping defaults: four switches (off, on, off, on), the rest exposure, white point and
// adaptation values
BloomWithToneMapParameters::BloomWithToneMapParameters()
{
	m_middleGray = 0.3f;
	m_unknown0 = 0;
	m_lightPrePassFilterCutoff = 0.09f;
	m_bloomEnabled = 1;
	m_bloomMultiplier = 1.5f;
	m_outputTexture = 0;
	m_blurPassCount = 1;
	m_pattanaikAdaptRate = 20.0f;
	m_lightPrePassOffset = 1.0f;
	m_blurKernelSigmaAmount = 1.0f;
	m_blueShiftScale = 3.5f;
	m_blueShiftOffset = 1.0f / 4.1f;
}
