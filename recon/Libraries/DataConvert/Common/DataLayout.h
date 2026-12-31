#pragma once
// The layouts of the classes in the data files: each member's offset in the file (the 32-bit game's) and in this build.
// In a 32-bit build the two are checked to be the same when this is compiled, which is what keeps the files readable there.
#include <stddef.h>
#include <type_traits>
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSceneRef.h"

namespace DataConvert
{
	struct SetupPointerTable;

	enum MemberKind
	{
		kMember_Plain,     // the same bytes in both
		kMember_Pointer,   // one pointer or an array of them
		kMember_Nested,    // one object with its own layout or an array of them
		kMember_ClassSize  // the size of the whole object's class
	};

	// how many objects a pointer points to, or a trailing array has
	enum CountKind
	{
		kCount_None,       // not followed: plain data, another resource, or an object another pointer leads to
		kCount_Member,     // the number in the member at m_count
		kCount_ToNext,     // up to the next place anything points to (a table whose length is not in the file)
		kCount_ToNextByType,   // the same, of the layout m_pSelect gives for the number in the member at m_count
		kCount_Relocated,      // a table of pointers: as many as follow each other with a relocation, up to the next place
		kCount_One,
		kCount_Number,     // not followed; a value without a relocation is a number (an id, looked up after loading)
		kCount_ByType      // one, of the layout m_pSelect gives for the number in the member at m_count
	};

	struct Member
	{
		MemberKind m_kind;
		unsigned int m_fileOffset;
		size_t m_offset;
		size_t m_size;             // in this build, the whole array
		const SetupPointerTable* m_pLayout;   // the nested or pointed to object's
		CountKind m_countKind;
		size_t m_count;            // the counting member's offset in this build
		const SetupPointerTable* (*m_pSelect)(unsigned int);
	};

	struct SetupPointerTable
	{
		const char* m_pName;
		unsigned int m_fileSize;
		size_t m_size;
		size_t m_align;
		const Member* m_pMembers;
		unsigned int m_memberCount;
	};

	// A class's layout, for the members that are objects of it: specialized by DC_BEGIN. A class without pointers has none and
	// is listed with DC_PLAIN_CLASS (recon/DataLayouts checks these).
	template <class T> struct LayoutOf { static constexpr bool kKnown = false; };
	template <class T> struct IsPlainClass : std::false_type {};

	// the layout of a table of pointers
	extern const SetupPointerTable g_PointerLayout;

	// a chunk's object by its resource type, 0 for a type not known
	const SetupPointerTable* FindResourceLayout(unsigned int type);

	// a SumoTool file's chunk by its four character code, 0 for a code not known; the navigation data
	const SetupPointerTable* FindSumoToolLayout(unsigned int id);
	const SetupPointerTable* GetNavigationLayout();

	// every layout of each kind of file, for the tests
	const SetupPointerTable* const* GetAllLayouts(unsigned int* count);
	const SetupPointerTable* const* GetSumoToolLayouts(unsigned int* count);
	const SetupPointerTable* const* GetNavigationLayouts(unsigned int* count);

	template <class T> struct IsPointer : std::is_pointer<T> {};
	template <class T> struct IsPointer<SlResPtr<T> > : std::true_type {};
	template <class T> struct IsPointer<SlSceneRef<T> > : std::true_type {};

	template <class T, size_t kFileOffset, size_t kOffset>
	constexpr Member MakePlain()
	{
		static_assert(!IsPointer<std::remove_all_extents_t<T> >::value, "a pointer listed as plain data");
		static_assert(sizeof(void*) != 4 || kFileOffset == kOffset, "layout of a class in the data files");
		return Member{ kMember_Plain, kFileOffset, kOffset, sizeof(T), 0, kCount_None, 0, 0 };
	}

	template <class T, size_t kFileOffset, size_t kOffset>
	constexpr Member MakePointer(const SetupPointerTable* layout, CountKind countKind, size_t count, const SetupPointerTable* (*select)(unsigned int) = 0)
	{
		static_assert(IsPointer<std::remove_all_extents_t<T> >::value, "not a pointer");
		static_assert(sizeof(void*) != 4 || kFileOffset == kOffset, "layout of a class in the data files");
		return Member{ kMember_Pointer, kFileOffset, kOffset, sizeof(T), layout, countKind, count, select };
	}

	template <class T, size_t kFileOffset, size_t kOffset>
	constexpr Member MakeNested(const SetupPointerTable* layout, CountKind countKind, size_t count)
	{
		static_assert(sizeof(void*) != 4 || kFileOffset == kOffset, "layout of a class in the data files");
		return Member{ kMember_Nested, kFileOffset, kOffset, sizeof(T), layout, countKind, count, 0 };
	}

	// a member by its type: a pointer (not followed), an object with a layout of its own, or plain data
	template <class T> struct ItemOf { typedef std::remove_cv_t<std::remove_all_extents_t<T> > Type; };

	template <class T, size_t kFileOffset, size_t kOffset, bool kPointer, bool kLayout> struct FieldMaker
	{
		typedef typename ItemOf<T>::Type Item;
		static_assert((!std::is_class<Item>::value && !std::is_union<Item>::value) || IsPlainClass<Item>::value, "a class without a layout");
		static constexpr Member Make() { return MakePlain<T, kFileOffset, kOffset>(); }
	};
	template <class T, size_t kFileOffset, size_t kOffset, bool kLayout> struct FieldMaker<T, kFileOffset, kOffset, true, kLayout>
	{
		static constexpr Member Make() { return MakePointer<T, kFileOffset, kOffset>(0, kCount_None, 0); }
	};
	template <class T, size_t kFileOffset, size_t kOffset> struct FieldMaker<T, kFileOffset, kOffset, false, true>
	{
		static constexpr Member Make() { return MakeNested<T, kFileOffset, kOffset>(&LayoutOf<typename ItemOf<T>::Type>::kLayout, kCount_None, 0); }
	};

	template <class T, size_t kFileOffset, size_t kOffset>
	constexpr Member MakeField()
	{
		typedef typename ItemOf<T>::Type Item;
		return FieldMaker<T, kFileOffset, kOffset, IsPointer<Item>::value, LayoutOf<Item>::kKnown>::Make();
	}

	template <class T, size_t kFileSize, size_t kMembers>
	constexpr SetupPointerTable MakeLayout(const char* name, const Member (&members)[kMembers])
	{
		static_assert(sizeof(void*) != 4 || kFileSize == sizeof(T), "size of a class in the data files");
		return SetupPointerTable{ name, kFileSize, sizeof(T), alignof(T), members, kMembers };
	}

	// one entry of a table of pointers to objects
	template <class T> struct PointerTo
	{
		static constexpr Member kMembers[] = { MakePointer<T*, 0, 0>(&LayoutOf<T>::kLayout, kCount_One, 0) };
		static constexpr SetupPointerTable kLayout = MakeLayout<T*, 4>("pointer", kMembers);
	};
}

// A class's members, each with its offset in the files; then the class with its size there
#define DC_MEMBERS(T) static constexpr DataConvert::Member k##T##_Members[] =
#define DC_LAYOUT(T, fileSize) static constexpr DataConvert::SetupPointerTable k##T = DataConvert::MakeLayout<T, fileSize>(#T, k##T##_Members)

// plain data
#define DC_PLAIN(T, member, fileOffset) DataConvert::MakePlain<decltype(T::member), fileOffset, offsetof(T, member)>()
// a pointer to plain data, to another resource, or to an object that another pointer leads to
#define DC_POINTER(T, member, fileOffset) \
	DataConvert::MakePointer<decltype(T::member), fileOffset, offsetof(T, member)>(0, DataConvert::kCount_None, 0)
// a pointer to an array of objects, their number in another member
#define DC_ARRAY(T, member, fileOffset, Item, countMember) \
	DataConvert::MakePointer<decltype(T::member), fileOffset, offsetof(T, member)>(&k##Item, DataConvert::kCount_Member, offsetof(T, countMember))
// a pointer to a table of pointers
#define DC_POINTER_TABLE(T, member, fileOffset) \
	DataConvert::MakePointer<decltype(T::member), fileOffset, offsetof(T, member)>(&DataConvert::g_PointerLayout, DataConvert::kCount_ToNext, 0)
// the same, their number in another member
#define DC_POINTER_ARRAY(T, member, fileOffset, countMember) \
	DataConvert::MakePointer<decltype(T::member), fileOffset, offsetof(T, member)>(&DataConvert::g_PointerLayout, DataConvert::kCount_Member, offsetof(T, countMember))
// a pointer to one object whose layout select(the number in typeMember) gives
#define DC_BY_TYPE(T, member, fileOffset, select, typeMember) \
	DataConvert::MakePointer<decltype(T::member), fileOffset, offsetof(T, member)>(0, DataConvert::kCount_ByType, offsetof(T, typeMember), select)
// an object with pointers of its own, or an array of them
#define DC_NESTED(T, member, fileOffset, Item) \
	DataConvert::MakeNested<decltype(T::member), fileOffset, offsetof(T, member)>(&k##Item, DataConvert::kCount_None, 0)
// the array a class ends with, as long as another member says
#define DC_TRAILING(T, member, fileOffset, Item, countMember) \
	DataConvert::MakeNested<decltype(T::member), fileOffset, offsetof(T, member)>(&k##Item, DataConvert::kCount_Member, offsetof(T, countMember))
// the base class, first in the object
#define DC_BASE(Base) DataConvert::MakeNested<Base, 0, 0>(&k##Base, DataConvert::kCount_None, 0)

// The same for a class whose layout other files' members find by its type (LayoutOf), outside any namespace:
//   DC_BEGIN(Class) DC_IN(Base) DC_FIELD(m_member, 0x10) ... DC_END(0x40)
#define DC_BEGIN(T) \
	template <> struct DataConvert::LayoutOf<T> \
	{ \
		typedef T Class; \
		static constexpr bool kKnown = true; \
		static constexpr const char* kName = #T; \
		static constexpr DataConvert::Member kMembers[] = {
#define DC_END(fileSize) \
		}; \
		static constexpr DataConvert::SetupPointerTable kLayout = DataConvert::MakeLayout<Class, fileSize>(kName, kMembers); \
	};
// for every instance of a class template: DC_BEGIN_TEMPLATE(Array<T>)
#define DC_BEGIN_TEMPLATE(C) \
	template <class T> struct DataConvert::LayoutOf<C > \
	{ \
		typedef C Class; \
		static constexpr bool kKnown = true; \
		static constexpr const char* kName = #C; \
		static constexpr DataConvert::Member kMembers[] = {
#define DC_PLAIN_CLASS(T) template <> struct DataConvert::IsPlainClass<T> : std::true_type {};
#define DC_FIELD(member, fileOffset) DataConvert::MakeField<decltype(Class::member), fileOffset, offsetof(Class, member)>(),
// the class's size as the file's writer knew it
#define DC_CLASS_SIZE(member, fileOffset) \
	DataConvert::Member{ DataConvert::kMember_ClassSize, fileOffset, offsetof(Class, member), sizeof(Class::member), 0, DataConvert::kCount_None, 0, 0 },
// a pointer that is a number until the object is set up
#define DC_NUMBER(member, fileOffset) \
	DataConvert::MakePointer<decltype(Class::member), fileOffset, offsetof(Class, member)>(0, DataConvert::kCount_Number, 0),
// a pointer to an array of objects, their number in another member; to one object
#define DC_ITEMS(member, fileOffset, Item, countMember) \
	DataConvert::MakePointer<decltype(Class::member), fileOffset, offsetof(Class, member)>(&DataConvert::LayoutOf<Item>::kLayout, DataConvert::kCount_Member, offsetof(Class, countMember)),
#define DC_ONE(member, fileOffset, Item) \
	DataConvert::MakePointer<decltype(Class::member), fileOffset, offsetof(Class, member)>(&DataConvert::LayoutOf<Item>::kLayout, DataConvert::kCount_One, 0),
// a pointer to a table of pointers, their number in another member
#define DC_POINTERS(member, fileOffset, countMember) \
	DataConvert::MakePointer<decltype(Class::member), fileOffset, offsetof(Class, member)>(&DataConvert::g_PointerLayout, DataConvert::kCount_Member, offsetof(Class, countMember)),
// a pointer to an array of objects that ends at the next place anything points to, to a table of pointers as long as they are relocated
#define DC_ITEMS_TO_NEXT(member, fileOffset, Item) \
	DataConvert::MakePointer<decltype(Class::member), fileOffset, offsetof(Class, member)>(&DataConvert::LayoutOf<Item>::kLayout, DataConvert::kCount_ToNext, 0),
#define DC_POINTERS_RELOCATED(member, fileOffset) \
	DataConvert::MakePointer<decltype(Class::member), fileOffset, offsetof(Class, member)>(&DataConvert::g_PointerLayout, DataConvert::kCount_Relocated, 0),
// a pointer to a table of pointers to one object each, their number in another member
#define DC_POINTERS_TO(member, fileOffset, Item, countMember) \
	DataConvert::MakePointer<decltype(Class::member), fileOffset, offsetof(Class, member)>(&DataConvert::PointerTo<Item>::kLayout, DataConvert::kCount_Member, offsetof(Class, countMember)),
// a pointer to one object, or to objects up to the next place anything points to, whose layout select(the number in typeMember) gives
#define DC_ONE_BY_TYPE(member, fileOffset, select, typeMember) \
	DataConvert::MakePointer<decltype(Class::member), fileOffset, offsetof(Class, member)>(0, DataConvert::kCount_ByType, offsetof(Class, typeMember), select),
#define DC_TO_NEXT_BY_TYPE(member, fileOffset, select, typeMember) \
	DataConvert::MakePointer<decltype(Class::member), fileOffset, offsetof(Class, member)>(0, DataConvert::kCount_ToNextByType, offsetof(Class, typeMember), select),
// the base class first in the object; another one, by a member of it
#define DC_IN(Base) DataConvert::MakeNested<Base, 0, 0>(&DataConvert::LayoutOf<Base>::kLayout, DataConvert::kCount_None, 0),
#define DC_SECOND_BASE(Base, fileOffset, member) \
	DataConvert::MakeNested<Base, fileOffset, offsetof(Class, member) - offsetof(Base, member)>(&DataConvert::LayoutOf<Base>::kLayout, DataConvert::kCount_None, 0),
