#pragma once
// Hand-written. The template base of the objects kept in fixed pools (RTTI
// FixedPoolObjectBase<class WeaponObject>, <class WeaponLauncherBase>, <class AudioFixedPoolItem>):
// only a vtable of three slots, the pool's create hook, its destroy hook and the destructor.
// Known: the vtables: the first entry the empty function, the second an empty one-argument
// function (4 bytes of argument), the third the deleting destructor.
// Guessed: the hooks' names (from the derived classes' overrides).
// Not verified against the running game.
template <class T>
class FixedPoolObjectBase
{
public:
	virtual void OnCreate() {}
	virtual void OnDestroy(unsigned int) {}
	virtual ~FixedPoolObjectBase() {}
};
