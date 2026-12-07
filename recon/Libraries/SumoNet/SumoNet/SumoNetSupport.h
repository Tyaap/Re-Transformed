#pragma once

namespace SumoNet { class NetInPacket; class NetManager; class NetMatch; class NetVoicePeer; }
struct NetBoardsRankingsData;
struct NetBoardsRecord;

// SumoNetSupport.cpp: its free functions
void SumoNetMatch_OnNetError(SumoNet::NetMatch* match, const char* message);                 // 0x004745C0
bool SumoNetVoice_HasFreeChannel(const SumoNet::NetVoicePeer* voice, int peer);              // 0x00480110
void SumoNet_UpdatePlatformOnline(SumoNet::NetManager* manager);                             // 0x004802B0
char* SumoNet_Base64Encode(const unsigned char* data, unsigned int length);                    // 0x00480310
void SumoNetStats_RecordReceived(int type, SumoNet::NetInPacket& packet);                      // 0x00484510
void SumoNetStats_RecordSent(int type, SumoNet::NetInPacket& packet);                          // 0x00484570
void NetBoardsRankings_StoreRecord(NetBoardsRankingsData* rankings, int table, int column, const NetBoardsRecord* record);  // 0x00486E40
