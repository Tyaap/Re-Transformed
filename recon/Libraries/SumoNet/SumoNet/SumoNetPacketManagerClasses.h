#pragma once
// Hand-written (docs/Overrides.csv: hand). The SumoNet packet layer: the packet manager, its
// peers and the four managers each peer has (reliable in/out, unreliable in/out).
// Known: the class and member function names (the original's symbols), the sizes (peers 0xEC04 bytes,
// 15 of them; the managers 0x5514, 0x5258, 0xC4 and 0x43D4 bytes) and the bit layouts of the packet
// records. Assumed: the member names, the peer pool's name and which flag bit means what beyond what
// the code tests.
#include "NetInPacket.h"
#include "SumoNetSizedOutPacket.h"

namespace SumoNet
{
	namespace NetPacket
	{
		// the packet types of a match (the first bits of each part; names guessed from the senders and the
		// handlers: NetMatch::client_got_packet / host_got_packet and the receive loop)
		enum Type
		{
			Type_PacketManager = 0,	// the packet manager's records (reliable / unreliable data and acks)
			Type_JoinRequest = 1,
			Type_JoinAccepted = 2,	// sent by the host until the peer has a status; the client starts its join
			Type_JoinData = 3,
			Type_Leave = 4,			// a peer asks to be dropped
			Type_Kick = 5,			// the host drops a peer (with the reason)
			Type_HostLeaving = 6,
			Type_Ping = 7,
			Type_PingReply = 8
		};
	}
	namespace NetReliable
	{
		enum PriorityType
		{
			PriorityType_Default = 20
		};
	}
	namespace NetUnreliable
	{
		// the send queues, highest first (NetUnreliableOutManager::Send walks them down from High)
		enum PriorityType
		{
			PriorityType_Low = 0,
			PriorityType_Medium = 1,
			PriorityType_High = 2
		};
	}
}
namespace SumoNet { class NetPacketManager; }
namespace SumoNet { class NetReliableOutManager; }
namespace SumoNet { class NetUnreliableInManager; }
namespace SumoNet { class NetUnreliableOutManager; }

namespace SumoNet
{
	// a packet handed to the send function of the peer it is for (its owner and data words)
	typedef void (*NetPacketSendCallback)(const NetOutPacket& packet, void* peer, void* data);
	// the header bits the transport adds to a packet of so many bits
	typedef int (*NetPacketHeaderSizeCallback)(int bits, void* data);
	// a packet received on a channel (or acknowledged), with its peer and the callback's data
	typedef void (*NetPacketCallback)(int channel, NetInPacket& packet, void* peer, void* data);
	// HostManager: its states synced (the data given with the callback)
	typedef void (*HostSyncStatesCallback)(void* data);

	// Reliable packets received from one peer: kept (sorted by id) until their channel's callback
	// took them, in id order on an ordered channel and whole on a fragmented one; the ids are
	// acknowledged until the peer acknowledges the acknowledgement.
	class NetReliableInManager
	{
	public:
		enum
		{
			MAX_PACKETS = 0x80,
			RECEIVED_ID_MAX = 0x200,
			NUM_CHANNELS = 16
		};

		struct Packet
		{
			Packet() {}
			~Packet() {}

			unsigned int m_id : 12;
			unsigned int m_channel : 4;
			unsigned int m_handled : 1;
			NetSizedOutPacket<131> m_packet;            // +0x04
		};

		struct ReceivedId
		{
			unsigned int m_id : 12;
			unsigned int m_channel : 4;
			unsigned int m_acked : 1;                   // its acknowledgement went out
		};

		struct Channel
		{
			NetPacketCallback m_callback;
			void* m_pData;                              // +0x04
			int m_initialised;                          // +0x08
			unsigned int m_ordered : 1;                 // +0x0C
			unsigned int m_fragmented : 1;
		};

		NetReliableInManager() { Clear(); }
		~NetReliableInManager() {}

		void Clear() { m_pPeer = 0; }
		void Release() { m_pPeer = 0; }
		void Init(NetPacketSendCallback send, void* peer, void* data)
		{
			m_ackAckId = 0;
			m_nextOrderedId = 0;
			m_numPackets = 0;
			m_numReceivedIds = 0;
			m_pPeer = peer;
			m_send = send;
			m_pSendData = data;
			for (int i = 0; i < NUM_CHANNELS; ++i)
			{
				m_channels[i].m_initialised = 0;
			}
		}
		void InitChannel(int channel, bool ordered, bool fragmented)
		{
			m_channels[channel].m_ordered = ordered;
			m_channels[channel].m_fragmented = fragmented;
			m_channels[channel].m_callback = 0;
			m_channels[channel].m_initialised = 1;
		}
		void RegisterCallback(int channel, NetPacketCallback callback, void* data)
		{
			m_channels[channel].m_callback = callback;
			m_channels[channel].m_pData = data;
		}
		void UnregisterCallback(int channel) { m_channels[channel].m_callback = 0; }
		void UpdateCallbacks();                                     // 0x004834D0
		void SendAcks();                                            // 0x004836B0
		void ReadAckAck(NetInPacket& packet);                       // 0x00483790
		void ReadReliable(NetInPacket& packet);                     // 0x00483860
		bool FindPacket(int id, int& index) const;                  // 0x00483B80
		void UpdateNextOrderedId(int id);                           // in line only (console build: the same name)
		void RecvFragmentedPacket(int index);                       // 0x00483C10

		void* m_pPeer;
		NetPacketSendCallback m_send;                   // +0x04
		void* m_pSendData;                              // +0x08
		unsigned short m_numPackets;                    // +0x0C
		unsigned short m_numReceivedIds;                // +0x0E
		Packet m_packets[MAX_PACKETS];                  // +0x10
		ReceivedId m_receivedIds[RECEIVED_ID_MAX];      // +0x4C10
		unsigned int m_ackAckId : 12;                   // +0x5410: the newest id the peer knows we acked
		unsigned int m_nextOrderedId : 12;
		Channel m_channels[NUM_CHANNELS];               // +0x5414
	};

	// Reliable packets for one peer: kept until the peer acknowledges them and sent again by
	// priority (a packet's score grows by its priority on each send round); a big packet goes as
	// up to 15 fragments of 0x400 bits.
	class NetReliableOutManager
	{
	public:
		enum
		{
			MAX_PACKETS = 0x80,
			NUM_CHANNELS = 16,
			FRAGMENT_BITS = 0x400
		};

		struct Packet
		{
			Packet() {}
			~Packet() {}

			unsigned int m_id : 12;
			unsigned int m_channel : 4;
			unsigned int m_numFragments : 4;            // set on the first fragment
			unsigned int m_firstId : 12;                // the id of the first fragment
			NetSizedOutPacket<128> m_packet;            // +0x04
			unsigned int m_score : 24;                  // +0x94: 0 once sent
			unsigned int m_priority : 12;               // +0x98
			NetPacketCallback m_onAck;                  // +0x9C
			void* m_pAckData;                           // +0xA0
		};

		struct ChannelFlags
		{
			unsigned int m_initialised : 1;
			unsigned int m_ordered : 1;
			unsigned int m_fragmented : 1;
		};

		NetReliableOutManager() { Clear(); }
		~NetReliableOutManager() {}

		void Clear() { m_error = false; m_pPeer = 0; }
		void Release() { m_error = false; m_pPeer = 0; }
		bool IsError() const { return m_error; }
		void Init(NetPacketSendCallback send, void* peer, void* data, NetPacketHeaderSizeCallback headerSize)
		{
			m_nextId = 0;
			m_numPackets = 0;
			m_pPeer = peer;
			m_send = send;
			m_pSendData = data;
			m_headerSize = headerSize;
			for (int i = 0; i < NUM_CHANNELS; ++i)
			{
				m_channels[i].m_initialised = 0;
			}
		}
		void InitChannel(int channel, bool ordered, bool fragmented)
		{
			m_channels[channel].m_initialised = 1;
			m_channels[channel].m_ordered = ordered;
			m_channels[channel].m_fragmented = fragmented;
		}
		int Send(int bits);                                         // 0x004825E0
		void ReadAcks(NetInPacket& packet);                         // 0x00482860
		void SendFragmented(const NetOutPacket* packet, int channel, NetReliable::PriorityType priority,
			NetPacketCallback onAck, void* ackData);    // 0x004829A0
		Packet* AddPacket(const NetOutPacket* packet, int channel, NetReliable::PriorityType priority,
			NetPacketCallback onAck, void* ackData);      // 0x00482B20
		Packet* GetNextPacketToSend();                              // 0x00482C50
		unsigned int GetOldestPacketId() const;                     // 0x00482CB0
		void Send(const NetOutPacket* packet, int channel, NetReliable::PriorityType priority,
			NetPacketCallback onAck, void* ackData)
		{
			if (m_channels[channel].m_fragmented)
			{
				SendFragmented(packet, channel, priority, onAck, ackData);
			}
			else if (m_numPackets < MAX_PACKETS)
			{
				AddPacket(packet, channel, priority, onAck, ackData);
			}
			else
			{
				m_error = true;
			}
		}

		void* m_pPeer;
		NetPacketSendCallback m_send;                   // +0x04
		void* m_pSendData;                              // +0x08
		NetPacketHeaderSizeCallback m_headerSize;       // +0x0C
		unsigned short m_error : 1;                     // +0x10: a packet did not fit
		unsigned short m_numPackets;                    // +0x12
		Packet m_packets[MAX_PACKETS];                  // +0x14
		unsigned int m_nextId : 12;                     // +0x5214
		ChannelFlags m_channels[NUM_CHANNELS];          // +0x5218
	};

	// Unreliable packets from one peer, handed straight to their channel's callback (on an
	// ordered channel only when newer than the last one).
	class NetUnreliableInManager
	{
	public:
		enum
		{
			NUM_CHANNELS = 16
		};

		struct Channel
		{
			NetPacketCallback m_callback;
			void* m_pData;                              // +0x04
			unsigned int m_initialised : 1;             // +0x08
			unsigned int m_ordered : 1;
			unsigned int m_lastSequence : 10;
		};

		NetUnreliableInManager() { Clear(); }
		~NetUnreliableInManager() {}

		void Clear() { m_pPeer = 0; }
		void Release() { m_pPeer = 0; }
		void Init(void* peer)
		{
			m_pPeer = peer;
			for (int i = 0; i < NUM_CHANNELS; ++i)
			{
				m_channels[i].m_initialised = 0;
			}
		}
		void InitChannel(int channel, bool ordered)
		{
			m_channels[channel].m_initialised = 1;
			m_channels[channel].m_ordered = ordered;
			m_channels[channel].m_lastSequence = 0;
			m_channels[channel].m_callback = 0;
		}
		void RegisterCallback(int channel, NetPacketCallback callback, void* data)
		{
			m_channels[channel].m_callback = callback;
			m_channels[channel].m_pData = data;
		}
		void UnregisterCallback(int channel) { m_channels[channel].m_callback = 0; }
		void Read(NetInPacket& packet);                             // 0x00483DF0

		void* m_pPeer;
		Channel m_channels[NUM_CHANNELS];               // +0x04
	};

	// Unreliable packets for one peer, queued until the next send round (by priority, oldest
	// first) or until their lifetime runs out.
	class NetUnreliableOutManager
	{
	public:
		enum
		{
			MAX_PACKETS = 0x20,
			NUM_CHANNELS = 16
		};

		struct Packet
		{
			Packet() {}
			~Packet() {}

			unsigned int m_sequence : 10;               // its channel's sequence (ordered channels)
			unsigned int m_channel : 4;
			unsigned int m_priority : 2;
			unsigned int m_lifetime : 10;               // ms, 0 for none
			unsigned int m_warned : 1;
			unsigned int m_id : 16;                     // +0x04
			int m_time;                                 // +0x08: when it was queued
			NetSizedOutPacket<512> m_packet;            // +0x0C
		};

		struct ChannelFlags
		{
			unsigned int m_initialised : 1;
			unsigned int m_ordered : 1;
			unsigned int m_sequence : 10;
		};

		NetUnreliableOutManager() { Clear(); }
		~NetUnreliableOutManager() {}

		void Clear() { m_pPeer = 0; }
		void Release() { m_pPeer = 0; }
		void Init(NetPacketSendCallback send, void* peer, void* data, NetPacketHeaderSizeCallback headerSize)
		{
			m_nextId = 0;
			m_numPackets = 0;
			m_pPeer = peer;
			m_send = send;
			m_pSendData = data;
			m_headerSize = headerSize;
			for (int i = 0; i < NUM_CHANNELS; ++i)
			{
				m_channels[i].m_initialised = 0;
			}
		}
		void InitChannel(int channel, bool ordered)
		{
			m_channels[channel].m_initialised = 1;
			m_channels[channel].m_ordered = ordered;
			m_channels[channel].m_sequence = 0;
		}
		void Send(const NetOutPacket* packet, int channel, NetUnreliable::PriorityType priority, int lifetime);   // 0x00482E40
		int Send(int bits, NetUnreliable::PriorityType minPriority);   // 0x00482FE0
		bool FindNextSendPacket(NetUnreliable::PriorityType priority, int& index);   // 0x00483280
		void UpdateWarnings();                                      // 0x00483310
		void UpdateExpirations();                                   // 0x004833D0

		void* m_pPeer;
		NetPacketSendCallback m_send;                   // +0x04
		void* m_pSendData;                              // +0x08
		NetPacketHeaderSizeCallback m_headerSize;       // +0x0C
		unsigned short m_nextId;                        // +0x10
		unsigned short m_numPackets;                    // +0x12
		Packet m_packets[MAX_PACKETS];                  // +0x14
		ChannelFlags m_channels[NUM_CHANNELS];          // +0x4394
	};

	// Up to N objects kept in fixed slots, found by an id: the slots in use are listed sorted by
	// their ids (a binary search finds one), the free slots follow them in the same list.
	template <typename T, int N>
	class NetSortedPool
	{
	public:
		// every slot free, in order
		NetSortedPool()
		{
			m_count = 0;
			for (int i = 0; i < N; ++i)
			{
				m_slots[i] = static_cast<unsigned char>(i);
			}
		}

		~NetSortedPool();                                           // 0x0047AD00 (Peer, 15)

		bool Find(const void* const& id, int& index) const;         // 0x0047AC80 (Peer, 15)
		int Insert();                                               // 0x0047AAF0 (Peer, 15)
		void RemoveAt(int index);                                   // 0x0047AB60 (Peer, 15)

		// every object destroyed, every slot free again in order
		void Clear()
		{
			for (int i = 0; i < m_count; ++i)
			{
				GetSlot(m_slots[i]).~T();
			}
			m_count = 0;
			for (int i = 0; i < N; ++i)
			{
				m_slots[i] = static_cast<unsigned char>(i);
			}
		}

		int GetCount() const { return m_count; }
		int GetFreeSlot() const { return m_slots[m_count]; }
		T& GetSlot(int slot) { return reinterpret_cast<T*>(m_storage)[slot]; }
		const T& GetSlot(int slot) const { return reinterpret_cast<const T*>(m_storage)[slot]; }
		T& operator[](int index) { return GetSlot(m_slots[index]); }
		T* Get(const void* id)
		{
			int index;
			Find(id, index);
			return &(*this)[index];
		}
		const T& operator[](int index) const { return GetSlot(m_slots[index]); }

		unsigned char m_storage[N * sizeof(T)];
		const void* m_ids[N];
		unsigned char m_slots[N];
		unsigned char m_count;
	};

	// The packets of every peer of a session: two kinds of channel (reliable, unreliable), 16 of
	// each; a channel's settings and callback are given to every peer registered then or later.
	class NetPacketManager
	{
	public:
		NetPacketManager() : m_send(0) {}

		enum DeliveryType
		{
			DeliveryType_Reliable = 0,
			DeliveryType_Unreliable = 1,
			DeliveryType_ForceInt = 0x7FFFFFFF
		};

		enum
		{
			MAX_PEERS = 15,
			NUM_CHANNELS = 16
		};

		// one manager of each kind: the reliable out one at +0x5514, the unreliable in one at
		// +0xA76C, the unreliable out one at +0xA830
		struct Peer : public NetReliableInManager, public NetReliableOutManager, public NetUnreliableInManager, public NetUnreliableOutManager
		{
			Peer();                                                 // 0x0047ABC0
			~Peer();                                                // 0x00479830
		};

		struct Channel
		{
			NetPacketCallback m_callback;
			void* m_pData;                              // +0x04
			unsigned int m_initialised : 1;             // +0x08
			unsigned int m_ordered : 1;
			unsigned int m_fragmented : 1;
		};

		void Init(NetPacketSendCallback send, void* data, NetPacketHeaderSizeCallback headerSize);   // 0x00479790
		bool IsInitialised() const { return m_send != 0; }
		// every peer gone and the send callback cleared (NetParty::Reset)
		void Reset()
		{
			m_peers.Clear();
			m_send = 0;
		}
		bool IsInitialised(DeliveryType type, int channel) const
		{
			if (type == DeliveryType_Reliable)
			{
				return m_reliableChannels[channel].m_initialised != 0;
			}
			return m_unreliableChannels[channel].m_initialised != 0;
		}
		bool IsError() const;                                       // 0x004798E0
		void InitChannel(DeliveryType type, int channel, bool ordered, bool fragmented);   // 0x00479930
		void RegisterCallback(DeliveryType type, int channel, NetPacketCallback callback, void* data);   // 0x00479AA0
		void UnregisterCallback(DeliveryType type, int channel);    // 0x00479B60
		void RegisterPeer(const void* id);                        // 0x00479BF0
		void UpdateCallbacks();                                     // 0x0047A250
		void ReliableSend(const void* peer, const NetOutPacket& packet, int channel, NetReliable::PriorityType priority,
			NetPacketCallback onAck, void* ackData);  // 0x0047A490
		void BroadcastReliable(const NetOutPacket& packet, int channel, NetReliable::PriorityType priority,
			NetPacketCallback onAck, void* ackData);   // 0x0047A520
		void Send(const void* id, int bits);                      // 0x0047A5B0
		void Read(const void* id, NetInPacket& packet);           // 0x0047A810
		static int SizeOfHeader(int bits, void* manager);           // 0x0047A8B0
		static void SendReliableAck(const NetOutPacket& packet, void* peer, void* manager);   // 0x0047A8E0
		static void SendReliable(const NetOutPacket& packet, void* peer, void* manager);      // 0x0047A930
		static void SendUnreliable(const NetOutPacket& packet, void* peer, void* manager);    // 0x0047A9F0
		static void RecvReliableAck(int channel, NetInPacket& packet, void* peer, void* manager);   // 0x0047AAB0

		Peer* FindPeer(const void* peer) { return m_peers.Get(peer); }
		void UnreliableSend(const void* peer, const NetOutPacket& packet, int channel, NetUnreliable::PriorityType priority, int lifetime)
		{
			FindPeer(peer)->NetUnreliableOutManager::Send(&packet, channel, priority, lifetime);
		}

		NetPacketSendCallback m_send;
		void* m_pSendData;                                          // +0x04
		NetPacketHeaderSizeCallback m_headerSize;                   // +0x08
		NetSortedPool<Peer, MAX_PEERS> m_peers;                     // +0x0C
		Channel m_reliableChannels[NUM_CHANNELS];                   // +0xDD494
		Channel m_unreliableChannels[NUM_CHANNELS];                 // +0xDD554
	};
}
