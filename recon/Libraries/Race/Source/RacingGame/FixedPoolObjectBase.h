#pragma once
// The template base of the objects kept in fixed pools (RTTI FixedPoolObjectBase<class WeaponObject>, <class
// WeaponLauncherBase>, <class AudioFixedPoolItem>): only a vtable of three slots, the pool's create hook, its destroy
// hook and the destructor. Guessed: the hooks' names (from the derived classes' overrides).
template <class T>
class FixedPoolObjectBase
{
public:
	virtual void OnCreate() {}
	virtual void OnDestroy(unsigned int) {}
	virtual ~FixedPoolObjectBase() {}
};
