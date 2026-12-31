#pragma once

namespace SLP
{
	unsigned int SpawnEventReserveAll_ThreadFunc(void* data);  // 0x00622CA0
	unsigned int ContainerOnUpdateEnd_ThreadTask(void* data);  // 0x00624050
	unsigned int ParticleSystemUpdateAABB(void* data);  // 0x00624150
	unsigned int RenderPrepare_Sprite_ThreadFunc_Platform(void* data);  // 0x00623EC0
	unsigned int ContainerUpdate_Sprite_ThreadFunc_Platform(void* data);  // 0x00622D30
}
