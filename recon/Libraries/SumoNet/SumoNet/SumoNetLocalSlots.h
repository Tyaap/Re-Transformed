#pragma once

namespace SumoNet { class NetLocalPlayer; }
namespace SumoNet { class NetLocals; }

bool SumoNet_FillLocalSlot(SumoNet::NetLocalPlayer* slot, unsigned int index);  // 0x00482340
bool SumoNet_FillGuestSlot(const SumoNet::NetLocals* locals, int index, SumoNet::NetLocalPlayer* slot);  // 0x00482480
