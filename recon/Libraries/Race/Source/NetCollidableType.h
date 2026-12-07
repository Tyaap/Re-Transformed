#pragma once
// Hand-written. The kinds of network collidable phantom (the original's NetCollidable::ENetCollidableType, the NetCollisionManager's key).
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

	// a collidable's network id: the owner in the low four bits, the owner's running index above (the Wii U
	// NetCollidable::NetCollidableUID, 2 bytes, passed by value; field name guessed)
	struct NetCollidableUID
	{
		unsigned short m_value;
	};
}

// a static in the header: the PC original has 156 copies (with the NetCollidable statics' files). Guessed: the name.
// the network collidable phantom kinds
static const char* s_NetCollidablePhantomNames[4] =
{
	"NET_COLLIDABLE_PHANTOM_WEAPON_POD", "NET_COLLIDABLE_PHANTOM_WEAPON", "NET_COLLIDABLE_PHANTOM_WEAPON_CONTINUAL",
	"NET_COLLIDABLE_PHANTOM_TRIGGER"
};
