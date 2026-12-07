#pragma once

namespace SumoNet { class NetMatchPeer; }

bool NetMatch_IsLeaving(const SumoNet::NetMatchPeer* peer);          // 0x00475F90
void __stdcall NetMatchPeer_SetLocals(SumoNet::NetMatchPeer* peer);  // 0x004761A0
void NetMatchPeer_UpdateVoice(SumoNet::NetMatchPeer* peer);          // 0x00475FD0
