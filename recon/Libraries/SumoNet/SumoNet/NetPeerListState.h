#pragma once
#include "NetPeerListEntry.h"
#include "string.h"
#include "HostState.h"

namespace SumoNet { class NetId; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

namespace SumoNet {
class NetPeerListState : public SumoNet::HostState
{
public:
    // NetMatch's state slot and the property numbers. Guessed: the names.
    enum
    {
        kSlot = 0,
        kProperty_AddPeer = 0,
        kProperty_RemovePeer = 1
    };

    virtual ~NetPeerListState(); // 0x00477960
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x004779F0
    virtual void Read(SumoNet::NetInPacket&) override; // 0x00477A70
    virtual void WriteProperty(unsigned int, SumoNet::NetOutPacket&) const override; // 0x00477BA0
    virtual void ReadProperty(SumoNet::NetInPacket&) override; // 0x00477BC0
    virtual int CalculateChecksum() const override; // 0x00477CC0

    typedef void (*PeerAddedFn)(const SumoNet::NetAddr &, const SumoNet::NetId &, void *);
    typedef void (*PeerRemovedFn)(const SumoNet::NetId &, void *);
    int FindPeerIndex(const SumoNet::NetId &);
    bool ContainsPeer(const SumoNet::NetId &id) { return FindPeerIndex(id) != -1; }
    void AddPeer(const SumoNet::NetId &, const SumoNet::NetAddr &);  // 0x00477D20
    void RemovePeer(const SumoNet::NetId &);  // 0x00477E40
    void AddPeerToList(const SumoNet::NetAddr &, const SumoNet::NetId &);  // 0x00477F30
    void RemovePeerFromList(const SumoNet::NetId &);  // 0x00477FA0
    void Reset() { m_uPeerCount = 0; memset(m_peers, 0, sizeof(m_peers)); m_pfnPeerAdded = 0; m_pPeerAddedContext = 0; m_pfnPeerRemoved = 0; m_pPeerRemovedContext = 0; }
    NetPeerListState() : m_uPeerCount(0), m_pfnPeerAdded(0), m_pPeerAddedContext(0), m_pfnPeerRemoved(0), m_pPeerRemovedContext(0) { memset(m_peers, 0, sizeof(m_peers)); }

    // ~NetPeerListState();  // 0x004718C0
    // AddPeer(const SumoNet::NetId&, const SumoNet::NetAddr&);  // 0x00477D20
    // RemovePeer(const SumoNet::NetId&);  // 0x00477E40
    // AddPeerToList(const SumoNet::NetAddr&, const SumoNet::NetId&);  // 0x00477F30
    // RemovePeerFromList(const SumoNet::NetId&);  // 0x00477FA0

    unsigned int m_uPeerCount; // +0x8
    SumoNet::NetPeerListEntry m_peers[13]; // +0x10
    PeerAddedFn m_pfnPeerAdded; // +0x148
    void * m_pPeerAddedContext; // +0x14C
    PeerRemovedFn m_pfnPeerRemoved; // +0x150
    void * m_pPeerRemovedContext; // +0x154
};
}
