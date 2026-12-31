#pragma once

namespace SumoNet { class NetInPacket; class NetManager; class NetMatch; class NetVoicePeer; }
struct NetBoardsLocalStore;
struct NetBoardRecord;

// SumoNetSupport.cpp: its free functions
void SumoNetMatch_OnNetError(SumoNet::NetMatch* match, const char* message);  // 0x004745C0
bool SumoNetVoice_HasFreeChannel(const SumoNet::NetVoicePeer* voice, int peer);  // 0x00480110
void NetManager_PlatformInit(SumoNet::NetManager* manager);  // 0x004802B0
char* SumoNet_Base64Encode(const unsigned char* data, unsigned int length);  // 0x00480310
void reliable_recv(int type, SumoNet::NetInPacket& packet, void*, void*);  // 0x00484510
void unreliable_recv(int type, SumoNet::NetInPacket& packet, void*, void*);  // 0x00484570
void NetBoardsLocalStore_SyncOut(NetBoardsLocalStore* rankings, int table, int column, const NetBoardRecord* record);  // 0x00486E40
