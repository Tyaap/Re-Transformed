// Registers a default material from its two data blocks (the second is returned) through the
// generic registration function with the context and a zero flag.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlMaterialRegistration.h"
#include "SlRenderer.h"
#include "SlConstantBuffer.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlSampler.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlInterlocked.h"
#include "SlResourceCounter.h"
#include "SlRender/PcDx9/SlMaterialRegistration_Platform.h"

unsigned char* SlMaterialRegistration::RegisterUserDefaultMaterial(SlRenderContext& context, unsigned char* first,
	unsigned int firstSize, unsigned char* second,
	unsigned int secondSize)
{
	SlResourceDatabase_RegisterData(first, firstSize, second, secondSize, &context, 0);
	return second;
}

// a user default material taken off the registry (a material that is not the system default)
void SlMaterialRegistration::UnregisterUserDefaultMaterial(SlRenderContext& context, unsigned char* name, unsigned int nameLength, unsigned char* data, unsigned int dataLength)
{
	SlResourceDatabase_UnregisterData(name, nameLength, data, dataLength, &context, 0);
}

struct SlDefaultMaterialEntry
{
	unsigned int m_uSize;
	unsigned char* m_pData;
	unsigned int m_uSize2;
	unsigned char* m_pData2;
	unsigned char* m_pRegistered;
};

// the render resources' sync handler: a sync object is kept (a reference) until the render thread
// has run past the change (SlRenderResourceSyncHandler, vtable 0x00AA8B28)
class SlRenderResourceSyncHandler : public SlResourceSyncHandler
{
public:
	virtual void Sync(void* context, SlResourceSyncObject* object);   // 0x00446950
	static void cb_RenderQueue(SlRenderContext& context, void* object);   // 0x00446980
};

// the built-in materials (SlDefaultMaterials.cpp): the sizes are read at start up (the dynamic
// initializer), the pointers are constants
extern unsigned int simple_material_cpu_size;
extern unsigned int simple_material_gpu_size;
extern unsigned char simple_material_cpu_data[];
extern unsigned char simple_material_gpu_data[];
extern unsigned int simpletex_material_cpu_size;
extern unsigned int simpletex_material_gpu_size;
extern unsigned char simpletex_material_cpu_data[];
extern unsigned char simpletex_material_gpu_data[];
extern unsigned int clearfp_material_cpu_size;
extern unsigned int clearfp_material_gpu_size;
extern unsigned char clearfp_material_cpu_data[];
extern unsigned char clearfp_material_gpu_data[];
extern unsigned int simpletex2x_material_cpu_size;
extern unsigned int simpletex2x_material_gpu_size;
extern unsigned char simpletex2x_material_cpu_data[];
extern unsigned char simpletex2x_material_gpu_data[];
static SlDefaultMaterialEntry ms_tDefaultMaterials[4] =
{
	{ simple_material_cpu_size, simple_material_cpu_data, simple_material_gpu_size, simple_material_gpu_data, 0 },
	{ simpletex_material_cpu_size, simpletex_material_cpu_data, simpletex_material_gpu_size, simpletex_material_gpu_data, 0 },
	{ clearfp_material_cpu_size, clearfp_material_cpu_data, clearfp_material_gpu_size, clearfp_material_gpu_data, 0 },
	{ simpletex2x_material_cpu_size, simpletex2x_material_cpu_data, simpletex2x_material_gpu_size, simpletex2x_material_gpu_data, 0 },
};    // 0x00BC1D40
SlRenderResourceSyncHandler g_SlRenderResourceSyncHandler;                   // 0x00BC1B80

// without a render context: hold the object and queue its release on the render thread
void SlRenderResourceSyncHandler::Sync(void* context, SlResourceSyncObject* object)
{
	if (context == 0)
	{
		InterlockedIncrement(&object->m_refCount);
		SlRenderer::QueueFunctionTask(&SlRenderResourceSyncHandler::cb_RenderQueue, object, 0);
	}
}

// the render task: drop the reference Sync took
void SlRenderResourceSyncHandler::cb_RenderQueue(SlRenderContext&, void* object)
{
	SlResourceSyncObject* const sync = static_cast<SlResourceSyncObject*>(object);
	if (InterlockedDecrement(&sync->m_refCount) == 0)
	{
		sync->OnLastRelease();
	}
}

// The resource handlers for the render resources. The database calls one with the resource's two
// data blocks and, on the render thread, the render context; without a context the work is queued
// as a render task, which gets the context and the resource. Registering does the platform part
// and marks the resource ready under its type's hash; unregistering a material drops its sampler
// counts, a binding and a shader give back their device objects.
namespace
{
	typedef unsigned int (*ResourceHandlerFn)(void*, unsigned int, void*, unsigned int, void*);
}

void SlMaterialRegistration::RegisterMaterial(SlRenderContext& context, void* data)
{
	SlMaterial2_PlatformRegister(static_cast<SlMaterial2*>(data), &context);
	SlResourceDatabase::SetReady(static_cast<SlResourceHeader*>(data), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4);
}

unsigned int SlMaterialRegistration::RegisterMaterial(void* data, unsigned int, void*, unsigned int, void* context)
{
	// run now when there is a render context, else queued for the render thread
	if (context != 0)
	{
		RegisterMaterial(*static_cast<SlRenderContext*>(context), data);
	}
	else
	{
		SlRenderer::QueueFunctionTask(&SlMaterialRegistration::RegisterMaterial, data, 0);
	}
	return 1;
}

// the eight samplers that are set stop counting
void SlMaterialRegistration::UnRegisterMaterial(SlRenderContext&, void* data)
{
	const SlMaterial2* const material = static_cast<SlMaterial2*>(data);
	for (int i = 0; i < 8; ++i)
	{
		if (material->m_samplers[i] != 0)
		{
			InterlockedDecrement(&g_SlSamplerCounter.m_count);
		}
	}
}

unsigned int SlMaterialRegistration::UnRegisterMaterial(void* data, unsigned int, void*, unsigned int, void* context)
{
	// run now when there is a render context, else queued for the render thread
	if (context != 0)
	{
		UnRegisterMaterial(*static_cast<SlRenderContext*>(context), data);
	}
	else
	{
		SlRenderer::QueueFunctionTask(&SlMaterialRegistration::UnRegisterMaterial, data, 0);
	}
	return 1;
}

void SlMaterialRegistration::RegisterConstantBuffer(SlRenderContext&, void* data)
{
	// the buffer takes its description's register table
	SlConstantBuffer* const buffer = static_cast<SlConstantBuffer*>(data);
	const SlConstantBufferDesc* const desc = buffer->m_platform.m_pBuffer->m_desc.m_pDesc;
	buffer->m_pRegisters = desc != 0 ? desc->m_pRegisters : 0;
	SlResourceDatabase::SetReady(buffer, SlStringIdHash<17>::Calc("SlConstantBuffer", kFnvOffsetBasis) >> 4);
}

unsigned int SlMaterialRegistration::RegisterConstantBuffer(void* data, unsigned int, void*, unsigned int, void* context)
{
	// run now when there is a render context, else queued for the render thread
	if (context != 0)
	{
		RegisterConstantBuffer(*static_cast<SlRenderContext*>(context), data);
	}
	else
	{
		SlRenderer::QueueFunctionTask(&SlMaterialRegistration::RegisterConstantBuffer, data, 0);
	}
	return 1;
}

// nothing to give back for a constant buffer or its description (the task is the shared empty
// function)
void SlMaterialRegistration::UnRegisterConstantBuffer(SlRenderContext&, void*)
{
}

unsigned int SlMaterialRegistration::UnRegisterConstantBuffer(void* data, unsigned int, void*, unsigned int, void* context)
{
	if (context == 0)
	{
		SlRenderer::QueueFunctionTask(&SlMaterialRegistration::UnRegisterConstantBuffer, data, 0);
	}
	return 1;
}

void SlMaterialRegistration::RegisterConstantBufferDesc(SlRenderContext&, void* data)
{
	SlResourceDatabase::SetReady(static_cast<SlResourceHeader*>(data), SlStringIdHash<21>::Calc("SlConstantBufferDesc", kFnvOffsetBasis) >> 4);
}

unsigned int SlMaterialRegistration::RegisterConstantBufferDesc(void* data, unsigned int, void*, unsigned int, void* context)
{
	// run now when there is a render context, else queued for the render thread
	if (context != 0)
	{
		RegisterConstantBufferDesc(*static_cast<SlRenderContext*>(context), data);
	}
	else
	{
		SlRenderer::QueueFunctionTask(&SlMaterialRegistration::RegisterConstantBufferDesc, data, 0);
	}
	return 1;
}

void SlMaterialRegistration::RegisterMaterialBinding(SlRenderContext& context, void* data)
{
	SlMaterialBinding_PlatformRegister(static_cast<SlMaterialBinding*>(data), &context);
	SlResourceDatabase::SetReady(static_cast<SlResourceHeader*>(data), SlStringIdHash<18>::Calc("SlMaterialBinding", kFnvOffsetBasis) >> 4);
}

unsigned int SlMaterialRegistration::RegisterMaterialBinding(void* data, unsigned int, void*, unsigned int, void* context)
{
	// run now when there is a render context, else queued for the render thread
	if (context != 0)
	{
		RegisterMaterialBinding(*static_cast<SlRenderContext*>(context), data);
	}
	else
	{
		SlRenderer::QueueFunctionTask(&SlMaterialRegistration::RegisterMaterialBinding, data, 0);
	}
	return 1;
}

void SlMaterialRegistration::UnRegisterMaterialBinding(SlRenderContext&, void* data)
{
	SlMaterialBinding_PlatformUnregister(static_cast<SlMaterialBinding*>(data));
}

unsigned int SlMaterialRegistration::UnRegisterMaterialBinding(void* data, unsigned int, void*, unsigned int, void* context)
{
	// run now when there is a render context, else queued for the render thread
	if (context != 0)
	{
		UnRegisterMaterialBinding(*static_cast<SlRenderContext*>(context), data);
	}
	else
	{
		SlRenderer::QueueFunctionTask(&SlMaterialRegistration::UnRegisterMaterialBinding, data, 0);
	}
	return 1;
}

void SlMaterialRegistration::RegisterShader(SlRenderContext& context, void* data)
{
	SlShader_PlatformRegister(&context, static_cast<SlShader*>(data));
	SlResourceDatabase::SetReady(static_cast<SlResourceHeader*>(data), SlStringIdHash<9>::Calc("SlShader", kFnvOffsetBasis) >> 4);
}

unsigned int SlMaterialRegistration::RegisterShader(void* data, unsigned int, void*, unsigned int, void* context)
{
	// run now when there is a render context, else queued for the render thread
	if (context != 0)
	{
		RegisterShader(*static_cast<SlRenderContext*>(context), data);
	}
	else
	{
		SlRenderer::QueueFunctionTask(&SlMaterialRegistration::RegisterShader, data, 0);
	}
	return 1;
}

void SlMaterialRegistration::UnRegisterShader(SlRenderContext&, void* data)
{
	SlShader_PlatformUnregister(static_cast<SlShader*>(data));
}

unsigned int SlMaterialRegistration::UnRegisterShader(void* data, unsigned int, void*, unsigned int, void* context)
{
	// run now when there is a render context, else queued for the render thread
	if (context != 0)
	{
		UnRegisterShader(*static_cast<SlRenderContext*>(context), data);
	}
	else
	{
		SlRenderer::QueueFunctionTask(&SlMaterialRegistration::UnRegisterShader, data, 0);
	}
	return 1;
}

// At render start-up: the handlers go in under each type's hash, the render resources' sync
// handler is added, and the four built-in materials are registered.
void SlMaterialRegistration::RegisterDefaultMaterials(SlRenderContext& context)
{
	const ResourceHandlerFn unregisterBuffer = &SlMaterialRegistration::UnRegisterConstantBuffer;
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, static_cast<ResourceHandlerFn>(&SlMaterialRegistration::RegisterMaterial));
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, static_cast<ResourceHandlerFn>(&SlMaterialRegistration::UnRegisterMaterial));
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<17>::Calc("SlConstantBuffer", kFnvOffsetBasis) >> 4, static_cast<ResourceHandlerFn>(&SlMaterialRegistration::RegisterConstantBuffer));
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<17>::Calc("SlConstantBuffer", kFnvOffsetBasis) >> 4, unregisterBuffer);
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<21>::Calc("SlConstantBufferDesc", kFnvOffsetBasis) >> 4, static_cast<ResourceHandlerFn>(&SlMaterialRegistration::RegisterConstantBufferDesc));
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<21>::Calc("SlConstantBufferDesc", kFnvOffsetBasis) >> 4, unregisterBuffer);
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<18>::Calc("SlMaterialBinding", kFnvOffsetBasis) >> 4, static_cast<ResourceHandlerFn>(&SlMaterialRegistration::RegisterMaterialBinding));
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<18>::Calc("SlMaterialBinding", kFnvOffsetBasis) >> 4, static_cast<ResourceHandlerFn>(&SlMaterialRegistration::UnRegisterMaterialBinding));
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<9>::Calc("SlShader", kFnvOffsetBasis) >> 4, static_cast<ResourceHandlerFn>(&SlMaterialRegistration::RegisterShader));
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<9>::Calc("SlShader", kFnvOffsetBasis) >> 4, static_cast<ResourceHandlerFn>(&SlMaterialRegistration::UnRegisterShader));
	SlResourceDatabase::AddSyncHandler(g_SlRenderResourceSyncHandler);
	for (int i = 0; i < 4; ++i)
	{
		SlDefaultMaterialEntry& entry = ms_tDefaultMaterials[i];
		unsigned char* const second = entry.m_pData2;
		SlResourceDatabase_RegisterData(entry.m_pData, entry.m_uSize, second, entry.m_uSize2, &context, 0);
		entry.m_pRegistered = second;
	}
}

// the built-in materials taken off again (the PC passes the context in EDI)
void SlMaterialRegistration::UnRegisterDefaultMaterials(SlRenderContext& context)
{
	for (int i = 0; i != 4; ++i)
	{
		const SlDefaultMaterialEntry& entry = ms_tDefaultMaterials[i];
		SlResourceDatabase_UnregisterData(entry.m_pData, entry.m_uSize, entry.m_pRegistered, entry.m_uSize2, &context, 0);
	}
}
