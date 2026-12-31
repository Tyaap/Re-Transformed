#include "SlParticleContainer_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlParticleSystem.h"
#include "SlParticleContainer.h"
#include "SlParticleStyle.h"
#include "SlParticleUtils.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlInterlockedS32.h"
#include "SlParticleEmitter.h"
#include "SlParticleStyleTypes.h"
#include "SlParticle_Platform.h"
#include "SlParticle.h"
#include <math.h>
#include <windows.h>
#include <xmmintrin.h>
#include <string.h>

namespace
{
	typedef SlSimdMath::SlVector4 Vec4;

	const float kBoundsEmpty = 10000000.0f;

	typedef SlParticleContainerTaskData SpriteTaskData;

	const unsigned int kStreamsCarried = 8;
}

extern const float g_SlParticle_SinTable[1024] =
{
	0.0f, 0.006135885f, 0.012271538f, 0.01840673f, 0.024541229f, 0.030674802f, 0.036807224f, 0.04293826f,
	0.049067672f, 0.055195242f, 0.061320737f, 0.06744392f, 0.07356457f, 0.07968244f, 0.08579731f, 0.091908954f,
	0.09801714f, 0.10412163f, 0.110222206f, 0.11631863f, 0.12241068f, 0.1284981f, 0.1345807f, 0.14065824f,
	0.14673047f, 0.15279719f, 0.15885815f, 0.16491312f, 0.17096189f, 0.17700422f, 0.18303989f, 0.18906866f,
	0.19509032f, 0.20110464f, 0.20711137f, 0.21311031f, 0.21910124f, 0.22508392f, 0.2310581f, 0.2370236f,
	0.24298018f, 0.24892761f, 0.25486565f, 0.2607941f, 0.26671275f, 0.27262136f, 0.2785197f, 0.28440753f,
	0.29028466f, 0.2961509f, 0.30200595f, 0.30784965f, 0.31368175f, 0.31950203f, 0.3253103f, 0.3311063f,
	0.33688986f, 0.34266073f, 0.34841868f, 0.35416353f, 0.35989505f, 0.36561298f, 0.3713172f, 0.37700742f,
	0.38268343f, 0.38834503f, 0.39399204f, 0.3996242f, 0.4052413f, 0.41084316f, 0.41642955f, 0.42200026f,
	0.42755508f, 0.43309382f, 0.43861625f, 0.44412214f, 0.44961134f, 0.45508358f, 0.46053872f, 0.4659765f,
	0.47139674f, 0.47679922f, 0.48218378f, 0.48755017f, 0.4928982f, 0.49822766f, 0.50353837f, 0.50883013f,
	0.51410276f, 0.519356f, 0.52458966f, 0.52980363f, 0.53499764f, 0.54017144f, 0.545325f, 0.55045795f,
	0.55557024f, 0.56066155f, 0.5657318f, 0.57078075f, 0.57580817f, 0.58081394f, 0.58579785f, 0.5907597f,
	0.5956993f, 0.60061646f, 0.60551107f, 0.6103828f, 0.6152316f, 0.6200572f, 0.6248595f, 0.62963825f,
	0.6343933f, 0.63912445f, 0.64383155f, 0.6485144f, 0.65317285f, 0.6578067f, 0.6624158f, 0.66699994f,
	0.671559f, 0.6760927f, 0.680601f, 0.6850837f, 0.68954057f, 0.69397146f, 0.69837624f, 0.70275474f,
	0.70710677f, 0.7114322f, 0.71573085f, 0.72000253f, 0.7242471f, 0.72846437f, 0.7326543f, 0.7368166f,
	0.7409511f, 0.74505776f, 0.7491364f, 0.7531868f, 0.7572088f, 0.7612024f, 0.76516724f, 0.76910335f,
	0.77301043f, 0.7768885f, 0.7807372f, 0.78455657f, 0.7883464f, 0.79210657f, 0.7958369f, 0.79953724f,
	0.8032075f, 0.8068476f, 0.81045717f, 0.8140363f, 0.8175848f, 0.8211025f, 0.8245893f, 0.82804507f,
	0.8314696f, 0.8348629f, 0.8382247f, 0.841555f, 0.8448536f, 0.84812033f, 0.8513552f, 0.854558f,
	0.8577286f, 0.86086696f, 0.86397284f, 0.86704624f, 0.87008697f, 0.873095f, 0.8760701f, 0.8790122f,
	0.8819213f, 0.8847971f, 0.88763964f, 0.89044875f, 0.8932243f, 0.89596623f, 0.8986745f, 0.9013488f,
	0.9039893f, 0.9065957f, 0.909168f, 0.91170603f, 0.9142098f, 0.9166791f, 0.9191139f, 0.92151403f,
	0.9238795f, 0.9262102f, 0.9285061f, 0.93076694f, 0.9329928f, 0.9351835f, 0.937339f, 0.9394592f,
	0.94154406f, 0.94359344f, 0.9456073f, 0.9475856f, 0.94952816f, 0.951435f, 0.953306f, 0.9551412f,
	0.95694035f, 0.95870346f, 0.9604305f, 0.9621214f, 0.96377605f, 0.96539444f, 0.96697646f, 0.9685221f,
	0.97003126f, 0.9715039f, 0.97293997f, 0.97433937f, 0.9757021f, 0.97702813f, 0.9783174f, 0.9795698f,
	0.98078525f, 0.9819639f, 0.9831055f, 0.9842101f, 0.98527765f, 0.9863081f, 0.9873014f, 0.9882576f,
	0.9891765f, 0.9900582f, 0.99090266f, 0.99170977f, 0.99247956f, 0.9932119f, 0.993907f, 0.9945646f,
	0.9951847f, 0.9957674f, 0.9963126f, 0.9968203f, 0.99729043f, 0.99772304f, 0.9981181f, 0.99847555f,
	0.99879545f, 0.99907774f, 0.9993224f, 0.9995294f, 0.9996988f, 0.9998306f, 0.9999247f, 0.99998116f,
	1.0f, 0.99998116f, 0.9999247f, 0.9998306f, 0.9996988f, 0.9995294f, 0.9993224f, 0.99907774f,
	0.99879545f, 0.99847555f, 0.9981181f, 0.99772304f, 0.99729043f, 0.9968203f, 0.9963126f, 0.9957674f,
	0.9951847f, 0.9945646f, 0.993907f, 0.9932119f, 0.99247956f, 0.99170977f, 0.99090266f, 0.9900582f,
	0.9891765f, 0.9882576f, 0.9873014f, 0.9863081f, 0.98527765f, 0.9842101f, 0.9831055f, 0.9819639f,
	0.98078525f, 0.9795698f, 0.9783174f, 0.97702813f, 0.9757021f, 0.97433937f, 0.97293997f, 0.9715039f,
	0.97003126f, 0.9685221f, 0.96697646f, 0.96539444f, 0.96377605f, 0.9621214f, 0.9604305f, 0.95870346f,
	0.95694035f, 0.9551412f, 0.953306f, 0.951435f, 0.94952816f, 0.9475856f, 0.9456073f, 0.94359344f,
	0.94154406f, 0.9394592f, 0.937339f, 0.9351835f, 0.9329928f, 0.93076694f, 0.9285061f, 0.9262102f,
	0.9238795f, 0.92151403f, 0.9191139f, 0.9166791f, 0.9142098f, 0.91170603f, 0.909168f, 0.9065957f,
	0.9039893f, 0.9013488f, 0.8986745f, 0.89596623f, 0.8932243f, 0.89044875f, 0.88763964f, 0.8847971f,
	0.8819213f, 0.8790122f, 0.8760701f, 0.873095f, 0.87008697f, 0.86704624f, 0.86397284f, 0.86086696f,
	0.8577286f, 0.854558f, 0.8513552f, 0.84812033f, 0.8448536f, 0.841555f, 0.8382247f, 0.8348629f,
	0.8314696f, 0.82804507f, 0.8245893f, 0.8211025f, 0.8175848f, 0.8140363f, 0.81045717f, 0.8068476f,
	0.8032075f, 0.79953724f, 0.7958369f, 0.79210657f, 0.7883464f, 0.78455657f, 0.7807372f, 0.7768885f,
	0.77301043f, 0.76910335f, 0.76516724f, 0.7612024f, 0.7572088f, 0.7531868f, 0.7491364f, 0.74505776f,
	0.7409511f, 0.7368166f, 0.7326543f, 0.72846437f, 0.7242471f, 0.72000253f, 0.71573085f, 0.7114322f,
	0.70710677f, 0.70275474f, 0.69837624f, 0.69397146f, 0.68954057f, 0.6850837f, 0.680601f, 0.6760927f,
	0.671559f, 0.66699994f, 0.6624158f, 0.6578067f, 0.65317285f, 0.6485144f, 0.64383155f, 0.63912445f,
	0.6343933f, 0.62963825f, 0.6248595f, 0.6200572f, 0.6152316f, 0.6103828f, 0.60551107f, 0.60061646f,
	0.5956993f, 0.5907597f, 0.58579785f, 0.58081394f, 0.57580817f, 0.57078075f, 0.5657318f, 0.56066155f,
	0.55557024f, 0.55045795f, 0.545325f, 0.54017144f, 0.53499764f, 0.52980363f, 0.52458966f, 0.519356f,
	0.51410276f, 0.50883013f, 0.50353837f, 0.49822766f, 0.4928982f, 0.48755017f, 0.48218378f, 0.47679922f,
	0.47139674f, 0.4659765f, 0.46053872f, 0.45508358f, 0.44961134f, 0.44412214f, 0.43861625f, 0.43309382f,
	0.42755508f, 0.42200026f, 0.41642955f, 0.41084316f, 0.4052413f, 0.3996242f, 0.39399204f, 0.38834503f,
	0.38268343f, 0.37700742f, 0.3713172f, 0.36561298f, 0.35989505f, 0.35416353f, 0.34841868f, 0.34266073f,
	0.33688986f, 0.3311063f, 0.3253103f, 0.31950203f, 0.31368175f, 0.30784965f, 0.30200595f, 0.2961509f,
	0.29028466f, 0.28440753f, 0.2785197f, 0.27262136f, 0.26671275f, 0.2607941f, 0.25486565f, 0.24892761f,
	0.24298018f, 0.2370236f, 0.2310581f, 0.22508392f, 0.21910124f, 0.21311031f, 0.20711137f, 0.20110464f,
	0.19509032f, 0.18906866f, 0.18303989f, 0.17700422f, 0.17096189f, 0.16491312f, 0.15885815f, 0.15279719f,
	0.14673047f, 0.14065824f, 0.1345807f, 0.1284981f, 0.12241068f, 0.11631863f, 0.110222206f, 0.10412163f,
	0.09801714f, 0.091908954f, 0.08579731f, 0.07968244f, 0.07356457f, 0.06744392f, 0.061320737f, 0.055195242f,
	0.049067672f, 0.04293826f, 0.036807224f, 0.030674802f, 0.024541229f, 0.01840673f, 0.012271538f, 0.006135885f,
	0.0f, -0.006135885f, -0.012271538f, -0.01840673f, -0.024541229f, -0.030674802f, -0.036807224f, -0.04293826f,
	-0.049067672f, -0.055195242f, -0.061320737f, -0.06744392f, -0.07356457f, -0.07968244f, -0.08579731f, -0.091908954f,
	-0.09801714f, -0.10412163f, -0.110222206f, -0.11631863f, -0.12241068f, -0.1284981f, -0.1345807f, -0.14065824f,
	-0.14673047f, -0.15279719f, -0.15885815f, -0.16491312f, -0.17096189f, -0.17700422f, -0.18303989f, -0.18906866f,
	-0.19509032f, -0.20110464f, -0.20711137f, -0.21311031f, -0.21910124f, -0.22508392f, -0.2310581f, -0.2370236f,
	-0.24298018f, -0.24892761f, -0.25486565f, -0.2607941f, -0.26671275f, -0.27262136f, -0.2785197f, -0.28440753f,
	-0.29028466f, -0.2961509f, -0.30200595f, -0.30784965f, -0.31368175f, -0.31950203f, -0.3253103f, -0.3311063f,
	-0.33688986f, -0.34266073f, -0.34841868f, -0.35416353f, -0.35989505f, -0.36561298f, -0.3713172f, -0.37700742f,
	-0.38268343f, -0.38834503f, -0.39399204f, -0.3996242f, -0.4052413f, -0.41084316f, -0.41642955f, -0.42200026f,
	-0.42755508f, -0.43309382f, -0.43861625f, -0.44412214f, -0.44961134f, -0.45508358f, -0.46053872f, -0.4659765f,
	-0.47139674f, -0.47679922f, -0.48218378f, -0.48755017f, -0.4928982f, -0.49822766f, -0.50353837f, -0.50883013f,
	-0.51410276f, -0.519356f, -0.52458966f, -0.52980363f, -0.53499764f, -0.54017144f, -0.545325f, -0.55045795f,
	-0.55557024f, -0.56066155f, -0.5657318f, -0.57078075f, -0.57580817f, -0.58081394f, -0.58579785f, -0.5907597f,
	-0.5956993f, -0.60061646f, -0.60551107f, -0.6103828f, -0.6152316f, -0.6200572f, -0.6248595f, -0.62963825f,
	-0.6343933f, -0.63912445f, -0.64383155f, -0.6485144f, -0.65317285f, -0.6578067f, -0.6624158f, -0.66699994f,
	-0.671559f, -0.6760927f, -0.680601f, -0.6850837f, -0.68954057f, -0.69397146f, -0.69837624f, -0.70275474f,
	-0.70710677f, -0.7114322f, -0.71573085f, -0.72000253f, -0.7242471f, -0.72846437f, -0.7326543f, -0.7368166f,
	-0.7409511f, -0.74505776f, -0.7491364f, -0.7531868f, -0.7572088f, -0.7612024f, -0.76516724f, -0.76910335f,
	-0.77301043f, -0.7768885f, -0.7807372f, -0.78455657f, -0.7883464f, -0.79210657f, -0.7958369f, -0.79953724f,
	-0.8032075f, -0.8068476f, -0.81045717f, -0.8140363f, -0.8175848f, -0.8211025f, -0.8245893f, -0.82804507f,
	-0.8314696f, -0.8348629f, -0.8382247f, -0.841555f, -0.8448536f, -0.84812033f, -0.8513552f, -0.854558f,
	-0.8577286f, -0.86086696f, -0.86397284f, -0.86704624f, -0.87008697f, -0.873095f, -0.8760701f, -0.8790122f,
	-0.8819213f, -0.8847971f, -0.88763964f, -0.89044875f, -0.8932243f, -0.89596623f, -0.8986745f, -0.9013488f,
	-0.9039893f, -0.9065957f, -0.909168f, -0.91170603f, -0.9142098f, -0.9166791f, -0.9191139f, -0.92151403f,
	-0.9238795f, -0.9262102f, -0.9285061f, -0.93076694f, -0.9329928f, -0.9351835f, -0.937339f, -0.9394592f,
	-0.94154406f, -0.94359344f, -0.9456073f, -0.9475856f, -0.94952816f, -0.951435f, -0.953306f, -0.9551412f,
	-0.95694035f, -0.95870346f, -0.9604305f, -0.9621214f, -0.96377605f, -0.96539444f, -0.96697646f, -0.9685221f,
	-0.97003126f, -0.9715039f, -0.97293997f, -0.97433937f, -0.9757021f, -0.97702813f, -0.9783174f, -0.9795698f,
	-0.98078525f, -0.9819639f, -0.9831055f, -0.9842101f, -0.98527765f, -0.9863081f, -0.9873014f, -0.9882576f,
	-0.9891765f, -0.9900582f, -0.99090266f, -0.99170977f, -0.99247956f, -0.9932119f, -0.993907f, -0.9945646f,
	-0.9951847f, -0.9957674f, -0.9963126f, -0.9968203f, -0.99729043f, -0.99772304f, -0.9981181f, -0.99847555f,
	-0.99879545f, -0.99907774f, -0.9993224f, -0.9995294f, -0.9996988f, -0.9998306f, -0.9999247f, -0.99998116f,
	-1.0f, -0.99998116f, -0.9999247f, -0.9998306f, -0.9996988f, -0.9995294f, -0.9993224f, -0.99907774f,
	-0.99879545f, -0.99847555f, -0.9981181f, -0.99772304f, -0.99729043f, -0.9968203f, -0.9963126f, -0.9957674f,
	-0.9951847f, -0.9945646f, -0.993907f, -0.9932119f, -0.99247956f, -0.99170977f, -0.99090266f, -0.9900582f,
	-0.9891765f, -0.9882576f, -0.9873014f, -0.9863081f, -0.98527765f, -0.9842101f, -0.9831055f, -0.9819639f,
	-0.98078525f, -0.9795698f, -0.9783174f, -0.97702813f, -0.9757021f, -0.97433937f, -0.97293997f, -0.9715039f,
	-0.97003126f, -0.9685221f, -0.96697646f, -0.96539444f, -0.96377605f, -0.9621214f, -0.9604305f, -0.95870346f,
	-0.95694035f, -0.9551412f, -0.953306f, -0.951435f, -0.94952816f, -0.9475856f, -0.9456073f, -0.94359344f,
	-0.94154406f, -0.9394592f, -0.937339f, -0.9351835f, -0.9329928f, -0.93076694f, -0.9285061f, -0.9262102f,
	-0.9238795f, -0.92151403f, -0.9191139f, -0.9166791f, -0.9142098f, -0.91170603f, -0.909168f, -0.9065957f,
	-0.9039893f, -0.9013488f, -0.8986745f, -0.89596623f, -0.8932243f, -0.89044875f, -0.88763964f, -0.8847971f,
	-0.8819213f, -0.8790122f, -0.8760701f, -0.873095f, -0.87008697f, -0.86704624f, -0.86397284f, -0.86086696f,
	-0.8577286f, -0.854558f, -0.8513552f, -0.84812033f, -0.8448536f, -0.841555f, -0.8382247f, -0.8348629f,
	-0.8314696f, -0.82804507f, -0.8245893f, -0.8211025f, -0.8175848f, -0.8140363f, -0.81045717f, -0.8068476f,
	-0.8032075f, -0.79953724f, -0.7958369f, -0.79210657f, -0.7883464f, -0.78455657f, -0.7807372f, -0.7768885f,
	-0.77301043f, -0.76910335f, -0.76516724f, -0.7612024f, -0.7572088f, -0.7531868f, -0.7491364f, -0.74505776f,
	-0.7409511f, -0.7368166f, -0.7326543f, -0.72846437f, -0.7242471f, -0.72000253f, -0.71573085f, -0.7114322f,
	-0.70710677f, -0.70275474f, -0.69837624f, -0.69397146f, -0.68954057f, -0.6850837f, -0.680601f, -0.6760927f,
	-0.671559f, -0.66699994f, -0.6624158f, -0.6578067f, -0.65317285f, -0.6485144f, -0.64383155f, -0.63912445f,
	-0.6343933f, -0.62963825f, -0.6248595f, -0.6200572f, -0.6152316f, -0.6103828f, -0.60551107f, -0.60061646f,
	-0.5956993f, -0.5907597f, -0.58579785f, -0.58081394f, -0.57580817f, -0.57078075f, -0.5657318f, -0.56066155f,
	-0.55557024f, -0.55045795f, -0.545325f, -0.54017144f, -0.53499764f, -0.52980363f, -0.52458966f, -0.519356f,
	-0.51410276f, -0.50883013f, -0.50353837f, -0.49822766f, -0.4928982f, -0.48755017f, -0.48218378f, -0.47679922f,
	-0.47139674f, -0.4659765f, -0.46053872f, -0.45508358f, -0.44961134f, -0.44412214f, -0.43861625f, -0.43309382f,
	-0.42755508f, -0.42200026f, -0.41642955f, -0.41084316f, -0.4052413f, -0.3996242f, -0.39399204f, -0.38834503f,
	-0.38268343f, -0.37700742f, -0.3713172f, -0.36561298f, -0.35989505f, -0.35416353f, -0.34841868f, -0.34266073f,
	-0.33688986f, -0.3311063f, -0.3253103f, -0.31950203f, -0.31368175f, -0.30784965f, -0.30200595f, -0.2961509f,
	-0.29028466f, -0.28440753f, -0.2785197f, -0.27262136f, -0.26671275f, -0.2607941f, -0.25486565f, -0.24892761f,
	-0.24298018f, -0.2370236f, -0.2310581f, -0.22508392f, -0.21910124f, -0.21311031f, -0.20711137f, -0.20110464f,
	-0.19509032f, -0.18906866f, -0.18303989f, -0.17700422f, -0.17096189f, -0.16491312f, -0.15885815f, -0.15279719f,
	-0.14673047f, -0.14065824f, -0.1345807f, -0.1284981f, -0.12241068f, -0.11631863f, -0.110222206f, -0.10412163f,
	-0.09801714f, -0.091908954f, -0.08579731f, -0.07968244f, -0.07356457f, -0.06744392f, -0.061320737f, -0.055195242f,
	-0.049067672f, -0.04293826f, -0.036807224f, -0.030674802f, -0.024541229f, -0.01840673f, -0.012271538f, -0.006135885f,
}; // 0x009F1300
extern const float g_SlParticle_CosTable[1024] =
{
	1.0f, 0.99998116f, 0.9999247f, 0.9998306f, 0.9996988f, 0.9995294f, 0.9993224f, 0.99907774f,
	0.99879545f, 0.99847555f, 0.9981181f, 0.99772304f, 0.99729043f, 0.9968203f, 0.9963126f, 0.9957674f,
	0.9951847f, 0.9945646f, 0.993907f, 0.9932119f, 0.99247956f, 0.99170977f, 0.99090266f, 0.9900582f,
	0.9891765f, 0.9882576f, 0.9873014f, 0.9863081f, 0.98527765f, 0.9842101f, 0.9831055f, 0.9819639f,
	0.98078525f, 0.9795698f, 0.9783174f, 0.97702813f, 0.9757021f, 0.97433937f, 0.97293997f, 0.9715039f,
	0.97003126f, 0.9685221f, 0.96697646f, 0.96539444f, 0.96377605f, 0.9621214f, 0.9604305f, 0.95870346f,
	0.95694035f, 0.9551412f, 0.953306f, 0.951435f, 0.94952816f, 0.9475856f, 0.9456073f, 0.94359344f,
	0.94154406f, 0.9394592f, 0.937339f, 0.9351835f, 0.9329928f, 0.93076694f, 0.9285061f, 0.9262102f,
	0.9238795f, 0.92151403f, 0.9191139f, 0.9166791f, 0.9142098f, 0.91170603f, 0.909168f, 0.9065957f,
	0.9039893f, 0.9013488f, 0.8986745f, 0.89596623f, 0.8932243f, 0.89044875f, 0.88763964f, 0.8847971f,
	0.8819213f, 0.8790122f, 0.8760701f, 0.873095f, 0.87008697f, 0.86704624f, 0.86397284f, 0.86086696f,
	0.8577286f, 0.854558f, 0.8513552f, 0.84812033f, 0.8448536f, 0.841555f, 0.8382247f, 0.8348629f,
	0.8314696f, 0.82804507f, 0.8245893f, 0.8211025f, 0.8175848f, 0.8140363f, 0.81045717f, 0.8068476f,
	0.8032075f, 0.79953724f, 0.7958369f, 0.79210657f, 0.7883464f, 0.78455657f, 0.7807372f, 0.7768885f,
	0.77301043f, 0.76910335f, 0.76516724f, 0.7612024f, 0.7572088f, 0.7531868f, 0.7491364f, 0.74505776f,
	0.7409511f, 0.7368166f, 0.7326543f, 0.72846437f, 0.7242471f, 0.72000253f, 0.71573085f, 0.7114322f,
	0.70710677f, 0.70275474f, 0.69837624f, 0.69397146f, 0.68954057f, 0.6850837f, 0.680601f, 0.6760927f,
	0.671559f, 0.66699994f, 0.6624158f, 0.6578067f, 0.65317285f, 0.6485144f, 0.64383155f, 0.63912445f,
	0.6343933f, 0.62963825f, 0.6248595f, 0.6200572f, 0.6152316f, 0.6103828f, 0.60551107f, 0.60061646f,
	0.5956993f, 0.5907597f, 0.58579785f, 0.58081394f, 0.57580817f, 0.57078075f, 0.5657318f, 0.56066155f,
	0.55557024f, 0.55045795f, 0.545325f, 0.54017144f, 0.53499764f, 0.52980363f, 0.52458966f, 0.519356f,
	0.51410276f, 0.50883013f, 0.50353837f, 0.49822766f, 0.4928982f, 0.48755017f, 0.48218378f, 0.47679922f,
	0.47139674f, 0.4659765f, 0.46053872f, 0.45508358f, 0.44961134f, 0.44412214f, 0.43861625f, 0.43309382f,
	0.42755508f, 0.42200026f, 0.41642955f, 0.41084316f, 0.4052413f, 0.3996242f, 0.39399204f, 0.38834503f,
	0.38268343f, 0.37700742f, 0.3713172f, 0.36561298f, 0.35989505f, 0.35416353f, 0.34841868f, 0.34266073f,
	0.33688986f, 0.3311063f, 0.3253103f, 0.31950203f, 0.31368175f, 0.30784965f, 0.30200595f, 0.2961509f,
	0.29028466f, 0.28440753f, 0.2785197f, 0.27262136f, 0.26671275f, 0.2607941f, 0.25486565f, 0.24892761f,
	0.24298018f, 0.2370236f, 0.2310581f, 0.22508392f, 0.21910124f, 0.21311031f, 0.20711137f, 0.20110464f,
	0.19509032f, 0.18906866f, 0.18303989f, 0.17700422f, 0.17096189f, 0.16491312f, 0.15885815f, 0.15279719f,
	0.14673047f, 0.14065824f, 0.1345807f, 0.1284981f, 0.12241068f, 0.11631863f, 0.110222206f, 0.10412163f,
	0.09801714f, 0.091908954f, 0.08579731f, 0.07968244f, 0.07356457f, 0.06744392f, 0.061320737f, 0.055195242f,
	0.049067672f, 0.04293826f, 0.036807224f, 0.030674802f, 0.024541229f, 0.01840673f, 0.012271538f, 0.006135885f,
	0.0f, -0.006135885f, -0.012271538f, -0.01840673f, -0.024541229f, -0.030674802f, -0.036807224f, -0.04293826f,
	-0.049067672f, -0.055195242f, -0.061320737f, -0.06744392f, -0.07356457f, -0.07968244f, -0.08579731f, -0.091908954f,
	-0.09801714f, -0.10412163f, -0.110222206f, -0.11631863f, -0.12241068f, -0.1284981f, -0.1345807f, -0.14065824f,
	-0.14673047f, -0.15279719f, -0.15885815f, -0.16491312f, -0.17096189f, -0.17700422f, -0.18303989f, -0.18906866f,
	-0.19509032f, -0.20110464f, -0.20711137f, -0.21311031f, -0.21910124f, -0.22508392f, -0.2310581f, -0.2370236f,
	-0.24298018f, -0.24892761f, -0.25486565f, -0.2607941f, -0.26671275f, -0.27262136f, -0.2785197f, -0.28440753f,
	-0.29028466f, -0.2961509f, -0.30200595f, -0.30784965f, -0.31368175f, -0.31950203f, -0.3253103f, -0.3311063f,
	-0.33688986f, -0.34266073f, -0.34841868f, -0.35416353f, -0.35989505f, -0.36561298f, -0.3713172f, -0.37700742f,
	-0.38268343f, -0.38834503f, -0.39399204f, -0.3996242f, -0.4052413f, -0.41084316f, -0.41642955f, -0.42200026f,
	-0.42755508f, -0.43309382f, -0.43861625f, -0.44412214f, -0.44961134f, -0.45508358f, -0.46053872f, -0.4659765f,
	-0.47139674f, -0.47679922f, -0.48218378f, -0.48755017f, -0.4928982f, -0.49822766f, -0.50353837f, -0.50883013f,
	-0.51410276f, -0.519356f, -0.52458966f, -0.52980363f, -0.53499764f, -0.54017144f, -0.545325f, -0.55045795f,
	-0.55557024f, -0.56066155f, -0.5657318f, -0.57078075f, -0.57580817f, -0.58081394f, -0.58579785f, -0.5907597f,
	-0.5956993f, -0.60061646f, -0.60551107f, -0.6103828f, -0.6152316f, -0.6200572f, -0.6248595f, -0.62963825f,
	-0.6343933f, -0.63912445f, -0.64383155f, -0.6485144f, -0.65317285f, -0.6578067f, -0.6624158f, -0.66699994f,
	-0.671559f, -0.6760927f, -0.680601f, -0.6850837f, -0.68954057f, -0.69397146f, -0.69837624f, -0.70275474f,
	-0.70710677f, -0.7114322f, -0.71573085f, -0.72000253f, -0.7242471f, -0.72846437f, -0.7326543f, -0.7368166f,
	-0.7409511f, -0.74505776f, -0.7491364f, -0.7531868f, -0.7572088f, -0.7612024f, -0.76516724f, -0.76910335f,
	-0.77301043f, -0.7768885f, -0.7807372f, -0.78455657f, -0.7883464f, -0.79210657f, -0.7958369f, -0.79953724f,
	-0.8032075f, -0.8068476f, -0.81045717f, -0.8140363f, -0.8175848f, -0.8211025f, -0.8245893f, -0.82804507f,
	-0.8314696f, -0.8348629f, -0.8382247f, -0.841555f, -0.8448536f, -0.84812033f, -0.8513552f, -0.854558f,
	-0.8577286f, -0.86086696f, -0.86397284f, -0.86704624f, -0.87008697f, -0.873095f, -0.8760701f, -0.8790122f,
	-0.8819213f, -0.8847971f, -0.88763964f, -0.89044875f, -0.8932243f, -0.89596623f, -0.8986745f, -0.9013488f,
	-0.9039893f, -0.9065957f, -0.909168f, -0.91170603f, -0.9142098f, -0.9166791f, -0.9191139f, -0.92151403f,
	-0.9238795f, -0.9262102f, -0.9285061f, -0.93076694f, -0.9329928f, -0.9351835f, -0.937339f, -0.9394592f,
	-0.94154406f, -0.94359344f, -0.9456073f, -0.9475856f, -0.94952816f, -0.951435f, -0.953306f, -0.9551412f,
	-0.95694035f, -0.95870346f, -0.9604305f, -0.9621214f, -0.96377605f, -0.96539444f, -0.96697646f, -0.9685221f,
	-0.97003126f, -0.9715039f, -0.97293997f, -0.97433937f, -0.9757021f, -0.97702813f, -0.9783174f, -0.9795698f,
	-0.98078525f, -0.9819639f, -0.9831055f, -0.9842101f, -0.98527765f, -0.9863081f, -0.9873014f, -0.9882576f,
	-0.9891765f, -0.9900582f, -0.99090266f, -0.99170977f, -0.99247956f, -0.9932119f, -0.993907f, -0.9945646f,
	-0.9951847f, -0.9957674f, -0.9963126f, -0.9968203f, -0.99729043f, -0.99772304f, -0.9981181f, -0.99847555f,
	-0.99879545f, -0.99907774f, -0.9993224f, -0.9995294f, -0.9996988f, -0.9998306f, -0.9999247f, -0.99998116f,
	-1.0f, -0.99998116f, -0.9999247f, -0.9998306f, -0.9996988f, -0.9995294f, -0.9993224f, -0.99907774f,
	-0.99879545f, -0.99847555f, -0.9981181f, -0.99772304f, -0.99729043f, -0.9968203f, -0.9963126f, -0.9957674f,
	-0.9951847f, -0.9945646f, -0.993907f, -0.9932119f, -0.99247956f, -0.99170977f, -0.99090266f, -0.9900582f,
	-0.9891765f, -0.9882576f, -0.9873014f, -0.9863081f, -0.98527765f, -0.9842101f, -0.9831055f, -0.9819639f,
	-0.98078525f, -0.9795698f, -0.9783174f, -0.97702813f, -0.9757021f, -0.97433937f, -0.97293997f, -0.9715039f,
	-0.97003126f, -0.9685221f, -0.96697646f, -0.96539444f, -0.96377605f, -0.9621214f, -0.9604305f, -0.95870346f,
	-0.95694035f, -0.9551412f, -0.953306f, -0.951435f, -0.94952816f, -0.9475856f, -0.9456073f, -0.94359344f,
	-0.94154406f, -0.9394592f, -0.937339f, -0.9351835f, -0.9329928f, -0.93076694f, -0.9285061f, -0.9262102f,
	-0.9238795f, -0.92151403f, -0.9191139f, -0.9166791f, -0.9142098f, -0.91170603f, -0.909168f, -0.9065957f,
	-0.9039893f, -0.9013488f, -0.8986745f, -0.89596623f, -0.8932243f, -0.89044875f, -0.88763964f, -0.8847971f,
	-0.8819213f, -0.8790122f, -0.8760701f, -0.873095f, -0.87008697f, -0.86704624f, -0.86397284f, -0.86086696f,
	-0.8577286f, -0.854558f, -0.8513552f, -0.84812033f, -0.8448536f, -0.841555f, -0.8382247f, -0.8348629f,
	-0.8314696f, -0.82804507f, -0.8245893f, -0.8211025f, -0.8175848f, -0.8140363f, -0.81045717f, -0.8068476f,
	-0.8032075f, -0.79953724f, -0.7958369f, -0.79210657f, -0.7883464f, -0.78455657f, -0.7807372f, -0.7768885f,
	-0.77301043f, -0.76910335f, -0.76516724f, -0.7612024f, -0.7572088f, -0.7531868f, -0.7491364f, -0.74505776f,
	-0.7409511f, -0.7368166f, -0.7326543f, -0.72846437f, -0.7242471f, -0.72000253f, -0.71573085f, -0.7114322f,
	-0.70710677f, -0.70275474f, -0.69837624f, -0.69397146f, -0.68954057f, -0.6850837f, -0.680601f, -0.6760927f,
	-0.671559f, -0.66699994f, -0.6624158f, -0.6578067f, -0.65317285f, -0.6485144f, -0.64383155f, -0.63912445f,
	-0.6343933f, -0.62963825f, -0.6248595f, -0.6200572f, -0.6152316f, -0.6103828f, -0.60551107f, -0.60061646f,
	-0.5956993f, -0.5907597f, -0.58579785f, -0.58081394f, -0.57580817f, -0.57078075f, -0.5657318f, -0.56066155f,
	-0.55557024f, -0.55045795f, -0.545325f, -0.54017144f, -0.53499764f, -0.52980363f, -0.52458966f, -0.519356f,
	-0.51410276f, -0.50883013f, -0.50353837f, -0.49822766f, -0.4928982f, -0.48755017f, -0.48218378f, -0.47679922f,
	-0.47139674f, -0.4659765f, -0.46053872f, -0.45508358f, -0.44961134f, -0.44412214f, -0.43861625f, -0.43309382f,
	-0.42755508f, -0.42200026f, -0.41642955f, -0.41084316f, -0.4052413f, -0.3996242f, -0.39399204f, -0.38834503f,
	-0.38268343f, -0.37700742f, -0.3713172f, -0.36561298f, -0.35989505f, -0.35416353f, -0.34841868f, -0.34266073f,
	-0.33688986f, -0.3311063f, -0.3253103f, -0.31950203f, -0.31368175f, -0.30784965f, -0.30200595f, -0.2961509f,
	-0.29028466f, -0.28440753f, -0.2785197f, -0.27262136f, -0.26671275f, -0.2607941f, -0.25486565f, -0.24892761f,
	-0.24298018f, -0.2370236f, -0.2310581f, -0.22508392f, -0.21910124f, -0.21311031f, -0.20711137f, -0.20110464f,
	-0.19509032f, -0.18906866f, -0.18303989f, -0.17700422f, -0.17096189f, -0.16491312f, -0.15885815f, -0.15279719f,
	-0.14673047f, -0.14065824f, -0.1345807f, -0.1284981f, -0.12241068f, -0.11631863f, -0.110222206f, -0.10412163f,
	-0.09801714f, -0.091908954f, -0.08579731f, -0.07968244f, -0.07356457f, -0.06744392f, -0.061320737f, -0.055195242f,
	-0.049067672f, -0.04293826f, -0.036807224f, -0.030674802f, -0.024541229f, -0.01840673f, -0.012271538f, -0.006135885f,
	0.0f, 0.006135885f, 0.012271538f, 0.01840673f, 0.024541229f, 0.030674802f, 0.036807224f, 0.04293826f,
	0.049067672f, 0.055195242f, 0.061320737f, 0.06744392f, 0.07356457f, 0.07968244f, 0.08579731f, 0.091908954f,
	0.09801714f, 0.10412163f, 0.110222206f, 0.11631863f, 0.12241068f, 0.1284981f, 0.1345807f, 0.14065824f,
	0.14673047f, 0.15279719f, 0.15885815f, 0.16491312f, 0.17096189f, 0.17700422f, 0.18303989f, 0.18906866f,
	0.19509032f, 0.20110464f, 0.20711137f, 0.21311031f, 0.21910124f, 0.22508392f, 0.2310581f, 0.2370236f,
	0.24298018f, 0.24892761f, 0.25486565f, 0.2607941f, 0.26671275f, 0.27262136f, 0.2785197f, 0.28440753f,
	0.29028466f, 0.2961509f, 0.30200595f, 0.30784965f, 0.31368175f, 0.31950203f, 0.3253103f, 0.3311063f,
	0.33688986f, 0.34266073f, 0.34841868f, 0.35416353f, 0.35989505f, 0.36561298f, 0.3713172f, 0.37700742f,
	0.38268343f, 0.38834503f, 0.39399204f, 0.3996242f, 0.4052413f, 0.41084316f, 0.41642955f, 0.42200026f,
	0.42755508f, 0.43309382f, 0.43861625f, 0.44412214f, 0.44961134f, 0.45508358f, 0.46053872f, 0.4659765f,
	0.47139674f, 0.47679922f, 0.48218378f, 0.48755017f, 0.4928982f, 0.49822766f, 0.50353837f, 0.50883013f,
	0.51410276f, 0.519356f, 0.52458966f, 0.52980363f, 0.53499764f, 0.54017144f, 0.545325f, 0.55045795f,
	0.55557024f, 0.56066155f, 0.5657318f, 0.57078075f, 0.57580817f, 0.58081394f, 0.58579785f, 0.5907597f,
	0.5956993f, 0.60061646f, 0.60551107f, 0.6103828f, 0.6152316f, 0.6200572f, 0.6248595f, 0.62963825f,
	0.6343933f, 0.63912445f, 0.64383155f, 0.6485144f, 0.65317285f, 0.6578067f, 0.6624158f, 0.66699994f,
	0.671559f, 0.6760927f, 0.680601f, 0.6850837f, 0.68954057f, 0.69397146f, 0.69837624f, 0.70275474f,
	0.70710677f, 0.7114322f, 0.71573085f, 0.72000253f, 0.7242471f, 0.72846437f, 0.7326543f, 0.7368166f,
	0.7409511f, 0.74505776f, 0.7491364f, 0.7531868f, 0.7572088f, 0.7612024f, 0.76516724f, 0.76910335f,
	0.77301043f, 0.7768885f, 0.7807372f, 0.78455657f, 0.7883464f, 0.79210657f, 0.7958369f, 0.79953724f,
	0.8032075f, 0.8068476f, 0.81045717f, 0.8140363f, 0.8175848f, 0.8211025f, 0.8245893f, 0.82804507f,
	0.8314696f, 0.8348629f, 0.8382247f, 0.841555f, 0.8448536f, 0.84812033f, 0.8513552f, 0.854558f,
	0.8577286f, 0.86086696f, 0.86397284f, 0.86704624f, 0.87008697f, 0.873095f, 0.8760701f, 0.8790122f,
	0.8819213f, 0.8847971f, 0.88763964f, 0.89044875f, 0.8932243f, 0.89596623f, 0.8986745f, 0.9013488f,
	0.9039893f, 0.9065957f, 0.909168f, 0.91170603f, 0.9142098f, 0.9166791f, 0.9191139f, 0.92151403f,
	0.9238795f, 0.9262102f, 0.9285061f, 0.93076694f, 0.9329928f, 0.9351835f, 0.937339f, 0.9394592f,
	0.94154406f, 0.94359344f, 0.9456073f, 0.9475856f, 0.94952816f, 0.951435f, 0.953306f, 0.9551412f,
	0.95694035f, 0.95870346f, 0.9604305f, 0.9621214f, 0.96377605f, 0.96539444f, 0.96697646f, 0.9685221f,
	0.97003126f, 0.9715039f, 0.97293997f, 0.97433937f, 0.9757021f, 0.97702813f, 0.9783174f, 0.9795698f,
	0.98078525f, 0.9819639f, 0.9831055f, 0.9842101f, 0.98527765f, 0.9863081f, 0.9873014f, 0.9882576f,
	0.9891765f, 0.9900582f, 0.99090266f, 0.99170977f, 0.99247956f, 0.9932119f, 0.993907f, 0.9945646f,
	0.9951847f, 0.9957674f, 0.9963126f, 0.9968203f, 0.99729043f, 0.99772304f, 0.9981181f, 0.99847555f,
	0.99879545f, 0.99907774f, 0.9993224f, 0.9995294f, 0.9996988f, 0.9998306f, 0.9999247f, 0.99998116f,
}; // 0x009F2300

// each spawn event given the particle slots that fit (data: the container)
unsigned int SLP::SpawnEventReserveAll_ThreadFunc(void* data)
{
	SlParticleContainer* const container = static_cast<SlParticleContainer*>(data);
	for (unsigned int i = 0; i < container->m_events.m_used; ++i)
	{
		SlParticleSpawnEvent& event = container->m_events.m_pData[i];
		SlParticleContainerBuffer& buffer = container->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()];
		if (buffer.m_streams[kStream_Age] != 0)
		{
			const unsigned int first = buffer.m_count + buffer.m_spawned;
			unsigned int granted = buffer.m_capacity - first;
			if (event.m_requested < granted)
			{
				granted = event.m_requested;
			}
			event.m_first = first;
			buffer.m_spawned += granted;
			event.m_granted = granted;
		}
	}
	return 0;
}

unsigned int SLP::ContainerUpdate_Sprite_ThreadFunc_Platform(void* data)
{
	const SpriteTaskData& task = *static_cast<const SpriteTaskData*>(data);
	SlParticleContainer* const container = task.m_pContainer;
	unsigned int random = task.m_random;
	const SlParticleStyle* const style = container->m_pStyle;
	const SlParticleStyleParams& params = style->m_params;
	const LONG index = SlParticle::ms_ContainerWriteBuffer.Get();
	SlParticleContainerBuffer& buffer = container->m_buffers[index];
	const LONG previousIndex = SlParticle::ms_ContainerWriteBuffer.Get() ^ 1;
	const SlParticleContainerBuffer& previous = container->m_buffers[previousIndex];
	if (buffer.m_streams[kStream_Age] == 0)
	{
		return 1;
	}
	const unsigned int count = buffer.m_count;
	const unsigned int bytes = count * sizeof(Vec4);
	const float dt = container->m_dt;
	const Vec4& dtv = container->m_dtSplat;
	const SlSimdMath::SlVec ageStep(dt, 0.0f, 1.0f, 0.0f);
	for (unsigned int i = 0; i < count; ++i)
	{
		(SlSimdMath::SlVec(previous.m_streams[kStream_Age][i]) + ageStep).Store(buffer.m_streams[kStream_Age][i]);
	}
	const float drag = params.m_acceleration;
	if (drag == 0.0f)
	{
		memcpy(buffer.m_streams[kStream_Velocity], previous.m_streams[kStream_Velocity], bytes);
	}
	else
	{
		const SlSimdMath::SlVec factor = SlSimdMath::SlVec(drag, drag, drag, 0.0f) * SlSimdMath::SlVec(dtv);
		for (unsigned int i = 0; i < count; ++i)
		{
			const SlSimdMath::SlVec v(previous.m_streams[kStream_Velocity][i]);
			(factor * v + v).Store(buffer.m_streams[kStream_Velocity][i]);
		}
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		(SlSimdMath::SlVec(buffer.m_streams[kStream_Velocity][i]) * SlSimdMath::SlVec(dtv) +
			SlSimdMath::SlVec(previous.m_streams[kStream_Position][i])).Store(buffer.m_streams[kStream_Position][i]);
	}
	const float growth = params.m_scalePerSecond;
	if (growth == 0.0f)
	{
		memcpy(buffer.m_streams[kStream_Size], previous.m_streams[kStream_Size], bytes);
	}
	else
	{
		for (unsigned int i = 0; i < count; ++i)
		{
			(SlSimdMath::SlVec::Splat(growth) * SlSimdMath::SlVec(dtv) + SlSimdMath::SlVec(previous.m_streams[kStream_Size][i])).Store(buffer.m_streams[kStream_Size][i]);
		}
	}
	memcpy(buffer.m_streams[kStream_Colour], previous.m_streams[kStream_Colour], bytes);
	Vec4* const rects = buffer.m_streams[kStream_TexRect];
	const Vec4* const ages = buffer.m_streams[kStream_Age];
	switch (params.m_uvMode)
	{
	case SlParticleUVMode_Static:
	case SlParticleUVMode_Random:
		memcpy(rects, previous.m_streams[kStream_TexRect], bytes);
		break;
	case SlParticleUVMode_PerFrameRandom:
	{
		const unsigned int frames = params.m_numTilesY * params.m_numTilesX;
		if (frames != 0)
		{
			const float width = 1.0f / params.m_numTilesX;
			const float height = 1.0f / params.m_numTilesY;
			const SlSimdMath::SlVec tileSize(width, height, width, height);
			const SlSimdMath::SlVec tilesOffset(params.m_uvTilesRect.X(), params.m_uvTilesRect.Y(), 0.0f, 0.0f);
			const SlSimdMath::SlVec tilesSize(params.m_uvTilesRect.Z(), params.m_uvTilesRect.W(), params.m_uvTilesRect.Z(), params.m_uvTilesRect.W());
			for (unsigned int i = 0; i < count; ++i)
			{
				const unsigned int frame = g_SlParticle_RandomTable[random & 0x1FF] % frames;
				++random;
				(SlSimdMath::SlVec(static_cast<float>(frame % params.m_numTilesX), static_cast<float>(frame / params.m_numTilesX), 1.0f, 1.0f) *
					tileSize * tilesSize + tilesOffset).Store(rects[i]);
			}
		}
		break;
	}
	case SlParticleUVMode_Lifetime:
	{
		const unsigned int frames = params.m_numTilesY * params.m_numTilesX;
		if (frames != 0 && params.m_tileAnimDuration > 0.0f)
		{
			const float inverseLength = 1.0f / params.m_tileAnimDuration;
			const float width = 1.0f / params.m_numTilesX;
			const float height = 1.0f / params.m_numTilesY;
			const SlSimdMath::SlVec tileSize(width, height, width, height);
			const SlSimdMath::SlVec tilesOffset(params.m_uvTilesRect.X(), params.m_uvTilesRect.Y(), 0.0f, 0.0f);
			const SlSimdMath::SlVec tilesSize(params.m_uvTilesRect.Z(), params.m_uvTilesRect.W(), params.m_uvTilesRect.Z(), params.m_uvTilesRect.W());
			const float last = static_cast<float>(frames) - 0.1f;
			if (params.m_tileAnimTimeAsLifetime)
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					float t = ages[i].X() / ages[i].Y() * inverseLength;
					if (t > 1.0f)
					{
						t = 1.0f;
					}
					const unsigned int frame = static_cast<unsigned int>(t * last * static_cast<float>(params.m_numTileAnimLoops)) % frames;
					(SlSimdMath::SlVec(static_cast<float>(frame % params.m_numTilesX), static_cast<float>(frame / params.m_numTilesX), 1.0f, 1.0f) *
						tileSize * tilesSize + tilesOffset).Store(rects[i]);
				}
			}
			else
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					float t = ages[i].X() * inverseLength;
					if (t > 1.0f)
					{
						t = 1.0f;
					}
					const unsigned int frame = static_cast<unsigned int>(t * last * static_cast<float>(params.m_numTileAnimLoops)) % frames;
					(SlSimdMath::SlVec(static_cast<float>(frame % params.m_numTilesX), static_cast<float>(frame / params.m_numTilesX), 1.0f, 1.0f) *
						tileSize * tilesSize + tilesOffset).Store(rects[i]);
				}
			}
		}
		break;
	}
	case SlParticleUVMode_Bounce:
	{
		const unsigned int frames = params.m_numTilesY * params.m_numTilesX;
		if (frames != 0)
		{
			const float inverseLength = 1.0f / params.m_tileAnimDuration;
			const float width = 1.0f / params.m_numTilesX;
			const float height = 1.0f / params.m_numTilesY;
			const SlSimdMath::SlVec tileSize(width, height, width, height);
			const SlSimdMath::SlVec tilesOffset(params.m_uvTilesRect.X(), params.m_uvTilesRect.Y(), 0.0f, 0.0f);
			const SlSimdMath::SlVec tilesSize(params.m_uvTilesRect.Z(), params.m_uvTilesRect.W(), params.m_uvTilesRect.Z(), params.m_uvTilesRect.W());
			const float last = static_cast<float>(frames) - 0.1f;
			if (params.m_tileAnimTimeAsLifetime)
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					float t = ages[i].X() / ages[i].Y() - params.m_tileAnimStart;
					if (t < 0.0f)
					{
						t = 0.0f;
					}
					t *= inverseLength;
					if (t > 1.0f)
					{
						t = 1.0f;
					}
					const float phase = static_cast<float>(fmod(static_cast<float>(params.m_numTileAnimLoops) * t, 1.0f));
					const float wave = 1.0f - fabsf((phase + phase) - 1.0f);
					const unsigned int frame = static_cast<unsigned int>(wave * last) % frames;
					(SlSimdMath::SlVec(static_cast<float>(frame % params.m_numTilesX), static_cast<float>(frame / params.m_numTilesX), 1.0f, 1.0f) *
						tileSize * tilesSize + tilesOffset).Store(rects[i]);
				}
			}
			else
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					float t = ages[i].X() - params.m_tileAnimStart;
					if (t < 0.0f)
					{
						t = 0.0f;
					}
					t *= inverseLength;
					if (t > 1.0f)
					{
						t = 1.0f;
					}
					const float phase = static_cast<float>(fmod(static_cast<float>(params.m_numTileAnimLoops) * t, 1.0f));
					const float wave = 1.0f - fabsf((phase + phase) - 1.0f);
					const unsigned int frame = static_cast<unsigned int>(wave * last) % frames;
					(SlSimdMath::SlVec(static_cast<float>(frame % params.m_numTilesX), static_cast<float>(frame / params.m_numTilesX), 1.0f, 1.0f) *
						tileSize * tilesSize + tilesOffset).Store(rects[i]);
				}
			}
		}
		break;
	}
	default:
		break;
	}
	if (style->m_pColourRamp == 0 && params.m_alphaMode == SlParticleFadeMode_None)
	{
		memcpy(buffer.m_streams[kStream_ColourScale], previous.m_streams[kStream_ColourScale], bytes);
	}
	else
	{
		for (unsigned int i = 0; i < count; ++i)
		{
			SlSimdMath::SlVec(SlSimdMath::cOne).Store(buffer.m_streams[kStream_ColourScale][i]);
		}
	}
	if (style->m_pScaleRamp == 0 && params.m_scaleMode == SlParticleFadeMode_None)
	{
		memcpy(buffer.m_streams[kStream_Scale], previous.m_streams[kStream_Scale], bytes);
	}
	else
	{
		for (unsigned int i = 0; i < count; ++i)
		{
			SlSimdMath::SlVec(SlSimdMath::cOne).Store(buffer.m_streams[kStream_Scale][i]);
		}
	}
	SLP::PerformScaleAndAlphaFade(*style, buffer, 0, count);
	SLP::PerformScaleAndAlphaNoise(*style, buffer, 0, count);
	SLP::PerformScaleAndAlphaRamps(*style, buffer, 0, count);
	unsigned int live = count;
	unsigned int i = 0;
	while (i < live)
	{
		const Vec4& age = buffer.m_streams[kStream_Age][i];
		if (age.X() > age.Y())
		{
			SlInstanceParticleEmitter* const deathEmitter = container->m_pEmitter;
			if (deathEmitter != 0)
			{
				// the death emitter fires where the particle was, facing its velocity
				const SlSimdMath::SlVec forward = SlSimdMath::Normalise3(SlSimdMath::SetW(SlSimdMath::SlVec(buffer.m_streams[kStream_Velocity][i]), SlSimdMath::SlVec(g_SlVector4_Zero)));
				const SlSimdMath::SlVec right = SlSimdMath::Normalise3(SlSimdMath::Cross3(forward, SlSimdMath::SlVec(g_SlVector4_YAxis)));
				SlSimdMath::SlMatrix4 world;
				right.Store(world.row[0]);
				SlSimdMath::Cross3(right, forward).Store(world.row[1]);
				forward.Store(world.row[2]);
				SlSimdMath::SetW(SlSimdMath::SlVec(buffer.m_streams[kStream_Position][i]), SlSimdMath::SlVec(SlSimdMath::cOne)).Store(world.row[3]);
				const int spawn = static_cast<int>(deathEmitter->m_pDefinition->m_timingParams.m_fSpawnRate);
				deathEmitter->m_pStyle->AddSpawnEvent(static_cast<unsigned int>(spawn), deathEmitter, world, world, dt);
			}
			--live;
			for (unsigned int stream = 0; stream < kStreamsCarried; ++stream)
			{
				buffer.m_streams[stream][i] = buffer.m_streams[stream][live];
			}
		}
		else
		{
			++i;
		}
	}
	buffer.m_count = live;
	return 0;
}

// the sprites' corner vectors from their size, scale and rotation (data: the container)
unsigned int SLP::RenderPrepare_Sprite_ThreadFunc_Platform(void* data)
{
	SlParticleContainerBuffer& buffer = static_cast<SlParticleContainer*>(data)->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()];
	if (buffer.m_streams[kStream_Age] == 0)
	{
		return 1;
	}
	const Vec4* const positions = buffer.m_streams[kStream_Position];
	const Vec4* const scales = buffer.m_streams[kStream_Scale];
	const Vec4* const sizes = buffer.m_streams[kStream_Size];
	Vec4* const cornersX = buffer.m_streams[kStream_CornerX];
	Vec4* const cornersY = buffer.m_streams[kStream_CornerY];
	for (unsigned int i = 0; i < buffer.m_count; ++i)
	{
		const unsigned int angle = static_cast<unsigned int>(static_cast<int>(positions[i].W() * 1024.0f)) & 0x3FF;
		const float sine = g_SlParticle_SinTable[angle];
		const float cosine = g_SlParticle_CosTable[angle];
		__declspec(align(16)) Vec4 half;
		(SlSimdMath::SlVec(sizes[i]) * SlSimdMath::SlVec(scales[i]) * SlSimdMath::SlVec(SlSimdMath::cHalf)).Store(half);
		const float halfX = half.X();
		const float halfY = half.Y();
		SlSimdMath::SlVec(cosine * halfX, -sine * halfX, 0.0f, 0.0f).Store(cornersX[i]);
		SlSimdMath::SlVec(halfY * sine, cosine * halfY, 0.0f, 0.0f).Store(cornersY[i]);
	}
	return 0;
}

// the spawned particles made live and the bounds of the live ones (data: the container); 1 when
// the container has no buffers
unsigned int SLP::ContainerOnUpdateEnd_ThreadTask(void* data)
{
	SlParticleContainer* const container = static_cast<SlParticleContainer*>(data);
	SlParticleContainerBuffer& buffer = container->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()];
	if (buffer.m_streams[kStream_Age] == 0)
	{
		return 1;
	}
	buffer.m_count += buffer.m_spawned;
	buffer.m_spawned = 0;
	using namespace SlSimdMath;
	buffer.m_min = SlVec::Splat(kBoundsEmpty);
	SlVec maximum = SlVec::Splat(-kBoundsEmpty);
	buffer.m_max = maximum;
	const SlParticleStyle* const style = container->m_pStyle;
	const SlVec half = Abs(SlVec(style->m_scaleRandom)) + SlVec(style->m_scale) * SlVec(cHalf);
	const Vec4* const end = buffer.m_streams[kStream_Position] + buffer.m_count;
	for (const Vec4* p = buffer.m_streams[kStream_Position]; p != end; ++p)
	{
		const SlVec high = SetW(SlVec(*p) + half, SlVec(g_SlVector4_One));
		buffer.m_min = Min(SlVec(buffer.m_min), high);
		maximum = Max(maximum, high);
		buffer.m_max = maximum;
		const SlVec low = SetW(SlVec(*p) - half, SlVec(g_SlVector4_One));
		buffer.m_min = Min(SlVec(buffer.m_min), low);
		maximum = Max(maximum, low);
		buffer.m_max = maximum;
	}
	return 0;
}

// a system's bounds from its containers' (data: the system)
unsigned int SLP::ParticleSystemUpdateAABB(void* data)
{
	using namespace SlSimdMath;
	SlInstanceParticleSystem* const system = static_cast<SlInstanceParticleSystem*>(data);
	SlAABB_MinMax& reset = system->m_bounds[SlParticle::ms_ContainerWriteBuffer.Get()];
	reset.m_min = SlVec::Splat(kBoundsEmpty);
	reset.m_max = SlVec::Splat(-kBoundsEmpty);
	volatile LONG& count = system->m_semaphore.m_count;
	if (InterlockedDecrement(&count) < 0 && WaitForSingleObject(system->m_semaphore.m_hSemaphore, INFINITE) != WAIT_OBJECT_0)
	{
		InterlockedIncrement(&count);
	}
	for (unsigned int i = 0; i < system->m_containers.m_uCount; ++i)
	{
		const SlParticleContainer* const container = static_cast<const SlParticleContainer*>(system->m_containers.m_ppData[i]);
		const SlParticleContainerBuffer& buffer = container->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()];
		SlAABB_MinMax& bounds = system->m_bounds[SlParticle::ms_ContainerWriteBuffer.Get()];
		bounds.m_min = Min(SlVec(buffer.m_min), SlVec(bounds.m_min));
		bounds.m_max = Max(SlVec(buffer.m_max), SlVec(bounds.m_max));
	}
	const LONG maximumCount = system->m_semaphore.m_max;
	LONG value;
	do
	{
		value = InterlockedExchangeAdd(&count, 0);
		if (static_cast<unsigned long>(maximumCount - value) < 1)
		{
			return 0;
		}
	} while (InterlockedCompareExchange(&count, value + 1, value) != value);
	if (value + 1 < 1)
	{
		ReleaseSemaphore(system->m_semaphore.m_hSemaphore, 1, 0);
	}
	return 0;
}
