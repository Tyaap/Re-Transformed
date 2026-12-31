#pragma once
// Not in the original game: where each pixel of the scene was in the previous frame, for what builds a picture from
// several frames (an upscaler). Drawn after the scene, from its depth and the G-buffer pass's sorted models.
#include "SlResPtr.h"
#include "SlRender/Common/SlTexture.h"

class SlRenderContext;
class SlSceneGBufferTask;
class SlVertexStream;
namespace SlSimdMath { class SlMatrix4; }
struct IDirect3DTexture9;
class SlCamera;
struct SlMeshCullTree;
struct SlModelDrawState;

// what Draw made
struct SlMotionPicture
{
	IDirect3DTexture9* m_pMotion;  // x and y, in the picture's widths and heights, from where a pixel is to where it was
	IDirect3DTexture9* m_pDepth;   // the scene's depth as a plain texture (R32F)
	IDirect3DTexture9* m_pReactive;  // R16F: how much of a pixel was drawn over the solid scene (smoke, trails, water), whose motion is unknown
	const SlCamera* m_pCamera;
	unsigned int m_view;           // the view's number, below kMostViews
	bool m_continued;              // the view was drawn in the last frame too, from about the same place
};

class SlMotionVectors
{
public:
	enum { kMostViews = 8 };
	static bool s_drawing;          // the models are drawn for their motion: SlModel_DrawMesh asks the functions below
	static const void* s_pCommand;  // the render command drawing (one part of a model)
	// what the last view drew: the models looked at and left out, the parts drawn, those without a program
	static unsigned int s_statModels;
	static unsigned int s_statStill;
	static unsigned int s_statDrawn;
	static unsigned int s_statUnmade;

	// the G-buffer pass was drawn: its view and list are what the next Draw goes by
	static void SetScene(SlSceneGBufferTask* task)
	{
		s_pTask = task;
	}
	// the motion of the last scene with this depth, false when there is none. solid: the picture before what was drawn over
	// it without a motion of its own (0: nothing was)
	static bool Draw(SlRenderContext& context, const SlResPtr<SlTexture>& depth, const SlResPtr<SlTexture>& picture,
		const SlResPtr<SlTexture>& solid, SlMotionPicture& made);
	static void ReleaseRenderTargetsForResize();

	// a skinned mesh's vertices moved on; previous: whether the ones before are the last frame's
	static void NoteVertices(SlVertexStream* const* buffers, bool previous);
	// the mesh's streams are set: its motion program, false when it has none
	static bool SetMesh(SlRenderContext& context, const SlModelDrawState& state, const SlMeshCullTree& mesh);
	// one instance of it, false when it hasn't moved
	static bool SetInstance(SlRenderContext& context, unsigned int index, const SlSimdMath::SlMatrix4& matrix);

private:
	static SlSceneGBufferTask* s_pTask;
};
