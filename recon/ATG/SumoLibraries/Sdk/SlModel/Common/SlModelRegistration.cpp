// The SlModel library's resource handlers: a model, a model resource and the visibility data registered with the
// resource database. Each handler runs its task at once when it is given a render context, else queues it for the
// render thread.
#include "SlMemory/Common/SlMemory.h"
#include "SlModelRegistration.h"
#include "SlModel.h"
#include "SlPvsTypes.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlModel/Common/SlModelLibrary.h"

void SlModelRegistration::Init(SlRenderContext&)
{
	const unsigned int model = SlStringIdHash<8>::Calc("SlModel", kFnvOffsetBasis) >> 4;
	SlResourceDatabase::AddRegisterHandler(model, &RegisterModel);
	SlResourceDatabase::AddUnRegisterHandler(model, &UnRegisterModel);
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<16>::Calc("SlModelResource", kFnvOffsetBasis) >> 4, &RegisterModelResource);
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<16>::Calc("SlModelResource", kFnvOffsetBasis) >> 4, &UnRegisterModelResource);
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<10>::Calc("SlPvsData", kFnvOffsetBasis) >> 4, &RegisterPvsData);
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<10>::Calc("SlPvsData", kFnvOffsetBasis) >> 4, &UnRegisterPvsData);
}

unsigned int SlModelRegistration::RegisterModel(void* data, unsigned int, void*, unsigned int, void* context)
{
	if (context != 0)
	{
		RegisterModel(*static_cast<SlRenderContext*>(context), data);
		return 1;
	}
	SlRenderer::QueueFunctionTask(&RegisterModel, data, 0);
	return 1;
}

void SlModelRegistration::RegisterModel(SlRenderContext& context, void* data)
{
	SlModel* const model = static_cast<SlModel*>(data);
	model->m_pResource->Register(context);
	model->m_pBones = model->m_pResource->m_pBindMatrices;
	model->m_pBoneFloats = model->m_pResource->m_pBindFloats;
	model->InitWorkArea(context);
	SlResourceDatabase::SetReady(model, SlStringIdHash<8>::Calc("SlModel", kFnvOffsetBasis) >> 4);
}

unsigned int SlModelRegistration::UnRegisterModel(void* data, unsigned int, void*, unsigned int, void* context)
{
	if (context != 0)
	{
		UnRegisterModel(*static_cast<SlRenderContext*>(context), data);
		return 1;
	}
	SlRenderer::QueueFunctionTask(&UnRegisterModel, data, 0);
	return 1;
}

void SlModelRegistration::UnRegisterModel(SlRenderContext&, void* data)
{
	SlModel* const model = static_cast<SlModel*>(data);
	model->ReleaseWorkArea();
	model->m_pResource->m_platform.UnRegister();
}

unsigned int SlModelRegistration::RegisterModelResource(void* data, unsigned int, void*, unsigned int, void* context)
{
	if (context != 0)
	{
		RegisterModelResource(*static_cast<SlRenderContext*>(context), data);
		return 1;
	}
	SlRenderer::QueueFunctionTask(&RegisterModelResource, data, 0);
	return 1;
}

void SlModelRegistration::RegisterModelResource(SlRenderContext& context, void* data)
{
	SlModelResource* const resource = static_cast<SlModelResource*>(data);
	resource->Register(context);
	SlResourceDatabase::SetReady(resource, SlStringIdHash<16>::Calc("SlModelResource", kFnvOffsetBasis) >> 4);
}

unsigned int SlModelRegistration::UnRegisterModelResource(void* data, unsigned int, void*, unsigned int, void* context)
{
	if (context != 0)
	{
		UnRegisterModelResource(*static_cast<SlRenderContext*>(context), data);
		return 1;
	}
	SlRenderer::QueueFunctionTask(&UnRegisterModelResource, data, 0);
	return 1;
}

void SlModelRegistration::UnRegisterModelResource(SlRenderContext&, void* data)
{
	static_cast<SlModelResource*>(data)->m_platform.UnRegister();
}

// the visibility data loaded: ready under its type's hash and kept
unsigned int SlModelRegistration::RegisterPvsData(void* data, unsigned int, void*, unsigned int, void*)
{
	SlResourceDatabase::SetReady(static_cast<SlResourceHeader*>(data), SlStringIdHash<10>::Calc("SlPvsData", kFnvOffsetBasis) >> 4);
	SlModelLibrary::m_pActivePvs = static_cast<SlPvsData*>(data);
	return 1;
}

// and unloaded: forgotten
unsigned int SlModelRegistration::UnRegisterPvsData(void*, unsigned int, void*, unsigned int, void*)
{
	SlModelLibrary::m_pActivePvs = 0;
	return 1;
}
