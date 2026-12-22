// The model library's state lives in the render context: the world, view and projection matrices, the view's inverse
// (its last row the view position), their products and the frustums. Four constant buffers carry it to the shaders,
// each bound in its constant slot: the world (slot 4), the view (slot 5), the lighting (slot 6) and a fourth (slot 7).
#include "SlMemory/Common/SlMemory.h"
#include "SlModelLibrary.h"
#include "SlSceneManager/Common/SlUpscaling.h"
#include "SlModelRegistration.h"
#include "SlRender/Common/SlLight.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlRender/Common/SlIndexStream.h"
#include <math.h>
#include <new>
#include <string.h>

SlResPtr<SlConstantBuffer> SlConstantBuffer_Create();

SlResPtr<SlVertexStream> g_SlModelLibrary_instanceStream;  // 0x00EBEED0 the shared dynamic vertices (the instance stream), released at exit

// 0x400 vertices of 0x30 bytes each, dynamic.
void SlModelLibrary_InitSharedVertexBuffer(SlRenderContext& context)
{
	SlVertexStreamCreationParams params;
	params.vertexCount = 1024;
	params.stride = 48;
	g_SlModelLibrary_instanceStream = SlVertexStream_Create();
	g_SlModelLibrary_instanceStream->Create(context, &params);
}

namespace
{
	using SlSimdMath::SlMatrix4;
	using SlSimdMath::SlVector4;

	// four floats of the buffer from a vector.
	// The name is a guess
	void Copy4(float* to, const SlVector4& from)
	{
		to[0] = from.X();
		to[1] = from.Y();
		to[2] = from.Z();
		to[3] = from.W();
	}
}

void SlModelLibrary::Init(SlRenderContext& context, void*)
{
	SlModelRegistration::Init(context);
	SlModelLibrary_InitSharedVertexBuffer(context);
	SetupContext(context);
}

void SlModelLibrary::SetupContext(SlRenderContext& context)
{
	using namespace SlSimdMath;
	// the default camera from the matrix stack
	SlMatrixStack::PushMatrix();
	SlMatrixStack::PerspectiveRH(0.72025f, 1.7777778f, 1.0f, 100000.0f, 0.0f, 0.0f);
	SlMatrixStack::GetMatrix(&context.m_projection);
	const SlVector4 eye = SlVec(0.0f, 0.0f, 10.0f, 1.0f);
	const SlVector4 target = SlVec(0.0f, 0.0f, 0.0f, 1.0f);
	const SlVector4 up = SlVec(0.0f, 1.0f, 0.0f, 0.0f);
	SlMatrixStack::LookAtRH(eye, target, up);
	SlMatrixStack::GetMatrix(&context.m_view);
	SlMatrixStack::PopMatrix();
	SlMat::Identity().Store(context.m_world);
	InverseAffine(context.m_inverseView, SlMat(context.m_view));
	Multiply(context.m_world, SlMat(context.m_view)).Store(context.m_worldView);
	Multiply(context.m_view, SlMat(context.m_projection)).Store(context.m_viewProjection);
	Multiply(context.m_worldView, SlMat(context.m_projection)).Store(context.m_worldViewProjection);
	SlFrustum_FromMatrix(context.m_viewProjection, context.m_vpFrustum);
	SlFrustum_FromMatrix(context.m_worldViewProjection, context.m_wvpFrustum);
	SlFrustum_FromMatrix(context.m_projection, context.m_projectionFrustum);

	// the default light: the matrix stack turned 135 degrees about x
	SlMatrix4 identity;
	SlMat::Identity().Store(identity);
	SlMatrixStack::PushLoadMatrix(identity);
	SlMatrixStack::RotateX(2.3550000f);
	SlMatrix4 light;
	SlMatrixStack::GetMatrix(&light);
	SlMatrixStack::PopMatrix();
	SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(context.m_fogParams);
	SlVec(1.0f, 1.0f, 1.0f, 1.0f).Store(context.m_fogColour);

	// the world buffer
	context.m_buffers[kSlot_World] = SlConstantBuffer_Create();
	context.m_buffers[kSlot_World]->Initialise(128, 48, SlConstantBufferDescRef());
	float* data = context.m_buffers[kSlot_World]->Lock(context);
	SlMatrix4_StoreTransposed3x4(data, context.m_world);
	context.m_buffers[kSlot_World]->Unlock();

	// the view buffer
	context.m_buffers[kSlot_View] = SlConstantBuffer_Create();
	context.m_buffers[kSlot_View]->Initialise(131, 256, SlConstantBufferDescRef());
	data = context.m_buffers[kSlot_View]->Lock(context);
	SlMatrix4_StoreTransposed3x4(data, context.m_view);
	SlMatrix4_StoreTransposed(data + 12, context.m_projection);
	SlMatrix4_StoreTransposed(data + 28, context.m_viewProjection);
	SlMatrix4_StoreTransposed3x4(data + 44, context.m_inverseView);
	Copy4(data + 56, context.m_inverseView.row[3]);
	data[59] = 0.0f;
	data[60] = 1.0f;
	data[61] = 0.0f;
	data[62] = -500.0f;
	data[63] = 0.0f;
	SlVec(0.0f, -500.0f, 0.0f, 0.0f).Store(context.m_groundFog);
	context.m_buffers[kSlot_View]->Unlock();

	// the lighting buffer: fog, an ambient of half grey, the default light
	context.m_buffers[kSlot_Lighting] = SlConstantBuffer_Create();
	context.m_buffers[kSlot_Lighting]->Initialise(147, 688, SlConstantBufferDescRef());
	data = context.m_buffers[kSlot_Lighting]->Lock(context);
	Copy4(data, context.m_fogParams);
	Copy4(data + 4, context.m_fogColour);
	const SlVector4 ambient = SlVec(0.5f, 0.5f, 0.5f, 1.0f);
	Copy4(data + 8, ambient);
	Copy4(data + 12, light.row[2]);
	Copy4(data + 16, light.row[3]);
	const SlVector4 colour = SlVec(1.0f, 1.0f, 1.0f, 1.0f);
	Copy4(data + 20, colour);
	const SlVector4 range = SlVec(100.0f, 100.0f, 1.0f, 1.0f);
	Copy4(data + 24, range);
	const SlVector4 cone = SlVec(-1.0f, 1.0f, 1.0f, 1.0f);
	Copy4(data + 28, cone);
	context.m_buffers[kSlot_Lighting]->Unlock();

	// the fourth buffer
	context.m_buffers[kSlot_Extra] = SlConstantBuffer_Create();
	context.m_buffers[kSlot_Extra]->Initialise(190, 336, SlConstantBufferDescRef());

	SlRenderer::SetConstantBuffer(context, kSlot_World, context.m_buffers[kSlot_World].Get());
	SlRenderer::SetConstantBuffer(context, kSlot_View, context.m_buffers[kSlot_View].Get());
	SlRenderer::SetConstantBuffer(context, kSlot_Lighting, context.m_buffers[kSlot_Lighting].Get());
	SlRenderer::SetConstantBuffer(context, kSlot_Extra, context.m_buffers[kSlot_Extra].Get());
}

void SlModelLibrary::Shutdown(SlRenderContext& context)
{
	for (int i = 0; i < 8; ++i)
	{
		context.m_buffers[i].Reset();
	}
}

void SlModelLibrary::SetWorldMatrix(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix)
{
	SlSimdMath::SlMat(matrix).Store(context.m_world);
	SlSimdMath::Multiply(context.m_world, SlSimdMath::SlMat(context.m_view)).Store(context.m_worldView);
	SlSimdMath::Multiply(context.m_worldView, SlSimdMath::SlMat(context.m_projection)).Store(context.m_worldViewProjection);
	SlFrustum_FromMatrix(context.m_worldViewProjection, context.m_wvpFrustum);
	float* const data = context.m_buffers[kSlot_World]->Lock(context);
	SlMatrix4_StoreTransposed3x4(data, matrix);
	context.m_buffers[kSlot_World]->Unlock();
	SlRenderer::SetConstantBuffer(context, kSlot_World, context.m_buffers[kSlot_World].Get());
}

void SlModelLibrary::SetViewMatrix(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix)
{
	SlSimdMath::SlMat(matrix).Store(context.m_view);
	SlSimdMath::InverseAffine(context.m_inverseView, SlSimdMath::SlMat(context.m_view));
	SlSimdMath::Multiply(context.m_world, SlSimdMath::SlMat(context.m_view)).Store(context.m_worldView);
	SlSimdMath::Multiply(context.m_view, SlSimdMath::SlMat(context.m_projection)).Store(context.m_viewProjection);
	SlSimdMath::Multiply(context.m_worldView, SlSimdMath::SlMat(context.m_projection)).Store(context.m_worldViewProjection);
	SlFrustum_FromMatrix(context.m_worldViewProjection, context.m_wvpFrustum);
	SlFrustum_FromMatrix(context.m_viewProjection, context.m_vpFrustum);
	float* const data = context.m_buffers[kSlot_View]->Lock(context);
	SlMatrix4_StoreTransposed3x4(data, matrix);
	SlMatrix4_StoreTransposed(data + 28, context.m_viewProjection);
	SlMatrix4_StoreTransposed3x4(data + 44, context.m_inverseView);
	// the view position's w is the time (SetTime)
	const float time = data[59];
	Copy4(data + 56, context.m_inverseView.row[3]);
	data[59] = time;
	context.m_buffers[kSlot_View]->Unlock();
	SlRenderer::SetConstantBuffer(context, kSlot_View, context.m_buffers[kSlot_View].Get());
}

// The time: the view position's w in the view constant buffer (not bound again).
void SlModelLibrary::SetTime(SlRenderContext& context, float time)
{
	float* const data = context.m_buffers[kSlot_View]->Lock(context);
	data[59] = time;
	context.m_buffers[kSlot_View]->Unlock();
}

void SlModelLibrary::SetProjectionMatrix(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix)
{
	SlSimdMath::SlMat(matrix).Store(context.m_projection);
	SlUpscaling::Jitter(context.m_projection);  // not from the original game
	SlSimdMath::Multiply(context.m_view, SlSimdMath::SlMat(context.m_projection)).Store(context.m_viewProjection);
	SlSimdMath::Multiply(context.m_worldView, SlSimdMath::SlMat(context.m_projection)).Store(context.m_worldViewProjection);
	SlFrustum_FromMatrix(context.m_worldViewProjection, context.m_wvpFrustum);
	SlFrustum_FromMatrix(context.m_viewProjection, context.m_vpFrustum);
	SlFrustum_FromMatrix(context.m_projection, context.m_projectionFrustum);
	// only the view-projection goes to the buffer: its projection rows keep SetupContext's default
	float* const data = context.m_buffers[kSlot_View]->Lock(context);
	SlMatrix4_StoreTransposed(data + 28, context.m_viewProjection);
	context.m_buffers[kSlot_View]->Unlock();
	SlRenderer::SetConstantBuffer(context, kSlot_View, context.m_buffers[kSlot_View].Get());
}

void SlModelLibrary::SetFogParams(SlRenderContext& context, const SlSimdMath::SlVector4& params)
{
	context.m_fogParams = params;
	Copy4(context.m_buffers[kSlot_Lighting]->Lock(context), params);
	context.m_buffers[kSlot_Lighting]->Unlock();
	SlRenderer::SetConstantBuffer(context, kSlot_Lighting, context.m_buffers[kSlot_Lighting].Get());
}

void SlModelLibrary::SetFogColour(SlRenderContext& context, const SlSimdMath::SlVector4& colour)
{
	context.m_fogColour = colour;
	Copy4(context.m_buffers[kSlot_Lighting]->Lock(context) + 4, colour);
	context.m_buffers[kSlot_Lighting]->Unlock();
	SlRenderer::SetConstantBuffer(context, kSlot_Lighting, context.m_buffers[kSlot_Lighting].Get());
}

void SlModelLibrary::SetLight(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix, unsigned int index, SlLight* light)
{
	using namespace SlSimdMath;
	float* const data = context.m_buffers[kSlot_Lighting]->Lock(context);
	const unsigned int first = index * 20;
	const SlVector4 direction = Normalise3(SlVec(matrix.row[2]));
	Copy4(&data[first + 12], direction);
	Copy4(&data[first + 16], matrix.row[3]);
	Copy4(&data[first + 20], light->m_colour);
	Copy4(&data[first + 24], light->m_params);
	Copy4(&data[first + 28], light->m_params2);
	context.m_buffers[kSlot_Lighting]->Unlock();
	SlRenderer::SetConstantBuffer(context, kSlot_Lighting, context.m_buffers[kSlot_Lighting].Get());
}

void SlModelLibrary::SetAmbient(SlRenderContext& context, const SlSimdMath::SlVector4& colour)
{
	Copy4(context.m_buffers[kSlot_Lighting]->Lock(context) + 8, colour);
	context.m_buffers[kSlot_Lighting]->Unlock();
	SlRenderer::SetConstantBuffer(context, kSlot_Lighting, context.m_buffers[kSlot_Lighting].Get());
}

void SlModelLibrary::SetInverseToneMappingMul(SlRenderContext& context, float scale)
{
	context.m_buffers[kSlot_View]->Lock(context)[60] = scale;
	context.m_buffers[kSlot_View]->Unlock();
	context.m_toneMapping = scale;
}

void SlModelLibrary::SetGroundFogParams(SlRenderContext& context, float a, float b, float c)
{
	float* const data = context.m_buffers[kSlot_View]->Lock(context);
	SlSimdMath::SlVec(a, b, c, 0.0f).Store(context.m_groundFog);
	data[61] = a;
	data[62] = b;
	data[63] = c;
	context.m_buffers[kSlot_View]->Unlock();
}

// The helpers: a counted constant buffer (SlConstantBuffer.h), the matrix stores of the shader
// constants (transposed, the 3x4 one without the last column) and the frustum of a
// view-projection matrix (four side planes, stored transposed: the x of all four, then y, z
// and w).
SlResPtr<SlConstantBuffer> SlConstantBuffer_Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlConstantBuffer), 16);
	return SlResPtr<SlConstantBuffer>(new (memory) SlConstantBuffer());
}

void SlMatrix4_StoreTransposed3x4(float* out, const SlSimdMath::SlMatrix4& matrix)
{
	SlSimdMath::SlMatrix4 transposed;
	SlSimdMath::Transpose(SlSimdMath::SlMat(matrix)).Store(transposed);
	SlSimdMath::SlVector4* const rows = reinterpret_cast<SlSimdMath::SlVector4*>(out);
	rows[0] = transposed.row[0];
	rows[1] = transposed.row[1];
	rows[2] = transposed.row[2];
}

void SlMatrix4_StoreTransposed(float* out, const SlSimdMath::SlMatrix4& matrix)
{
	SlSimdMath::Transpose(SlSimdMath::SlMat(matrix)).Store(*reinterpret_cast<SlSimdMath::SlMatrix4*>(out));
}

// a counted resource freed straight to the render allocator let go: one copy shared by every such SlResPtr (the
// description chunk of a constant buffer among them)
void SlResourcePtr_Release(SlResPtr<SlConstantBufferDescChunk>* resource)
{
	resource->~SlResPtr();
}

void SlFrustum_FromMatrix(const SlSimdMath::SlMatrix4& matrix, SlSimdMath::SlMatrix4& planes)
{
	using namespace SlSimdMath;
	// the left / right / bottom / top planes: column 3 plus or minus columns 0 and 1, each
	// normalised into a row of planes, then planes transposed in place
	const SlMat columns = Transpose(SlMat(matrix));
	Normalise3(columns.r[3] + columns.r[0]).Store(planes.row[0]);
	Normalise3(columns.r[3] - columns.r[0]).Store(planes.row[1]);
	Normalise3(columns.r[3] + columns.r[1]).Store(planes.row[2]);
	Normalise3(columns.r[3] - columns.r[1]).Store(planes.row[3]);
	const SlMat transposed = Transpose(SlMat(planes));
	transposed.r[0].Store(planes.row[0]);
	transposed.r[1].Store(planes.row[1]);
	transposed.r[2].Store(planes.row[2]);
	transposed.r[3].Store(planes.row[3]);
}
