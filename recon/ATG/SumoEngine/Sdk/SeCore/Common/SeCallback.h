#pragma once
// Types.h: include (SeBaseClass::OnSeCallback takes it by value)
// Hand-written. The kind of an SeBaseClass::OnSeCallback call. Known: SeWindow_Tasks_RenderMain sends 1 to the
// window's first callback list before the window renders its display list and 2 to the second list after it;
// SeParticleManager acts on 2. Guessed: the names.
enum SeCallback
{
	SeCallback_PreRender = 1,
	SeCallback_PostRender = 2
};
