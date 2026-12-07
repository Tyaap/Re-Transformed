#pragma once
// Hand-written. Two record types of the game data base's tables kept in std::vector statics
// (Libraries/Race/Source/GameDatabase.cpp), and the look-ups that return them.
// DatabaseGroup (16 bytes, GameDatabase::m_GroupData): one column of the "Groups" sheet, filled by
// Populate (from GameDatabase::SetupRacerGroups): the column's name hash, one string cell (Column::GetInt
// returns the cell's pointer), the number of member rows and their array (from the global allocator).
// Type name from the original's symbols (std::vector<DatabaseGroup>); the field names are guessed.
// AnnouncerShout (0x1C bytes, GameDatabase::m_AnnouncerDatabase): one column of the "AnnouncerVO" sheet
// (GameDatabase::SetUpAnnouncerDatabase, AnnouncerShout::Populate): the shout's hash, the dialogue event's
// id followed by the ids of its arguments, how many ids there are, and the argument text (printed when the
// dialogue does not resolve). Type name from the original's symbols; field names guessed. Not verified
// against the running game.

class Column;

struct DatabaseGroup
{
	// the group's name and the hashes of its members: the column's uint cells <prefix>0,
	// <prefix>1, ... that are not "(none)"
	void Populate(Column* column, const char* prefix);   // 0x006D4B40

	unsigned int m_nameHash;        // +0x00
	const char* m_name;             // +0x04 a string cell
	unsigned int m_memberCount;     // +0x08
	unsigned int* m_pMembers;       // +0x0C
};

struct AnnouncerShout
{
	AnnouncerShout()                                        // 0x006D6600
	{
		m_shout = 0;
		m_idCount = 0;
		for (int i = 0; i < 4; ++i)
		{
			m_ids[i] = 0;
		}
		m_arguments = 0;
	}
	// empty (folded with the other empty functions, 0x0075B850)
	~AnnouncerShout()
	{
	}
	// the shout's hash, its "Arguments" text and the Wwise ids of its "\\"-separated parts
	void Populate(Column* column);                        // 0x006E1730

	unsigned int m_shout;           // +0x00
	unsigned int m_ids[4];          // +0x04 the dialogue event, then its arguments
	unsigned int m_idCount;         // +0x14
	const char* m_arguments;        // +0x18
};

// the group whose name hash is the one given (0 when none)
DatabaseGroup* GameDatabase_GetGroupData(int hash);                   // 0x006DAC50
// the announcer shout of the hash (0 when none)
AnnouncerShout* GameDatabase_GetAnnouncerEntry(int hash);             // 0x006DAD90
