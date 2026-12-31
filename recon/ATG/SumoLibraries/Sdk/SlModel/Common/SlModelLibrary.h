#pragma once

class SlPvsData;
class SlLight;
class SlRenderContext;
namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

class SlModelLibrary
{
public:
	// the SlRenderContext constant buffer slots SetupContext creates and binds (Guessed: the names)
	enum
	{
		kSlot_World = 4,
		kSlot_View = 5,
		kSlot_Lighting = 6,
		kSlot_Extra = 7
	};
	// the lights the lighting buffer has room for (SetLight's index)
	enum { kMaxLights = 8 };

	static void Init(SlRenderContext& context, void*);  // 0x0041F2C0
	static void SetupContext(SlRenderContext& context);  // 0x0041F2E0
	static void Shutdown(SlRenderContext& context);  // 0x00420140
	static void SetWorldMatrix(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix);  // 0x004201E0
	static void SetViewMatrix(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix);  // 0x00420550
	static void SetTime(SlRenderContext& context, float time);  // 0x00420C50
	static void SetProjectionMatrix(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix);  // 0x00420C80
	static void SetFogParams(SlRenderContext& context, const SlSimdMath::SlVector4& params);  // 0x00421070
	static void SetFogColour(SlRenderContext& context, const SlSimdMath::SlVector4& colour);  // 0x00421100
	static void SetLight(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix, unsigned int index, SlLight* light);  // 0x00421190
	static void SetAmbient(SlRenderContext& context, const SlSimdMath::SlVector4& colour);  // 0x00421330
	static void SetInverseToneMappingMul(SlRenderContext& context, float scale);  // 0x004213C0
	static void SetGroundFogParams(SlRenderContext& context, float a, float b, float c);  // 0x00421400
	static SlPvsData* m_pActivePvs;  // 0x00E9A468
};

void SlMatrix4_StoreTransposed3x4(float* out, const SlSimdMath::SlMatrix4& matrix);  // 0x004214D0
void SlMatrix4_StoreTransposed(float* out, const SlSimdMath::SlMatrix4& matrix);  // 0x004215A0
void SlFrustum_FromMatrix(const SlSimdMath::SlMatrix4& matrix, SlSimdMath::SlMatrix4& planes);  // 0x004216F0

template <class T>
class SlResPtr;
class SlVertexStream;
extern SlResPtr<SlVertexStream> g_SlModelLibrary_instanceStream;  // 0x00EBEED0 the shared dynamic vertices (the instance stream, SlModelLibrary.cpp)
