#pragma once
// Not in the original game: what shiny surfaces (cars, metal roads, all whose materials have a cube map) reflect, found in the
// picture itself: "reflections" in <graphics>, with the water's (WaterReflections.h). The materials write down the way each pixel reflects
// (SlRayTracedShine.h); once the scene is lit, that way is followed over the screen until it passes behind something, whose colour
// takes the place of the cube map's. Where nothing is found (it is off the screen, or hidden) the cube map stays. With
// "reflections" 2 in <raytracing> the graphics card's ray tracing does this instead (SlRayTracedLighting).

class SlRenderContext;
class SlSceneDeferredGIShadingTask;
class SlSceneGBufferTask;

class SlScreenShine
{
public:
	static unsigned int s_enabled;  // (before the materials are loaded: their programs are changed for it)

	// it is on, and rays don't do it
	static bool IsUsed();
	// before that task draws: what shines is written down too
	static void BeginScene(SlRenderContext& context, const SlSceneGBufferTask& task);
	// the task's camera is set: the one the same view is seen with
	static void SetView(const SlRenderContext& context, const SlSceneGBufferTask& task);
	// the same view's picture, once it is lit
	static void Draw(SlRenderContext& context, const SlSceneDeferredGIShadingTask& task);
	static void ReleaseRenderTargetsForResize();
};
