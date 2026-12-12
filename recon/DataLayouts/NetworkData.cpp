// NetworkData.cpp: the classes sent over the network or stored online as their bytes: the licence sent whole, the racers'
// positions and the vectors and matrices written as they are (NetWriteObject), and the leaderboards' details.
// Changing one of these sizes or member offsets breaks reading that data.

#include <stddef.h>

#include "Libraries/Race/Source/Frontend/FeLicenceInfo.h"
#include "Libraries/Race/Source/Frontend/SumoNetOnlineId.h"
#include "Libraries/Race/Source/NetBoardsUserData.h"
#include "Libraries/Race/Source/NetCompressedVector.h"
#include "Libraries/Race/Source/RacerCompressedPosition.h"
#include "Libraries/SumoNet/SumoNet/SumoNetBoardsRecord.h"

// Libraries/Race/Source/Frontend/FeLicenceInfo.h
static_assert(sizeof(FeLicenceInfo) == 0x40, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_stickerIds) == 0x0, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_complete) == 0xC, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_charactersUnlocked) == 0x10, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_stars) == 0x14, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_stickersAwarded) == 0x18, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_gpsWon) == 0x1C, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_modsWon) == 0x20, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_staffGhostsBeaten) == 0x24, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_favouriteCharacter) == 0x28, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_timePlayed) == 0x2C, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_numCharacters) == 0x30, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_maxStickers) == 0x34, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_maxMods) == 0x38, "layout of FeLicenceInfo");
static_assert(offsetof(FeLicenceInfo, m_maxStaffGhosts) == 0x3C, "layout of FeLicenceInfo");

// Libraries/Race/Source/Frontend/SumoNetOnlineId.h
static_assert(sizeof(SumoNet::NetOnlineId) == 0x10, "layout of SumoNet::NetOnlineId");
static_assert(offsetof(SumoNet::NetOnlineId, m_low) == 0x0, "layout of SumoNet::NetOnlineId");
static_assert(offsetof(SumoNet::NetOnlineId, m_high) == 0x4, "layout of SumoNet::NetOnlineId");
static_assert(offsetof(SumoNet::NetOnlineId, m_index) == 0x8, "layout of SumoNet::NetOnlineId");
static_assert(offsetof(SumoNet::NetOnlineId, m_bytes) == 0x0, "layout of SumoNet::NetOnlineId");
static_assert(offsetof(SumoNet::NetOnlineId, m_words) == 0x0, "layout of SumoNet::NetOnlineId");

// Libraries/Race/Source/NetBoardsUserData.h
static_assert(sizeof(SumoNet::NetBoards::UserData) == 0x28, "layout of SumoNet::NetBoards::UserData");
static_assert(offsetof(SumoNet::NetBoards::UserData, m_values) == 0x0, "layout of SumoNet::NetBoards::UserData");

// Libraries/Race/Source/NetCompressedVector.h
static_assert(sizeof(NetCompressedVector) == 0x3C, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_bInitialised) == 0x4, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_fMinX) == 0x8, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_fMaxX) == 0xC, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_uBitsX) == 0x10, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_fMinY) == 0x14, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_fMaxY) == 0x18, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_uBitsY) == 0x1C, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_fMinZ) == 0x20, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_fMaxZ) == 0x24, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_uBitsZ) == 0x28, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_uPackedX) == 0x2C, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_uPackedY) == 0x30, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_uPackedZ) == 0x34, "layout of NetCompressedVector");
static_assert(offsetof(NetCompressedVector, m_bPackedW) == 0x38, "layout of NetCompressedVector");

// Libraries/Race/Source/RacerCompressedPosition.h
static_assert(sizeof(RacerCompressedPosition) == 0x88, "layout of RacerCompressedPosition");
static_assert(offsetof(RacerCompressedPosition, m_relativeAllowed) == 0x4, "layout of RacerCompressedPosition");
static_assert(offsetof(RacerCompressedPosition, m_relative) == 0x8, "layout of RacerCompressedPosition");
static_assert(offsetof(RacerCompressedPosition, m_waypoint) == 0xC, "layout of RacerCompressedPosition");
static_assert(offsetof(RacerCompressedPosition, m_relativeVector) == 0x10, "layout of RacerCompressedPosition");
static_assert(offsetof(RacerCompressedPosition, m_worldVector) == 0x4C, "layout of RacerCompressedPosition");

// Libraries/SumoNet/SumoNet/SumoNetBoardsRecord.h
static_assert(sizeof(NetBoardsRecord) == 0x90, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_globalRank) == 0x0, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_unknown4) == 0x4, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_score) == 0x8, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_scoreLow) == 0x8, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_scoreHigh) == 0xC, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_time) == 0x10, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_name) == 0x18, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_user) == 0x38, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_details) == 0x48, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_detailBytes) == 0x48, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_flags) == 0x70, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_clipSize) == 0x74, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_pClipData) == 0x78, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_unknown7C) == 0x7C, "layout of NetBoardsRecord");
static_assert(offsetof(NetBoardsRecord, m_attachmentId) == 0x80, "layout of NetBoardsRecord");
static_assert(sizeof(NetBoardsUserId) == 0x10, "layout of NetBoardsUserId");
static_assert(offsetof(NetBoardsUserId, m_bytes) == 0x0, "layout of NetBoardsUserId");
static_assert(offsetof(NetBoardsUserId, m_steamId) == 0x0, "layout of NetBoardsUserId");
static_assert(offsetof(NetBoardsUserId, m_steamIdLow) == 0x0, "layout of NetBoardsUserId");
static_assert(offsetof(NetBoardsUserId, m_steamIdHigh) == 0x4, "layout of NetBoardsUserId");
