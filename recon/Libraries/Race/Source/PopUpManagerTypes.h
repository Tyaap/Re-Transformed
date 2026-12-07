#pragma once
// Hand-written. PopUpManager's queues (Libraries/Race/Source/ErrorHandlingManager.cpp): the open requests
// (+0xD8, a Se_TSortedDataArray ordered by priority), the close requests (+0x100, a
// Se_TDataArray of dialog ids) and the request being shown (+0x120).
// Known: the sizes and the members the PopUpManager functions use. Guessed: the names. Not
// verified against the running game.
#include "SeCore/Common/Se_TSortedDataArray.h"
#include "SlMemory/Common/SlMemory.h"

// a dialog definition (0x28-byte records, the id first); PopupList.
struct PopUpDialogDef
{
	unsigned int m_id;          // Hash("kQUIT_APP")
	unsigned int m_textSheet;   // the text scene of its strings (Hash("NETWORKTEXT"))
	unsigned int m_priority;    // a queued dialog of a higher priority goes first
	unsigned int m_header;
	unsigned int m_body;
	unsigned int m_buttons[5];  // the option texts, 0 past the last
};

// a queued request (0x2C bytes; copied to +0x120 when it is shown); the original's name StackDlg
struct StackDlg
{
	union
	{
		const PopUpDialogDef* m_dialog;       // +0x00 the definition
		const void* m_pDialogRecord;            // +0x00 the same, as PopUpManager::FindDialog returns it
	};
	void (*m_onClose)(void*, int);             // +0x04
	void (*m_onCancel)(void*);                 // +0x08
	void* m_data;                               // +0x0C
	int m_pad;                                  // +0x10
	unsigned int m_returnFocus;                 // +0x14
	int m_backIndex;                            // +0x18
	int m_defaultButton;                        // +0x1C
	int m_platformDialog;                       // +0x20
	int m_displayed;                            // +0x24
	int m_allPads;                              // +0x28

	// the queue order (Se_TSortedDataArray::Sort): true when this request goes behind `other`, i.e. it has
	// no definition or a priority not above other's (requests without a definition last)
	inline bool CompareLessThan(const StackDlg& other) const
	{
		if (m_dialog == 0)
		{
			return false;
		}
		if (other.m_dialog == 0)
		{
			return true;
		}
		return m_dialog->m_priority >= other.m_dialog->m_priority;
	}
};
