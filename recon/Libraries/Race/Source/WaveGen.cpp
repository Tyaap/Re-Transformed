#include "Libraries/Race/Source/WaveGen.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeGraphNode.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "Libraries/Race/Source/SurfaceWaveSwapNode.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdTrig.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include <float.h>
#include "SlMaths/Common/SlMathsConstants.h"

// The run-time class information accessors of the node classes above: GetManager returns the manager the class' SE_RTTI block points at (when
// set), GetManagerListVisible and Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns the block itself. The blocks
// are statics; each is declared extern below. The g_<Class>_RTTI names are descriptive.
// The sine and cosine of four angles: from the table (the angle times 256 / 2 pi, truncated, the index taken modulo 256; the table is filled on
// first use), or with the flag set by the SIMD polynomials.

class SeMenu;

// the amplitude rate is not a member: the attribute shows this value (read only)
static float s_amplitudeRate = FLT_MAX;  // 0x00B65F34

// the sine and cosine of 256 angles round the circle, filled the first time a splash needs them
struct WaterSinCos
{
	float m_cos;
	float m_sin;
};

WaterSinCos gSinCos[256];                                        // 0x00E99108

bool gFullfat_SinCos;                                                  // 0x00E9A467

// 256 / 2 pi: an angle to a table index (a header-style constant)
static const SlSimdConst::Vec4 kAngleToIndex = { { 40.743664f, 40.743664f, 40.743664f, 40.743664f } };

WaveGenDefinitionNode::WaveGenDefinitionNode()
{
}

SE_RTTI* WaveGenDefinitionNode::GetSE_RTTI() const
{
	return &WaveGenDefinitionNode::m_SE_RTTI;
}

// 0x006961D0 on PC too (the same body as GetSE_RTTI)
SE_RTTI* WaveGenDefinitionNode::GetSE_RTTIPtr() const
{
	return &WaveGenDefinitionNode::m_SE_RTTI;
}

void TidalWaveGenDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

void WaveGenDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0065AC90 folded on PC with SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile
int TidalWaveGenInstanceNode::OnCreatedObjectFromFile()
{
	OnCreate();
	return 1;
}

// 0x0065AC90 folded on PC with SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile
int WaveGenInstanceNode::OnCreatedObjectFromFile()
{
	OnCreate();
	return 1;
}

// 0x00697580 folded on PC with SurfaceWaveSwapInstanceNode::OnCreate
int TidalWaveGenInstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	return 1;
}

// 0x00697580 folded on PC with SurfaceWaveSwapInstanceNode::OnCreate
int WaveGenInstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	return 1;
}

int WaveGenDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WaveGenDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WaveGenDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

WaveGenDefinitionNode::~WaveGenDefinitionNode()
{
}

// The constructor of the wave generator instance: amplitude 1, phase 0, length 10, speed 1, width
// 10, range 20.
WaveGenInstanceNode::WaveGenInstanceNode()
{
	m_definition.m_amplitude = 1.0f;
	m_definition.m_phase = 0.0f;
	m_definition.m_length = 10.0f;
	m_definition.m_width = 10.0f;
	m_definition.m_speed = 1.0f;
	m_definition.m_range = 20.0f;
	m_definition.m_damping = 0.0f;
	m_frequency = 0.0f;
	m_clock = 0.0f;
}

SE_RTTI* WaveGenInstanceNode::GetSE_RTTI() const
{
	return &WaveGenInstanceNode::m_SE_RTTI;
}

// 0x006962E0 on PC too (the same body as GetSE_RTTI)
SE_RTTI* WaveGenInstanceNode::GetSE_RTTIPtr() const
{
	return &WaveGenInstanceNode::m_SE_RTTI;
}

int WaveGenInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int WaveGenInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void WaveGenInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

WaveGenInstanceNode::~WaveGenInstanceNode()
{
}

TidalWaveGenDefinitionNode::TidalWaveGenDefinitionNode()
{
}

SE_RTTI* TidalWaveGenDefinitionNode::GetSE_RTTI() const
{
	return &TidalWaveGenDefinitionNode::m_SE_RTTI;
}

SE_RTTI* TidalWaveGenDefinitionNode::GetSE_RTTIPtr() const
{
	return &TidalWaveGenDefinitionNode::m_SE_RTTI;
}

int TidalWaveGenDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int TidalWaveGenDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void TidalWaveGenDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

TidalWaveGenDefinitionNode::~TidalWaveGenDefinitionNode()
{
}

TidalWaveGenInstanceNode::TidalWaveGenInstanceNode()
{
	m_definition.m_amplitude = 1e+01f;
	m_definition.m_leadingWidth = 3e+01f;
	m_definition.m_trailingWidth = 1e+02f;
	m_definition.m_leadingPow = 2.0f;
	m_definition.m_trailingPow = 2.0f;
	m_definition.m_speed = 3e+01f;
	m_definition.m_attackTime = 5.0f;
	m_definition.m_sustainTime = 2e+01f;
	m_definition.m_decayTime = 5.0f;
	m_definition.m_direction = 0.0f;
	m_frequency = 0.0f;
	m_clock = 0.0f;
}

SE_RTTI* TidalWaveGenInstanceNode::GetSE_RTTI() const
{
	return &TidalWaveGenInstanceNode::m_SE_RTTI;
}

SE_RTTI* TidalWaveGenInstanceNode::GetSE_RTTIPtr() const
{
	return &TidalWaveGenInstanceNode::m_SE_RTTI;
}

int TidalWaveGenInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int TidalWaveGenInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void TidalWaveGenInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

TidalWaveGenInstanceNode::~TidalWaveGenInstanceNode()
{
}

SeManagerBase* WaveGenDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SeManagerBase* WaveGenInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SeManagerBase* TidalWaveGenDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SeManagerBase* TidalWaveGenInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int WaveGenInstanceNode::OnReset()
{
	m_clock = 0.0f;
	m_time = 0.0f;
	return SeGraphNode::OnReset();
}

int TidalWaveGenInstanceNode::OnReset()
{
	m_clock = 0.0f;
	m_time = 0.0f;
	return SeGraphNode::OnReset();
}

void WaveGenInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("InitialAmplitude", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_amplitude, 1, -1, -1, 0);
	attributes->AddChild("InitialRadius", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_phase, 1, -1, -1, 0);
	SeAttribute* const child3 = attributes->AddChild("Width", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_length, 1, -1, -1, 0);
	child3->m_type.m_fStep = 0.01f;
	child3->m_type.m_fScale = 0.1f;
	child3->m_type.m_fMin = 0.1f;
	child3->m_type.m_fMax = 10000.0f;
	SeAttribute* const child4 = attributes->AddChild("FallOff", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_speed, 1, -1, -1, 0);
	child4->m_type.m_fStep = 0.01f;
	child4->m_type.m_fScale = 0.1f;
	child4->m_type.m_fMin = 0.5f;
	child4->m_type.m_fMax = 10000.0f;
	attributes->AddChild("RadiusRate", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_width, 1, -1, -1, 0);
	SeAttribute* const child6 = attributes->AddChild("LifeTime", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_range, 1, -1, -1, 0);
	child6->m_type.m_fStep = 0.1f;
	child6->m_type.m_fScale = 1.0f;
	child6->m_type.m_fMin = 0.001f;
	child6->m_type.m_fMax = 2000.0f;
	SeAttribute* const child7 = attributes->AddChild("DecelerateRate", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_damping, 1, -1, -1, 0);
	child7->m_type.m_fStep = 0.01f;
	child7->m_type.m_fScale = 0.1f;
	child7->m_type.m_fMin = 0.0f;
	child7->m_type.m_fMax = 100.0f;
	attributes->AddChild("Frequency", SeDataType(7, 0, 0x7FFFFFFF), &m_frequency, 1, -1, -1, 0);
	attributes->AddChild("AmplitudeRate", SeDataType(0xA20007, 0, 0x7FFFFFFF), &s_amplitudeRate, 1, -1, -1, 0);
}

void TidalWaveGenInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("Amplitude", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_amplitude, 1, -1, -1, 0);
	attributes->AddChild("LeadingWidth", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_leadingWidth, 1, -1, -1, 0);
	attributes->AddChild("TrailingWidth", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_trailingWidth, 1, -1, -1, 0);
	attributes->AddChild("Speed", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_speed, 1, -1, -1, 0);
	attributes->AddChild("Direction", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_direction, 1, -1, -1, 0);
	attributes->AddChild("AttackTime", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_attackTime, 1, -1, -1, 0);
	attributes->AddChild("SustainTime", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_sustainTime, 1, -1, -1, 0);
	attributes->AddChild("DecayTime", SeDataType(7, 0, 0x7FFFFFFF), &m_definition.m_decayTime, 1, -1, -1, 0);
	attributes->AddChild("LeadingPow", SeDataType(0x40007, 0, 0x7FFFFFFF), &m_definition.m_leadingPow, 1, -1, -1, 0);
	attributes->AddChild("TrailingPow", SeDataType(0x40007, 0, 0x7FFFFFFF), &m_definition.m_trailingPow, 1, -1, -1, 0);
	attributes->AddChild("Frequency", SeDataType(7, 0, 0x7FFFFFFF), &m_frequency, 1, -1, -1, 0);
}

void WaveGenInstanceNode::OnUpdate()
{
	if (m_frequency > 0.0f)
	{
		m_clock = GetLocalTimeStep() + m_clock;
		if (m_frequency <= m_clock)
		{
			WaterManager::ms_pSE_RTTI_SINGLETON->Splash(m_world.row[3], m_definition, 0x100000);
			m_clock = m_clock - m_frequency;
		}
	}
	else
	{
		WaterManager::ms_pSE_RTTI_SINGLETON->Splash(m_world.row[3], m_definition, 0x100000);
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

int SurfaceWaveSwapInstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	return 1;
}

void TidalWaveGenInstanceNode::OnUpdate()
{
	if (m_frequency > 0.0f)
	{
		m_clock = GetLocalTimeStep() + m_clock;
		if (m_frequency <= m_clock)
		{
			WaterManager::ms_pSE_RTTI_SINGLETON->Splash(m_world.row[3], m_definition, 0x100000);
			m_clock = m_clock - m_frequency;
		}
	}
	else
	{
		WaterManager::ms_pSE_RTTI_SINGLETON->Splash(m_world.row[3], m_definition, 0x100000);
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

SePtr<SeInstanceNode > WaveGenDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<WaveGenInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<WaveGenInstanceNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	static_cast<SeDefinitionTransformNode*>(this)->InstanceData(static_cast<SeInstanceTransformNode*>(instance.Get()));
	return SePtr<SeInstanceNode >(instance.Get());
}

SePtr<SeInstanceNode > TidalWaveGenDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<TidalWaveGenInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<TidalWaveGenInstanceNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	static_cast<SeDefinitionTransformNode*>(this)->InstanceData(static_cast<SeInstanceTransformNode*>(instance.Get()));
	return SePtr<SeInstanceNode >(instance.Get());
}

void InitSinCos()
{
	WaterSinCos* entry = gSinCos;
	for (int i = 0; i < 256; ++i, ++entry)
	{
		const float angle = static_cast<float>(i) * (kTwoPi / 256.0f);
		entry->m_sin = sinf(angle);
		entry->m_cos = cosf(angle);
	}
}

void SlVector4_Fast_SetSinCos4(SlSimdMath::SlVector4& sinOut, SlSimdMath::SlVector4& cosOut, const SlSimdMath::SlVector4& angles)
{
	using namespace SlSimdMath;
	if (!gFullfat_SinCos)
	{
		if (gSinCos[0].m_cos == 0.0f)
		{
			InitSinCos();
		}
		__declspec(align(16)) float scaled[4];
		(ConstantAt(&kAngleToIndex) * SlVec(angles)).Store(scaled);
		const int x = static_cast<int>(scaled[0]) & 0xFF;
		const int y = static_cast<int>(scaled[1]) & 0xFF;
		const int z = static_cast<int>(scaled[2]) & 0xFF;
		const int w = static_cast<int>(scaled[3]) & 0xFF;
		SlVec(gSinCos[x].m_sin, gSinCos[y].m_sin, gSinCos[z].m_sin, gSinCos[w].m_sin).Store(sinOut);
		SlVec(gSinCos[x].m_cos, gSinCos[y].m_cos, gSinCos[z].m_cos, gSinCos[w].m_cos).Store(cosOut);
		return;
	}
	Sin(SlVec(angles)).Store(sinOut);
	Cos(SlVec(angles)).Store(cosOut);
}
