#include "SlMemory/Common/SlMemory.h"
#include "SlSceneTaskHelper_Platform.h"
#include "SlRender/Common/SlTexture.h"

#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlStreamLock.h"
#include "SlRender/Common/SlTexture.inl"
#include <malloc.h>
#include <new>
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/PcDx9/SlVertexStream_Platform.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/PcDx9/SlIndexStream_Platform.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlPrimitiveType.h"

// CreateRenderTargets: a texture creation record (0x30 bytes, from the stack) per requested
// target, filled from the scene task's (width, height, format) triples as render targets
// (width, height, format, and a field set to 1), then created together by
// SlTexture_Platform::Create into the given pointers. The last argument is not used here.

void SlSceneTaskHelper_Platform::CreateRenderTargets(SlRenderContext& context, unsigned int count, SlSceneTaskHelper::TextureCreationParams* requests, SlResPtr<SlTexture>* textures, unsigned int)
{
	SlTextureCreationParams* const params = new (_alloca(count * sizeof(SlTextureCreationParams))) SlTextureCreationParams[count];
	for (unsigned int i = 0; i < count; ++i)
	{
		params[i].m_width = requests[i].m_width;
		params[i].m_height = requests[i].m_height;
		params[i].m_format = requests[i].m_format;
		params[i].m_renderTarget = 1;
	}
	SlTexture_Platform::Create(context, count, params, textures);
}

SlResPtr<SlTexture> SlTexture_CreateRenderTarget(SlRenderContext& context, unsigned int width, unsigned int height, SlTextureFormat format,
	unsigned int, unsigned int shared)
{
	SlTextureCreationParams params;
	params.m_width = width;
	params.m_ownsSurface = shared == 0;
	params.m_height = height;
	params.m_format = static_cast<unsigned int>(format);
	params.m_renderTarget = 1;
	SlResPtr<SlTexture> texture = SlTexture_Create();
	texture->Create(context, params);
	return texture;
}

// The full screen quad: 9 columns by 2 rows of (x, y, u, v) vertices across clip space, the
// eight quads between them as indexed triangles, in a primitive of its own.
SlResPtr<SlPrimitive> SlSceneTaskHelper_Platform::CreateQuadPrim(SlRenderContext& context)
{
	SlResPtr<SlVertexDeclaration> declaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = declaration.Get()->SetNumElements(context, 2);
	elements[0].Set(0, 0, SlVertexElementType_Float, 2, SlVertexElementUsage_Position);  // stream 0, offset 0: the position (two floats)
	elements[1].Set(0, 8, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);  // offset 8: the texture coordinate (two floats)
	declaration.Get()->Create(context);
	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = 0x12;
	vertexParams.stride = declaration.Get()->GetStreamStride(0);
	vertexParams.dynamic = 0;
	const SlResPtr<SlVertexStream> vertexStream = SlVertexStream_Create();
	vertexStream.Get()->Create(context, &vertexParams);
	SlVertexStreamLockResult vertexLock = { vertexStream.Get()->m_stride, 0 };
	vertexStream.Get()->m_platform.Lock(context, 0, 0, &vertexLock);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = 0x30;
	indexParams.dynamic = 0;
	const SlResPtr<SlIndexStream> indexStream = SlIndexStream_Create();
	indexStream.Get()->Create(context, &indexParams);
	SlIndexStreamLockResult indexLock = { indexStream.Get()->m_indexSize, 0 };
	indexStream.Get()->m_platform.Lock(context, 0, 0, &indexLock);
	float* vertex = static_cast<float*>(vertexLock.data);
	float y = 1.0f;
	float v = 0.0f;
	for (int row = 0; row < 2; ++row)
	{
		for (int column = 0; column < 9; ++column)
		{
			vertex[0] = -1.0f + column * 0.25f;
			vertex[1] = y;
			vertex[2] = column * 0.125f;
			vertex[3] = v;
			vertex += 4;
		}
		y -= 2.0f;
		v += 1.0f;
	}
	unsigned short* index = static_cast<unsigned short*>(indexLock.data);
	for (int column = 1; column <= 8; ++column)
	{
		index[0] = column - 1;
		index[1] = column;
		index[2] = column + 8;
		index[3] = column;
		index[4] = column + 9;
		index[5] = column + 8;
		index += 6;
	}
	vertexStream.Get()->m_platform.Unlock(context);
	indexStream.Get()->m_platform.Unlock(context);
	SlPrimitiveCreationParams params;
	params.m_type = SlPrimitiveType_TriangleList;
	params.m_vertexCount = vertexParams.vertexCount;
	params.m_indexCount = indexParams.indexCount;
	params.m_material = SlResPtr<SlMaterial2>();
	params.m_declaration = declaration;
	params.m_indices = indexStream;
	params.m_streams[0] = vertexStream;
	const SlResPtr<SlPrimitive> primitive = SlPrimitive_Create();
	primitive.Get()->Create(context, &params);
	return primitive;
}
