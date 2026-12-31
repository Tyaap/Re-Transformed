#pragma once

namespace SumoNet { class NetAddr; class NetInPacket; class NetMatch; }

// SumoNetMatch.cpp: its free functions
bool NetMatch_host_got_connect(SumoNet::NetMatch* match, SumoNet::NetInPacket* part, const SumoNet::NetAddr* sender);  // 0x0047FBD0
