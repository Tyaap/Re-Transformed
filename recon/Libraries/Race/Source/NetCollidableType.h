#pragma once
// The kinds of network collidable phantom (the original's NetCollidable::ENetCollidableType, the NetCollisionManager's key).
// Names and values from the header-static name table (s_NetCollidablePhantomNames below).
namespace NetCollidable
{
	enum ENetCollidableType
	{
		NET_COLLIDABLE_PHANTOM_WEAPON_POD = 0,
		NET_COLLIDABLE_PHANTOM_WEAPON = 1,
		NET_COLLIDABLE_PHANTOM_WEAPON_CONTINUAL = 2,
		NET_COLLIDABLE_PHANTOM_TRIGGER = 3,
	};

	// a collidable's network id: the owner in the low four bits, the owner's running index above (field name guessed)
	struct NetCollidableUID
	{
		// m_value: the owner's peer index. Guessed: the name.
		enum
		{
			kOwnerMask = 0xF
		};

		unsigned short m_value;
	};

	// a copy in each file that uses it: Racer.cpp 0x00BCF688, WeaponManager.cpp 0x00BCF988, Race_GameTypeConga.cpp
	// 0x00C4AFE8, NetCollidable.cpp 0x00C4BB5C, TriggerPhantomNode.cpp 0x00EBFFE8, WeaponPodNode.cpp 0x00EC1BE4
	static NetCollidableUID kInvalidUID;
}

// the network collidable phantom kinds, in ENetCollidableType order. Guessed: the name.
static const char* s_NetCollidablePhantomNames[4] =
{
	"NET_COLLIDABLE_PHANTOM_WEAPON_POD", "NET_COLLIDABLE_PHANTOM_WEAPON", "NET_COLLIDABLE_PHANTOM_WEAPON_CONTINUAL",
	"NET_COLLIDABLE_PHANTOM_TRIGGER"
};
