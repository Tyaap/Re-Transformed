#pragma once
// Hand-written. A value sent as its bytes: the network methods put a body's matrix or an
// uncompressed position into a packet with NetOutPacket::WriteBytes and take it back with
// NetInPacket::ReadBytes. These name that one byte view of the object.
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"

template <class T>
inline void NetWriteObject(SumoNet::NetOutPacket& packet, const T& value)
{
	packet.WriteBytes(static_cast<const unsigned char*>(static_cast<const void*>(&value)), sizeof(T));
}

template <class T>
inline void NetReadObject(SumoNet::NetInPacket& packet, T& value)
{
	packet.ReadBytes(static_cast<unsigned char*>(static_cast<void*>(&value)), sizeof(T));
}
