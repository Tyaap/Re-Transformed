#include "SlParticleEmitter_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlParticleEmitter.h"
#include "SlParticleContainer.h"
#include "SlParticleStyle.h"
#include "SlParticleStyleTypes.h"
#include "SlParticleUtils.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlParticle_Platform.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlParticle.h"
#include "SlParticleEmitterParams.h"
#include <math.h>
#include <stdlib.h>
#include "SlCore/PcDx9/SlClock.h"

__declspec(align(16)) const float SlParticleTable::ms_RandomTableF32[512] =
{
	0.043053f, 0.40313f, 0.168297f, 0.285714f, 0.320939f, 0.853226f, 0.07045f, 0.896279f,
	0.587082f, 0.970643f, 0.641877f, 0.59491f, 0.532288f, 0.26223f, 0.61448f, 0.360077f,
	0.414872f, 0.313111f, 0.618393f, 0.1409f, 0.966729f, 0.242661f, 0.348336f, 0.622307f,
	0.031311f, 0.919762f, 0.344422f, 0.500977f, 0.677102f, 0.426613f, 0.78669f, 0.571427f,
	0.555771f, 0.771035f, 0.046967f, 0.129158f, 0.09002f, 0.759293f, 0.54403f, 0.504891f,
	0.630135f, 0.410958f, 0.990212f, 0.590996f, 0.536202f, 0.868882f, 0.062622f, 0.845398f,
	0.540116f, 0.363991f, 0.700585f, 0.418786f, 0.778862f, 0.109589f, 0.066536f, 0.774949f,
	0.610566f, 0.172211f, 0.469666f, 0.050881f, 0.567513f, 0.16047f, 0.136986f, 0.379647f,
	0.837571f, 0.818001f, 0.33268f, 0.246575f, 0.097847f, 0.958901f, 0.227005f, 0.825829f,
	0.994126f, 0.027397f, 0.011742f, 0.724068f, 0.763207f, 0.563599f, 0.105675f, 0.003914f,
	0.602738f, 0.962815f, 0.35225f, 0.207436f, 0.951073f, 0.215264f, 0.125245f, 0.73581f,
	0.007828f, 0.039139f, 0.884537f, 0.85714f, 0.794518f, 0.219178f, 0.148728f, 0.669274f,
	0.731896f, 0.80626f, 0.238747f, 0.657532f, 0.191781f, 0.407044f, 0.727982f, 0.575341f,
	0.547944f, 0.434441f, 0.082192f, 0.986298f, 0.872796f, 0.383561f, 0.66536f, 0.461838f,
	0.829743f, 0.399216f, 0.864968f, 0.133072f, 0.442269f, 0.649704f, 0.371819f, 0.074364f,
	0.626221f, 0.900193f, 0.086106f, 0.328766f, 0.71624f, 0.485322f, 0.250489f, 0.688843f,
	0.121331f, 0.712327f, 0.254403f, 0.113503f, 0.152642f, 0.915848f, 0.904107f, 0.849312f,
	0.45401f, 0.430527f, 0.324852f, 0.583169f, 0.782776f, 0.144814f, 0.21135f, 0.180039f,
	0.183953f, 0.117417f, 0.273972f, 0.947159f, 0.692757f, 0.810174f, 0.156556f, 0.798432f,
	0.751465f, 0.387475f, 0.234833f, 0.911934f, 0.0f, 0.317025f, 0.422699f, 0.743638f,
	0.497063f, 0.880623f, 0.058708f, 0.187867f, 0.230919f, 0.634049f, 0.90802f, 0.876709f,
	0.861054f, 0.673188f, 0.767121f, 0.755379f, 0.305283f, 0.814087f, 0.99804f, 0.681015f,
	0.367905f, 0.974556f, 0.516633f, 0.47358f, 0.457924f, 0.015656f, 0.078278f, 0.696671f,
	0.297455f, 0.336594f, 0.954987f, 0.704499f, 0.508805f, 0.446183f, 0.223092f, 0.790604f,
	0.598824f, 0.931504f, 0.019569f, 0.802346f, 0.833657f, 0.199608f, 0.270058f, 0.277886f,
	0.489235f, 0.606652f, 0.477494f, 0.2818f, 0.821915f, 0.164383f, 0.892365f, 0.493149f,
	0.093933f, 0.101761f, 0.481408f, 0.340508f, 0.92759f, 0.258317f, 0.982384f, 0.579255f,
	0.266144f, 0.637963f, 0.935418f, 0.395302f, 0.97847f, 0.450097f, 0.176125f, 0.684929f,
	0.708413f, 0.551857f, 0.203522f, 0.195694f, 0.520546f, 0.289628f, 0.923676f, 0.293541f,
	0.559685f, 0.465752f, 0.512719f, 0.301369f, 0.438355f, 0.309197f, 0.356164f, 0.645791f,
	0.720154f, 0.52446f, 0.739724f, 0.747551f, 0.054795f, 0.375733f, 0.939332f, 0.391388f,
	0.528374f, 0.653618f, 0.661446f, 0.841485f, 0.888451f, 0.943245f, 0.023483f, 0.035225f,
	0.205479f, 0.033268f, 0.334637f, 0.522503f, 0.874753f, 0.506848f, 0.23679f, 0.091977f,
	0.585125f, 0.362034f, 0.956944f, 0.338551f, 0.88258f, 0.616436f, 0.988255f, 0.088063f,
	0.330723f, 0.389431f, 0.549901f, 0.001957f, 0.048924f, 0.150685f, 0.800389f, 0.925633f,
	0.518589f, 0.240704f, 0.264187f, 0.573384f, 0.6908f, 0.63992f, 0.385518f, 0.291584f,
	0.980427f, 0.405087f, 0.816044f, 0.608609f, 0.080235f, 0.303326f, 0.135029f, 0.839528f,
	0.068493f, 0.534245f, 0.119374f, 0.232876f, 0.178082f, 0.698628f, 0.999997f, 0.71037f,
	0.193738f, 0.589039f, 0.780819f, 0.268101f, 0.04501f, 0.675145f, 0.859097f, 0.30724f,
	0.381604f, 0.581212f, 0.651661f, 0.62035f, 0.592953f, 0.984341f, 0.228962f, 0.921719f,
	0.49902f, 0.244618f, 0.354207f, 0.56947f, 0.146771f, 0.475537f, 0.373776f, 0.495106f,
	0.107632f, 0.02544f, 0.95303f, 0.322896f, 0.714283f, 0.463795f, 0.749508f, 0.960858f,
	0.052838f, 0.788647f, 0.909977f, 0.769078f, 0.275929f, 0.694714f, 0.09589f, 0.886494f,
	0.741681f, 0.197651f, 0.733853f, 0.416829f, 0.401173f, 0.565556f, 0.420743f, 0.510762f,
	0.217221f, 0.718197f, 0.076321f, 0.318982f, 0.11546f, 0.452054f, 0.099804f, 0.722111f,
	0.913891f, 0.487278f, 0.996083f, 0.729939f, 0.937375f, 0.76125f, 0.898236f, 0.021526f,
	0.154599f, 0.647748f, 0.526417f, 0.369862f, 0.663403f, 0.455967f, 0.365948f, 0.964772f,
	0.25636f, 0.491192f, 0.459881f, 0.393345f, 0.272015f, 0.005871f, 0.577298f, 0.103718f,
	0.796475f, 0.342465f, 0.542073f, 0.612523f, 0.553814f, 0.181996f, 0.170254f, 0.863011f,
	0.636006f, 0.929547f, 0.894322f, 0.906064f, 0.350293f, 0.158513f, 0.917805f, 0.530331f,
	0.514676f, 0.679059f, 0.878666f, 0.041096f, 0.686886f, 0.827786f, 0.628178f, 0.111546f,
	0.315068f, 0.299412f, 0.945202f, 0.084149f, 0.424656f, 0.060665f, 0.702542f, 0.311154f,
	0.436398f, 0.444226f, 0.81213f, 0.123288f, 0.604695f, 0.8317f, 0.248532f, 0.753422f,
	0.624264f, 0.412915f, 0.823872f, 0.643834f, 0.287671f, 0.225049f, 0.933461f, 0.632092f,
	0.866925f, 0.784733f, 0.127202f, 0.064579f, 0.538159f, 0.600781f, 0.279843f, 0.557728f,
	0.072407f, 0.706456f, 0.326809f, 0.409001f, 0.502934f, 0.138943f, 0.667317f, 0.142857f,
	0.976513f, 0.870839f, 0.397259f, 0.545987f, 0.726025f, 0.131115f, 0.432484f, 0.808217f,
	0.949116f, 0.201565f, 0.18591f, 0.42857f, 0.37769f, 0.819958f, 0.295498f, 0.162426f,
	0.056751f, 0.037182f, 0.941288f, 0.992169f, 0.851269f, 0.213307f, 0.90215f, 0.009785f,
	0.659489f, 0.561642f, 0.483365f, 0.890408f, 0.221135f, 0.596867f, 0.757336f, 0.346379f,
	0.283757f, 0.671231f, 0.737767f, 0.252446f, 0.835614f, 0.44814f, 0.655575f, 0.467709f,
	0.843441f, 0.682972f, 0.013699f, 0.16634f, 0.745595f, 0.440312f, 0.471623f, 0.765164f,
	0.772992f, 0.968686f, 0.174168f, 0.189824f, 0.35812f, 0.847355f, 0.260273f, 0.209393f,
	0.776906f, 0.792561f, 0.479451f, 0.804303f, 0.855183f, 0.9726f, 0.017613f, 0.029354f,
}; // 0x009F0300
unsigned int hsv_table[256] = {
	0xFF0000FFu, 0xFF0005FFu, 0xFF000BFFu, 0xFF0011FFu, 0xFF0017FFu, 0xFF001DFFu, 0xFF0023FFu, 0xFF0029FFu,
	0xFF002FFFu, 0xFF0035FFu, 0xFF003BFFu, 0xFF0041FFu, 0xFF0047FFu, 0xFF004DFFu, 0xFF0053FFu, 0xFF0059FFu,
	0xFF005FFFu, 0xFF0065FFu, 0xFF006BFFu, 0xFF0071FFu, 0xFF0077FFu, 0xFF007DFFu, 0xFF0083FFu, 0xFF0089FFu,
	0xFF008FFFu, 0xFF0095FFu, 0xFF009BFFu, 0xFF00A1FFu, 0xFF00A7FFu, 0xFF00ADFFu, 0xFF00B3FFu, 0xFF00B9FFu,
	0xFF00BFFFu, 0xFF00C5FFu, 0xFF00CBFFu, 0xFF00D1FFu, 0xFF00D7FFu, 0xFF00DDFFu, 0xFF00E3FFu, 0xFF00E9FFu,
	0xFF00EFFFu, 0xFF00F5FFu, 0xFF00FBFFu, 0xFF00FFFDu, 0xFF00FFF7u, 0xFF00FFF1u, 0xFF00FFEBu, 0xFF00FFE5u,
	0xFF00FFDFu, 0xFF00FFD9u, 0xFF00FFD3u, 0xFF00FFCDu, 0xFF00FFC7u, 0xFF00FFC1u, 0xFF00FFBBu, 0xFF00FFB5u,
	0xFF00FFAFu, 0xFF00FFA9u, 0xFF00FFA3u, 0xFF00FF9Du, 0xFF00FF97u, 0xFF00FF91u, 0xFF00FF8Bu, 0xFF00FF85u,
	0xFF00FF7Fu, 0xFF00FF79u, 0xFF00FF73u, 0xFF00FF6Du, 0xFF00FF67u, 0xFF00FF61u, 0xFF00FF5Bu, 0xFF00FF55u,
	0xFF00FF4Fu, 0xFF00FF49u, 0xFF00FF43u, 0xFF00FF3Du, 0xFF00FF37u, 0xFF00FF31u, 0xFF00FF2Bu, 0xFF00FF25u,
	0xFF00FF1Fu, 0xFF00FF19u, 0xFF00FF13u, 0xFF00FF0Du, 0xFF00FF07u, 0xFF00FF01u, 0xFF03FF00u, 0xFF09FF00u,
	0xFF0FFF00u, 0xFF15FF00u, 0xFF1BFF00u, 0xFF21FF00u, 0xFF27FF00u, 0xFF2DFF00u, 0xFF33FF00u, 0xFF39FF00u,
	0xFF3FFF00u, 0xFF45FF00u, 0xFF4BFF00u, 0xFF51FF00u, 0xFF57FF00u, 0xFF5DFF00u, 0xFF63FF00u, 0xFF69FF00u,
	0xFF6FFF00u, 0xFF75FF00u, 0xFF7BFF00u, 0xFF81FF00u, 0xFF87FF00u, 0xFF8DFF00u, 0xFF93FF00u, 0xFF99FF00u,
	0xFF9FFF00u, 0xFFA5FF00u, 0xFFABFF00u, 0xFFB1FF00u, 0xFFB7FF00u, 0xFFBDFF00u, 0xFFC3FF00u, 0xFFC9FF00u,
	0xFFCFFF00u, 0xFFD5FF00u, 0xFFDBFF00u, 0xFFE1FF00u, 0xFFE7FF00u, 0xFFEDFF00u, 0xFFF3FF00u, 0xFFF9FF00u,
	0xFFFFFF00u, 0xFFFFF900u, 0xFFFFF300u, 0xFFFFED00u, 0xFFFFE700u, 0xFFFFE100u, 0xFFFFDB00u, 0xFFFFD500u,
	0xFFFFCF00u, 0xFFFFC900u, 0xFFFFC300u, 0xFFFFBD00u, 0xFFFFB700u, 0xFFFFB100u, 0xFFFFAB00u, 0xFFFFA500u,
	0xFFFF9F00u, 0xFFFF9900u, 0xFFFF9300u, 0xFFFF8D00u, 0xFFFF8700u, 0xFFFF8100u, 0xFFFF7B00u, 0xFFFF7500u,
	0xFFFF6F00u, 0xFFFF6900u, 0xFFFF6300u, 0xFFFF5D00u, 0xFFFF5700u, 0xFFFF5100u, 0xFFFF4B00u, 0xFFFF4500u,
	0xFFFF3F00u, 0xFFFF3900u, 0xFFFF3300u, 0xFFFF2D00u, 0xFFFF2700u, 0xFFFF2100u, 0xFFFF1B00u, 0xFFFF1500u,
	0xFFFF0F00u, 0xFFFF0900u, 0xFFFF0300u, 0xFFFF0001u, 0xFFFF0007u, 0xFFFF000Du, 0xFFFF0013u, 0xFFFF0019u,
	0xFFFF001Fu, 0xFFFF0025u, 0xFFFF002Bu, 0xFFFF0031u, 0xFFFF0037u, 0xFFFF003Du, 0xFFFF0043u, 0xFFFF0049u,
	0xFFFF004Fu, 0xFFFF0055u, 0xFFFF005Bu, 0xFFFF0061u, 0xFFFF0067u, 0xFFFF006Du, 0xFFFF0073u, 0xFFFF0079u,
	0xFFFF007Fu, 0xFFFF0085u, 0xFFFF008Bu, 0xFFFF0091u, 0xFFFF0097u, 0xFFFF009Du, 0xFFFF00A3u, 0xFFFF00A9u,
	0xFFFF00AFu, 0xFFFF00B5u, 0xFFFF00BBu, 0xFFFF00C1u, 0xFFFF00C7u, 0xFFFF00CDu, 0xFFFF00D3u, 0xFFFF00D9u,
	0xFFFF00DFu, 0xFFFF00E5u, 0xFFFF00EBu, 0xFFFF00F1u, 0xFFFF00F7u, 0xFFFF00FDu, 0xFFFB00FFu, 0xFFF500FFu,
	0xFFEF00FFu, 0xFFE900FFu, 0xFFE300FFu, 0xFFDD00FFu, 0xFFD700FFu, 0xFFD100FFu, 0xFFCB00FFu, 0xFFC500FFu,
	0xFFBF00FFu, 0xFFB900FFu, 0xFFB300FFu, 0xFFAD00FFu, 0xFFA700FFu, 0xFFA100FFu, 0xFF9B00FFu, 0xFF9500FFu,
	0xFF8F00FFu, 0xFF8900FFu, 0xFF8300FFu, 0xFF7D00FFu, 0xFF7700FFu, 0xFF7100FFu, 0xFF6B00FFu, 0xFF6500FFu,
	0xFF5F00FFu, 0xFF5900FFu, 0xFF5300FFu, 0xFF4D00FFu, 0xFF4700FFu, 0xFF4100FFu, 0xFF3B00FFu, 0xFF3500FFu,
	0xFF2F00FFu, 0xFF2900FFu, 0xFF2300FFu, 0xFF1D00FFu, 0xFF1700FFu, 0xFF1100FFu, 0xFF0B00FFu, 0xFF0500FFu
};  // 0x00B154F0

namespace
{
	typedef SlSimdMath::SlVector4 Vec4;
	typedef SlParticleEmitterSpawnParams SpawnParams;

	// Guessed: the names.
	enum
	{
		kDefFlag_VelocityOut = 0x1,
		kDefFlag_AlongPath = 0x2,
		kDefFlag_Inherit = 0x4,
		kDefFlag_RandomDirection = 0x8
	};

	const unsigned int kDoneFill = 0xCACACACA;

	// a hue, saturation and brightness (and alpha) turned to a colour from the palette, in place.
	// The name is a guess
	void PaletteColour(float* hsv)
	{
		const unsigned int rgb = hsv_table[static_cast<int>(hsv[0] * 256.0f) & 0xFF];
		const float saturation = hsv[1];
		const float brightness = hsv[2];
		const float grey = 1.0f - saturation;
		const float blue = (static_cast<float>((rgb >> 16) & 0xFF) / 255.0f * saturation + grey) * brightness;
		hsv[0] = (static_cast<float>(rgb & 0xFF) / 255.0f * saturation + grey) * brightness;
		hsv[1] = brightness * (static_cast<float>((rgb >> 8) & 0xFF) / 255.0f * saturation + grey);
		hsv[2] = blue;
	}
}

unsigned int SLP::EmitterSpawn_Basic_ThreadFunc_Platform(void* data)
{
	using namespace SlSimdMath;
	SlParticleSpawnTaskData& task = *static_cast<SlParticleSpawnTaskData*>(data);
	const SlParticleSpawnEvent& event = *task.m_pEvent;
	unsigned int random = task.m_random;
	const SlInstanceParticleEmitter* const emitter = event.m_pEmitter;
	const SlDefinitionParticleEmitter* const definition = emitter->m_pDefinition;
	SlParticleContainer* const eventContainer = event.m_pContainer;
	if (definition == 0)
	{
		task.m_pEvent = reinterpret_cast<SlParticleSpawnEvent*>(static_cast<size_t>(kDoneFill));
		task.m_random = kDoneFill;
		return 0;
	}
	if (emitter->m_pSystem == 0)
	{
		return 0;
	}
	if (event.m_granted == 0 || eventContainer == 0)
	{
		task.m_pEvent = reinterpret_cast<SlParticleSpawnEvent*>(static_cast<size_t>(kDoneFill));
		task.m_random = kDoneFill;
		return 0;
	}
	const SlParticleStyle* const style = definition->m_pStyle;
	const SpawnParams& spawn = definition->m_spawnParams;
	SlParticleContainer* container = emitter->m_pStyle;
	if (container == 0)
	{
		if (eventContainer->m_pStyle != definition->m_pStyle)
		{
			task.m_pEvent = reinterpret_cast<SlParticleSpawnEvent*>(static_cast<size_t>(kDoneFill));
			task.m_random = kDoneFill;
			return 1;
		}
		container = eventContainer;
	}
	SlParticleContainerBuffer& buffer = container->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()];
	if (buffer.m_streams[kStream_Age] == 0)
	{
		task.m_pEvent = reinterpret_cast<SlParticleSpawnEvent*>(static_cast<size_t>(kDoneFill));
		task.m_random = kDoneFill;
		return 1;
	}
	const SlMatrix4& world = event.m_world;

	for (Vec4* age = buffer.m_streams[kStream_Age] + event.m_first, *end = age + event.m_granted; age != end; ++age)
	{
		const float a = SlParticleTable::ms_RandomTableF32[random & 0x1FF];
		const float b = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
		random += 2;
		const float life = (style->m_lifetimeRandom * a + style->m_lifetime) * emitter->m_fLifeMul;
		const float born = static_cast<float>(SlClock::ms_uiLogicTicks);
		SlVec(0.0f, life, born, b * 256.0f).Store(*age);
	}

	if (style->m_lockScaleAxes)
	{
		for (Vec4* size = buffer.m_streams[kStream_Size] + event.m_first, *end = size + event.m_granted; size != end; ++size)
		{
			(SlVec::Splat(SlParticleTable::ms_RandomTableF32[random & 0x1FF]) * style->m_scaleRandom + style->m_scale).Store(*size);
			(SlVec(*size) * SlVec(emitter->m_scaleMul)).Store(*size);
			++random;
		}
	}
	else
	{
		for (Vec4* size = buffer.m_streams[kStream_Size] + event.m_first, *end = size + event.m_granted; size != end; ++size)
		{
			const float a = SlParticleTable::ms_RandomTableF32[random & 0x1FF];
			const float b = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
			random += 2;
			(SlVec(a, b, 0.0f, 0.0f) * style->m_scaleRandom + style->m_scale).Store(*size);
			(SlVec(*size) * SlVec(emitter->m_scaleMul)).Store(*size);
		}
	}
	for (Vec4* scale = buffer.m_streams[kStream_Scale] + event.m_first, *end = scale + event.m_granted; scale != end; ++scale)
	{
		SlVec(1.0f, 1.0f, 1.0f, 1.0f).Store(*scale);
	}

	// the position (and the velocity out of the shape) by the shape, in the event's transform
	switch (spawn.m_shape)
	{
	case SlParticleEmitterSpawnParams::Shape_Default: // a box
		if ((spawn.m_flags & kDefFlag_VelocityOut) != 0)
		{
			Vec4* velocity = buffer.m_streams[kStream_Velocity] + event.m_first;
			for (Vec4* position = buffer.m_streams[kStream_Position] + event.m_first, *end = position + event.m_granted; position != end; ++position, ++velocity)
			{
				const float w = SlParticleTable::ms_RandomTableF32[random & 0x1FF];
				const float x = static_cast<float>(rand() % 4096) * 0.00024414062f;
				const float y = static_cast<float>(rand() % 4096) * 0.00024414062f;
				const float z = static_cast<float>(rand() % 4096) * 0.00024414062f;
				const float s = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
				const float spin = SlParticleTable::ms_RandomTableF32[(random + 2) & 0x1FF];
				random += 3;
				const SlVec local = SlVec(x, y, z, w) * spawn.m_positionAngleRandom + spawn.m_positionAngle;
				const SlVec speed = SlVec(s, s, s, spin) * spawn.m_velocitySpinRandom + spawn.m_velocitySpin;
				local.Store(*velocity);
				const SlVec direction = Normalise3(local);
				direction.Store(*velocity);
				const SlVec v = SetW(direction, SlVec(cOne)) * speed;
				v.Store(*velocity);
				const SlVec turned = SetW(TransformNormal(v, world), speed);
				turned.Store(*velocity);
				(turned * emitter->m_velocityMul).Store(*velocity);
				SetW(TransformPoint(local, world), local).Store(*position);
			}
		}
		else
		{
			for (Vec4* position = buffer.m_streams[kStream_Position] + event.m_first, *end = position + event.m_granted; position != end; ++position)
			{
				const float w = SlParticleTable::ms_RandomTableF32[random & 0x1FF];
				++random;
				const float x = static_cast<float>(rand() % 4096) * 0.00024414062f;
				const float y = static_cast<float>(rand() % 4096) * 0.00024414062f;
				const float z = static_cast<float>(rand() % 4096) * 0.00024414062f;
				const SlVec local = SlVec(x, y, z, w) * spawn.m_positionAngleRandom + spawn.m_positionAngle;
				SetW(TransformPoint(local, world), local).Store(*position);
			}
		}
		break;
	case SlParticleEmitterSpawnParams::Shape_Eliptical: // a sphere (or the part of it the angle ranges allow), from the inner radius fraction out
	{
		const bool partial = spawn.m_radialSize < 1.0f || spawn.m_polarSize < 1.0f;
		if ((spawn.m_flags & kDefFlag_VelocityOut) != 0)
		{
			Vec4* velocity = buffer.m_streams[kStream_Velocity] + event.m_first;
			for (Vec4* position = buffer.m_streams[kStream_Position] + event.m_first, *end = position + event.m_granted; position != end; ++position, ++velocity)
			{
				SlVec direction;
				if (!partial)
				{
					const float x = SlParticleTable::ms_RandomTableF32[random & 0x1FF];
					const float y = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
					const float z = SlParticleTable::ms_RandomTableF32[(random + 2) & 0x1FF];
					random += 3;
					direction = Normalise3(SlVec(x, y, z, 0.5f) * SlVec(2.0f, 2.0f, 2.0f, 2.0f) + SlVec(-1.0f, -1.0f, -1.0f, -1.0f));
				}
				else
				{
					const float a = SlParticleTable::ms_RandomTableF32[random & 0x1FF];
					const float b = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
					random += 2;
					const float theta = (spawn.m_radialSize * a + spawn.m_radialStart) * kTwoPi;
					const float phi = (spawn.m_polarSize * b + spawn.m_polarStart) * kPi;
					const float sinPhi = sinf(phi);
					const float x = sinf(theta) * sinPhi;
					const float y = cosf(phi);
					const float z = cosf(theta) * sinPhi;
					direction = SlVec(x, y, z, 0.0f);
				}
				const SlVec n = Normalise3(direction);
				const float inner = spawn.m_radiusA;
				const float radius = (1.0f - inner) * SlParticleTable::ms_RandomTableF32[random & 0x1FF] + inner;
				const float w = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
				const float s = SlParticleTable::ms_RandomTableF32[(random + 2) & 0x1FF];
				const float spin = SlParticleTable::ms_RandomTableF32[(random + 3) & 0x1FF];
				random += 4;
				const SlVec local = SetW(n * SlVec::Splat(radius) * SlVec(0.5f, 0.5f, 0.5f, 0.5f) + SlVec(0.5f, 0.5f, 0.5f, 0.5f), SlVec::Splat(w))
					* spawn.m_positionAngleRandom + spawn.m_positionAngle;
				const SlVec speed = SlVec(s, s, s, spin) * spawn.m_velocitySpinRandom + spawn.m_velocitySpin;
				local.Store(*velocity);
				const SlVec v = Normalise3(local) * speed;
				v.Store(*velocity);
				const SlVec turned = SetW(TransformNormal(v, world), speed);
				turned.Store(*velocity);
				(turned * emitter->m_velocityMul).Store(*velocity);
				SetW(TransformPoint(local, world), local).Store(*position);
			}
		}
		else
		{
			for (Vec4* position = buffer.m_streams[kStream_Position] + event.m_first, *end = position + event.m_granted; position != end; ++position)
			{
				SlVec direction;
				if (!partial)
				{
					const float x = SlParticleTable::ms_RandomTableF32[random & 0x1FF];
					const float y = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
					const float z = SlParticleTable::ms_RandomTableF32[(random + 2) & 0x1FF];
					random += 3;
					direction = Normalise3(SlVec(x, y, z, 0.5f) * SlVec(2.0f, 2.0f, 2.0f, 2.0f) + SlVec(-1.0f, -1.0f, -1.0f, -1.0f));
				}
				else
				{
					const float a = SlParticleTable::ms_RandomTableF32[random & 0x1FF];
					const float b = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
					random += 2;
					const float theta = (spawn.m_radialSize * a + spawn.m_radialStart) * kTwoPi;
					const float phi = (spawn.m_polarSize * b + spawn.m_polarStart) * kPi;
					const float sinPhi = sinf(phi);
					const float x = sinf(theta) * sinPhi;
					const float y = cosf(phi);
					const float z = cosf(theta) * sinPhi;
					direction = SlVec(x, y, z, 0.0f);
				}
				const float inner = spawn.m_radiusA;
				const float radius = (1.0f - inner) * SlParticleTable::ms_RandomTableF32[random & 0x1FF] + inner;
				const float w = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
				random += 2;
				const SlVec local = SetW(SlVec::Splat(radius) * direction * SlVec(0.5f, 0.5f, 0.5f, 0.5f) + SlVec(0.5f, 0.5f, 0.5f, 0.5f), SlVec::Splat(w))
					* spawn.m_positionAngleRandom + spawn.m_positionAngle;
				SetW(TransformPoint(local, world), local).Store(*position);
			}
		}
		break;
	}
	case SlParticleEmitterSpawnParams::Shape_BoxFrameXY: // the edge of a square: one axis at 0 or 1, the other along it
		if ((spawn.m_flags & kDefFlag_VelocityOut) == 0)
		{
			for (Vec4* position = buffer.m_streams[kStream_Position] + event.m_first, *end = position + event.m_granted; position != end; ++position)
			{
				const float a = SlParticleTable::ms_RandomTableF32[random & 0x1FF];
				const float b = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
				const float side = (SlParticleTable::ms_RandomTableInt[(random + 2) & 0x1FF] & 1) != 0 ? 1.0f : 0.0f;
				const float w = SlParticleTable::ms_RandomTableF32[(random + 3) & 0x1FF];
				random += 4;
				float u = a;
				float v = side;
				if (fabsf(b) < fabsf(a))
				{
					u = side;
					v = b;
				}
				const SlVec local = SlVec(u, v, 0.0f, w) * spawn.m_positionAngleRandom + spawn.m_positionAngle;
				SetW(TransformPoint(local, world), local).Store(*position);
			}
		}
		else
		{
			Vec4* velocity = buffer.m_streams[kStream_Velocity] + event.m_first;
			for (Vec4* position = buffer.m_streams[kStream_Position] + event.m_first, *end = position + event.m_granted; position != end; ++position, ++velocity)
			{
				const float a = SlParticleTable::ms_RandomTableF32[random & 0x1FF];
				const float b = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF];
				const float side = (SlParticleTable::ms_RandomTableInt[(random + 2) & 0x1FF] & 1) != 0 ? 1.0f : 0.0f;
				const float w = SlParticleTable::ms_RandomTableF32[(random + 3) & 0x1FF];
				float u = a;
				float v = side;
				if (fabsf(b) < fabsf(a))
				{
					u = side;
					v = b;
				}
				const SlVec local = SlVec(u, v, 0.0f, w) * spawn.m_positionAngleRandom + spawn.m_positionAngle;
				const float s = SlParticleTable::ms_RandomTableF32[(random + 4) & 0x1FF];
				const float spin = SlParticleTable::ms_RandomTableF32[(random + 5) & 0x1FF];
				random += 6;
				const SlVec speed = SlVec(s, s, s, spin) * spawn.m_velocitySpinRandom + spawn.m_velocitySpin;
				local.Store(*velocity);
				const SlVec direction = Normalise3(local);
				direction.Store(*velocity);
				const SlVec out = SetW(direction, SlVec(cOne)) * speed;
				out.Store(*velocity);
				const SlVec turned = SetW(TransformNormal(out, world), speed);
				turned.Store(*velocity);
				(turned * emitter->m_velocityMul).Store(*velocity);
				SetW(TransformPoint(local, world), local).Store(*position);
			}
		}
		break;
	default:
		break;
	}

	// the velocity when it does not come from the shape: a random vector, or a random direction
	if ((spawn.m_flags & kDefFlag_VelocityOut) == 0)
	{
		if ((spawn.m_flags & kDefFlag_RandomDirection) == 0)
		{
			for (Vec4* velocity = buffer.m_streams[kStream_Velocity] + event.m_first, *end = velocity + event.m_granted; velocity != end; ++velocity)
			{
				const SlVec v = SlVec(&SlParticleTable::ms_RandomTableF32[(random * 4) & 0x7F]) * spawn.m_velocitySpinRandom + spawn.m_velocitySpin;
				++random;
				const SlVec turned = SetW(TransformNormal(v, world), v);
				turned.Store(*velocity);
				(turned * emitter->m_velocityMul).Store(*velocity);
			}
		}
		else
		{
			for (Vec4* velocity = buffer.m_streams[kStream_Velocity] + event.m_first, *end = velocity + event.m_granted; velocity != end; ++velocity)
			{
				const float theta = SlParticleTable::ms_RandomTableF32[random & 0x1FF] * kTwoPi;
				const float phi = SlParticleTable::ms_RandomTableF32[(random + 1) & 0x1FF] * kPi;
				const float sinPhi = sinf(phi);
				const SlVec direction = SlVec(sinf(theta), cosf(phi), cosf(theta), 0.0f) * SlVec(sinPhi, 1.0f, sinPhi, 0.0f);
				const float spin = SlParticleTable::ms_RandomTableF32[(random + 2) & 0x1FF];
				random += 3;
				const SlVec v = SetW(direction * SlVec(0.5f, 0.5f, 0.5f, 0.5f) + SlVec(0.5f, 0.5f, 0.5f, 0.5f), SlVec::Splat(spin))
					* spawn.m_velocitySpinRandom + spawn.m_velocitySpin;
				const SlVec turned = SetW(TransformNormal(v, world), v);
				turned.Store(*velocity);
				(turned * emitter->m_velocityMul).Store(*velocity);
			}
		}
	}

	// the emitter's own velocity (its move this frame over the frame time)
	if ((spawn.m_flags & kDefFlag_Inherit) != 0)
	{
		const SlVec move = SetW(SlVec(world.row[3]) - event.m_previousPosition, SlVec(cZero)) / SlVec::Splat(event.m_dt)
			* SlVec::Splat(spawn.m_emitterVelocityMul);
		for (Vec4* velocity = buffer.m_streams[kStream_Velocity] + event.m_first, *end = velocity + event.m_granted; velocity != end; ++velocity)
		{
			(SlVec(*velocity) + move).Store(*velocity);
		}
	}

	// spread along the emitter's path this frame: back towards the previous position and older
	if ((spawn.m_flags & kDefFlag_AlongPath) != 0)
	{
		const float n = static_cast<float>(event.m_granted);
		const float step = 1.0f / n;
		const float ageStep = event.m_dt / n;
		Vec4* const ages = buffer.m_streams[kStream_Age] + event.m_first;
		Vec4* const positions = buffer.m_streams[kStream_Position] + event.m_first;
		Vec4* const velocities = buffer.m_streams[kStream_Velocity] + event.m_first;
		const SlVec back = (SlVec(event.m_previousPosition) - SlVec(world.row[3])) * SlVec::Splat(step);
		const SlVec older(ageStep, 0.0f, 0.0f, 0.0f);
		for (unsigned int i = 1; i < event.m_granted; ++i)
		{
			const SlVec k = SlVec::Splat(static_cast<float>(i));
			(k * back + SlVec(positions[i])).Store(positions[i]);
			(k * older + ages[i]).Store(ages[i]);
			(SplatX(SlVec(ages[i])) * velocities[i] + SlVec(positions[i])).Store(positions[i]);
		}
	}

	if (!style->m_asHsv)
	{
		if (style->m_lockColourChannels)
		{
			for (Vec4* colour = buffer.m_streams[kStream_Colour] + event.m_first, *end = colour + event.m_granted; colour != end; ++colour)
			{
				const SlVec c = SlVec::Splat(SlParticleTable::ms_RandomTableF32[random & 0x1FF]) * style->m_colourRandom + style->m_colour;
				c.Store(*colour);
				(SlVec(emitter->m_colourMul) * c).Store(*colour);
				++random;
			}
		}
		else
		{
			for (Vec4* colour = buffer.m_streams[kStream_Colour] + event.m_first, *end = colour + event.m_granted; colour != end; ++colour)
			{
				const SlVec c = SlVec(&SlParticleTable::ms_RandomTableF32[(random * 4) & 0x7F]) * style->m_colourRandom + style->m_colour;
				c.Store(*colour);
				(SlVec(emitter->m_colourMul) * c).Store(*colour);
				++random;
			}
		}
	}
	else
	{
		if (style->m_lockColourChannels)
		{
			for (Vec4* colour = buffer.m_streams[kStream_Colour] + event.m_first, *end = colour + event.m_granted; colour != end; ++colour)
			{
				__declspec(align(16)) float hsv[4];
				(SlVec::Splat(SlParticleTable::ms_RandomTableF32[random & 0x1FF]) * style->m_colourRandom + style->m_colour).Store(hsv);
				++random;
				PaletteColour(hsv);
				const SlVec c = SlVec::LoadUnaligned(hsv);
				c.Store(*colour);
				(c * SlVec(emitter->m_colourMul)).Store(*colour);
			}
		}
		else
		{
			for (Vec4* colour = buffer.m_streams[kStream_Colour] + event.m_first, *end = colour + event.m_granted; colour != end; ++colour)
			{
				__declspec(align(16)) float hsv[4];
				(SlVec(&SlParticleTable::ms_RandomTableF32[(random * 4) & 0x7F]) * style->m_colourRandom + style->m_colour).Store(hsv);
				++random;
				PaletteColour(hsv);
				const SlVec c = SlVec::LoadUnaligned(hsv);
				c.Store(*colour);
				(c * SlVec(emitter->m_colourMul)).Store(*colour);
			}
		}
	}
	for (Vec4* colourScale = buffer.m_streams[kStream_ColourScale] + event.m_first, *end = colourScale + event.m_granted; colourScale != end; ++colourScale)
	{
		SlVec(1.0f, 1.0f, 1.0f, 1.0f).Store(*colourScale);
	}

	const SlParticleStyleParams& params = style->m_params;
	switch (params.m_uvMode)
	{
	case SlParticleUVMode_Static:
		for (Vec4* rect = buffer.m_streams[kStream_TexRect] + event.m_first, *end = rect + event.m_granted; rect != end; ++rect)
		{
			*rect = params.m_uvTilesRect;
		}
		break;
	case SlParticleUVMode_Random:
	case SlParticleUVMode_PerFrameRandom:
	{
		const unsigned int frames = params.m_numTilesY * params.m_numTilesX;
		if (frames != 0)
		{
			if (frames > 1)
			{
				const float width = 1.0f / params.m_numTilesX;
				const float height = 1.0f / params.m_numTilesY;
				const SlVec cell(width, height, width, height);
				const Vec4& tiles = params.m_uvTilesRect;
				const SlVec origin(tiles.X(), tiles.Y(), 0.0f, 0.0f);
				const SlVec extent(tiles.Z(), tiles.W(), tiles.Z(), tiles.W());
				for (Vec4* rect = buffer.m_streams[kStream_TexRect] + event.m_first, *end = rect + event.m_granted; rect != end; ++rect)
				{
					const unsigned int frame = SlParticleTable::ms_RandomTableInt[random & 0x1FF] % frames;
					++random;
					const unsigned int column = frame % params.m_numTilesX;
					const unsigned int row = frame / params.m_numTilesX;
					(SlVec(static_cast<float>(column), static_cast<float>(row), 1.0f, 1.0f) * cell * extent + origin).Store(*rect);
				}
			}
			else
			{
				for (Vec4* rect = buffer.m_streams[kStream_TexRect] + event.m_first, *end = rect + event.m_granted; rect != end; ++rect)
				{
					*rect = params.m_uvTilesRect;
				}
			}
		}
		break;
	}
	case SlParticleUVMode_Lifetime:
	case SlParticleUVMode_Bounce:
		if (params.m_numTilesY * params.m_numTilesX != 0)
		{
			const Vec4& tiles = params.m_uvTilesRect;
			const SlVec first(tiles.X(), tiles.Y(), tiles.Z() / params.m_numTilesX, tiles.W() / params.m_numTilesY);
			for (Vec4* rect = buffer.m_streams[kStream_TexRect] + event.m_first, *end = rect + event.m_granted; rect != end; ++rect)
			{
				first.Store(*rect);
			}
		}
		break;
	default:
		break;
	}
	// the texture offset
	if (spawn.m_offsetU != 0.0f || spawn.m_offsetV != 0.0f || emitter->m_fOffsetU != 0.0f || emitter->m_fOffsetV != 0.0f)
	{
		const SlVec offset(emitter->m_fOffsetU + spawn.m_offsetU, spawn.m_offsetV + emitter->m_fOffsetV, 0.0f, 0.0f);
		for (Vec4* rect = buffer.m_streams[kStream_TexRect] + event.m_first, *end = rect + event.m_granted; rect != end; ++rect)
		{
			(offset + SlVec(*rect)).Store(*rect);
		}
	}

	// the fades' starting values (the full fades when the particles are spread along the path)
	if ((spawn.m_flags & kDefFlag_AlongPath) == 0)
	{
		const int alphaMode = params.m_alphaMode;
		if (alphaMode == SlParticleFadeMode_LinearIn || alphaMode == SlParticleFadeMode_SCurveIn || alphaMode == SlParticleFadeMode_WaveInOut)
		{
			for (Vec4* colourScale = buffer.m_streams[kStream_ColourScale] + event.m_first, *end = colourScale + event.m_granted; colourScale != end; ++colourScale)
			{
				(SlVec(1.0f, 1.0f, 1.0f, params.m_alphaFadeValA) * SlVec(*colourScale)).Store(*colourScale);
			}
		}
		else if (alphaMode == SlParticleFadeMode_LinearOut || alphaMode == SlParticleFadeMode_SCurveOut || alphaMode == SlParticleFadeMode_WaveOutIn)
		{
			for (Vec4* colourScale = buffer.m_streams[kStream_ColourScale] + event.m_first, *end = colourScale + event.m_granted; colourScale != end; ++colourScale)
			{
				(SlVec(1.0f, 1.0f, 1.0f, params.m_alphaFadeValB) * SlVec(*colourScale)).Store(*colourScale);
			}
		}
		else if (alphaMode == SlParticleFadeMode_ZeroABZero)
		{
			for (Vec4* colourScale = buffer.m_streams[kStream_ColourScale] + event.m_first, *end = colourScale + event.m_granted; colourScale != end; ++colourScale)
			{
				SetW(SlVec(*colourScale), SlVec(cZero)).Store(*colourScale);
			}
		}
		const int scaleMode = params.m_scaleMode;
		Vec4* const scales = buffer.m_streams[kStream_Scale] + event.m_first;
		Vec4* const scalesEnd = scales + event.m_granted;
		if (scaleMode == SlParticleFadeMode_LinearIn || scaleMode == SlParticleFadeMode_SCurveIn || scaleMode == SlParticleFadeMode_WaveInOut)
		{
			for (Vec4* scale = scales; scale != scalesEnd; ++scale)
			{
				(SlVec::Splat(params.m_scaleFadeValA) * *scale).Store(*scale);
			}
		}
		else if (scaleMode == SlParticleFadeMode_LinearOut || scaleMode == SlParticleFadeMode_SCurveOut || scaleMode == SlParticleFadeMode_WaveOutIn)
		{
			for (Vec4* scale = scales; scale != scalesEnd; ++scale)
			{
				(SlVec::Splat(params.m_scaleFadeValB) * *scale).Store(*scale);
			}
		}
		else if (scaleMode == SlParticleFadeMode_ZeroABZero)
		{
			for (Vec4* scale = scales; scale != scalesEnd; ++scale)
			{
				SlVec::Zero().Store(*scale);
			}
		}
	}
	else
	{
		SLP::PerformScaleAndAlphaFade(*style, buffer, event.m_first, event.m_granted);
	}
	SLP::PerformScaleAndAlphaNoise(*style, buffer, event.m_first, event.m_granted);
	SLP::PerformScaleAndAlphaRamps(*style, buffer, event.m_first, event.m_granted);
	task.m_pEvent = reinterpret_cast<SlParticleSpawnEvent*>(static_cast<size_t>(kDoneFill));
	task.m_random = kDoneFill;
	return 0;
}
