#include "SeRender/Common/SeWindow.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace
{
	const unsigned int kDepthBits = 0x0C000000;
}

// the matrix and render state of Begin2DScene are dropped and the 2D flag cleared
void SeWindowNode::End2DScene(SlRenderContext& context)
{
	SlSimdMath::SlMatrixStack::PopMatrix();
	SlRenderStateManager::PopState(context, 1);
	context.m_2dFlags &= ~1u;
}

void SeWindowNode::Begin2DScene(SlRenderContext& context)
{
	SlRenderState state;
	state.m_values[0] &= 0xFBFFFFFF;
	state.m_values2[0] &= 0xFBFFFFFF;
	state.m_values[0] &= 0xF7FFFFFF;
	state.m_values2[0] &= 0xF7FFFFFF;
	state.m_masks[0] = kDepthBits;
	SlRenderStateManager::PushState(context, state, 1);
	SlSimdMath::SlMatrixStack::PushMatrix();
	SlSimdMath::SlMatrixStack::OrthoRH(m_rect.m_width * -0.5f, m_rect.m_width * 0.5f, m_rect.m_height * 0.5f, m_rect.m_height * -0.5f, 0.0f, 1.0f);
	SlSimdMath::SlMatrix4 projection;
	SlSimdMath::SlMatrixStack::GetMatrix(&projection);
	SlSimdMath::SlMatrixStack::UnitMatrix();
	SlSimdMath::SlMatrixStack::Translate(-1.0f, 1.0f, 0.0f);
	SlSimdMath::SlMatrixStack::MultiMatrix(projection);
	SlSimdMath::SlMatrixStack::GetMatrix(&projection);
	SlModelLibrary::SetWorldMatrix(context, g_SlMatrix4_Identity);
	SlModelLibrary::SetViewMatrix(context, g_SlMatrix4_Identity);
	SlModelLibrary::SetProjectionMatrix(context, projection);
	context.m_2dFlags |= 1;
}
