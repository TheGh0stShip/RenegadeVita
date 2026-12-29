// POSIX/Vita replacement for the original Win32 Registry boundary.
//
// Combat and Commando retain RegistryClass as their configuration API.  Vita
// has no registry, so this store preserves the original API. The lifecycle
// configures durable mission-rank storage below user/config; other native
// preference providers keep their existing persistence ownership.

#include "registry.h"
#include "renegade_mission_ranks.h"
#include "renegade_movie_unlocks.h"
#include "renegade_quicksave_slot.h"
#if defined(__vita__)
#include "a30_vita_runtime.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// This helper is originally owned by Commando/init.cpp.  Pulling that entire
// desktop process/bootstrap translation unit into the Vita runtime would also
// pull its Win32 command-line and window lifecycle.  Keep its small, original
// registry-key composition behaviour at the already-established registry
// platform boundary instead.
// Desktop Combat/debug.cpp owns this process-global setting alongside its
// Win32 log window.  The Vita build deliberately excludes that UI owner, so
// retain the exact storage contract with the registry boundary.
char DefaultRegistryModifier[1024] = {""};

char *Build_Registry_Location_String(char *base, char *modifier, char *sub)
{
	static char whole_registry_string[1024];

	if (base == NULL || sub == NULL) {
		return NULL;
	}
	if (modifier == NULL) {
		modifier = DefaultRegistryModifier;
	}

	whole_registry_string[0] = 0;
	if (*base != 0) {
		strncpy(whole_registry_string, base, sizeof(whole_registry_string) - 1U);
		whole_registry_string[sizeof(whole_registry_string) - 1U] = 0;
	}
	if (modifier != NULL && *modifier != 0) {
		strncat(whole_registry_string, "\\", sizeof(whole_registry_string) - strlen(whole_registry_string) - 1U);
		strncat(whole_registry_string, modifier, sizeof(whole_registry_string) - strlen(whole_registry_string) - 1U);
	}
	if (*sub != 0) {
		strncat(whole_registry_string, "\\", sizeof(whole_registry_string) - strlen(whole_registry_string) - 1U);
		strncat(whole_registry_string, sub, sizeof(whole_registry_string) - strlen(whole_registry_string) - 1U);
	}
	return whole_registry_string;
}

namespace {

enum {
	MAX_REGISTRY_KEYS = 64,
	MAX_REGISTRY_VALUES = 128,
	MAX_REGISTRY_NAME = 96,
	MAX_REGISTRY_VALUE = 512
};

struct RegistryValue {
	char name[MAX_REGISTRY_NAME];
	// Keep a terminator even if a full binary payload is read back as text.
	char value[MAX_REGISTRY_VALUE + 1];
	int binary_size;
};

struct RegistryStore {
	// Most keys have few or no ordinary values. Keep handles and existing
	// entries stable without reserving all 8192 payloads at startup.
	enum { PageSize = 8 };
	char path[MAX_REGISTRY_NAME];
	RegistryValue *pages[MAX_REGISTRY_VALUES / PageSize];
	int value_count;

	RegistryValue &At(int index) { return pages[index / PageSize][index % PageSize]; }
	RegistryValue *Append()
	{
		if (value_count >= MAX_REGISTRY_VALUES) return NULL;
		if (value_count % PageSize == 0) {
			RegistryValue *page = static_cast<RegistryValue *>(malloc(sizeof(RegistryValue) * PageSize));
			if (page == NULL) return NULL;
			pages[value_count / PageSize] = page;
		}
		RegistryValue &slot = At(value_count++);
		slot = RegistryValue{};
		return &slot;
	}
	void Remove(int index)
	{
		--value_count;
		if (index != value_count) At(index) = At(value_count);
		if (value_count % PageSize == 0) {
			free(pages[value_count / PageSize]);
			pages[value_count / PageSize] = NULL;
		}
	}
	void Clear()
	{
		while (value_count > 0) Remove(value_count - 1);
	}
	~RegistryStore() { Clear(); }
};

RegistryStore g_registry[MAX_REGISTRY_KEYS] = {};
int g_registry_count = 0;

bool Is_Mission_Rank_Key(int key)
{
	return key >= 0 && g_registry_count > key &&
		RenegadeMissionRanks::Matches_Key(g_registry[key].path);
}

bool Is_Movie_Key(int key)
{
	return key >= 0 && key < g_registry_count &&
		RenegadeMovieUnlocks::Matches_Key(g_registry[key].path);
}

// The key and value make each original ScoreScreen rank submission countable
// from the runtime log (one set per completed mission: M13, M01..M11).
void Report_Mission_Rank_Write(bool ok, const char *operation, const char *name, int value)
{
	const RenegadeMissionRanks::Status status = RenegadeMissionRanks::Get_Status();
#if defined(__vita__)
	A30_Vita_Log("A3.5 mission ranks: write=%d op=%s key=%s value=%d entries=%u error=%d original_registry=1\n",
		ok ? 1 : 0, operation, name != NULL ? name : "-", value, status.count, status.error);
#else
	if (!ok) {
		fprintf(stderr, "Renegade mission ranks: user-config %s %s=%d failed error=%d\n",
			operation, name != NULL ? name : "-", value, status.error);
	}
#endif
}

int Find_Key(const char *path, bool create)
{
	if (path == NULL || path[0] == 0) {
		return -1;
	}
	for (int index = 0; index < g_registry_count; ++index) {
		if (strcmp(g_registry[index].path, path) == 0) {
			return index;
		}
	}
	if (!create || g_registry_count == MAX_REGISTRY_KEYS) {
		return -1;
	}
	RegistryStore &store = g_registry[g_registry_count];
	strncpy(store.path, path, sizeof(store.path) - 1U);
	store.path[sizeof(store.path) - 1U] = 0;
	store.value_count = 0;
	return g_registry_count++;
}

RegistryValue *Find_Value(int key, const char *name, bool create)
{
	if (key < 0 || g_registry_count <= key || name == NULL || name[0] == 0) {
		return NULL;
	}
	RegistryStore &store = g_registry[key];
	for (int index = 0; index < store.value_count; ++index) {
		if (strcmp(store.At(index).name, name) == 0) {
			return &store.At(index);
		}
	}
	if (!create || store.value_count == MAX_REGISTRY_VALUES) {
		return NULL;
	}
	RegistryValue *value = store.Append();
	if (value == NULL) return NULL;
	strncpy(value->name, name, sizeof(value->name) - 1U);
	return value;
}

void Copy_Wide_To_Narrow(const WCHAR *source, char *destination, size_t capacity)
{
	if (destination == NULL || capacity == 0U) {
		return;
	}
	size_t index = 0;
	if (source != NULL) {
		for (; source[index] != 0 && index + 1U < capacity; ++index) {
			destination[index] = source[index] <= 0x7fU ? (char)source[index] : '?';
		}
	}
	destination[index] = 0;
}

void Copy_Narrow_To_Wide(const char *source, WCHAR *destination, size_t capacity)
{
	if (destination == NULL || capacity == 0U) {
		return;
	}
	size_t index = 0;
	if (source != NULL) {
		for (; source[index] != 0 && index + 1U < capacity; ++index) {
			destination[index] = (WCHAR)(unsigned char)source[index];
		}
	}
	destination[index] = 0;
}

} // namespace

bool RegistryClass::IsLocked = false;

bool RegistryClass::Exists(const char *sub_key)
{
	return Find_Key(sub_key, false) >= 0;
}

RegistryClass::RegistryClass(const char *sub_key, bool create) : Key(-1), IsValid(false)
{
	Key = Find_Key(sub_key, create && !IsLocked);
	IsValid = Key >= 0;
}

RegistryClass::~RegistryClass(void)
{
}

int RegistryClass::Get_Int(const char *name, int def_value)
{
	if (IsValid && RenegadeQuicksave::Matches(g_registry[Key].path, name)) {
		const int next = RenegadeQuicksave::State().next;
		return next < 0 ? def_value : next;
	}
	if (Is_Mission_Rank_Key(Key)) return RenegadeMissionRanks::Get(name, def_value);
	RegistryValue *value = Find_Value(Key, name, false);
	return value == NULL ? def_value : (int)strtol(value->value, NULL, 10);
}

void RegistryClass::Set_Int(const char *name, int value)
{
	if (!IsLocked) {
		if (IsValid && RenegadeQuicksave::Matches(g_registry[Key].path, name)) {
			if (!RenegadeQuicksave::Set(value != 0)) {
#if defined(__vita__)
				A30_Vita_Log("A3.5 quicksave slot preference write failed, requested state=%d\n",
					value != 0 ? 1 : 0);
#else
				fprintf(stderr, "Renegade quicksave slot preference write failed\n");
#endif
			}
			return;
		}
		if (Is_Mission_Rank_Key(Key)) {
			Report_Mission_Rank_Write(RenegadeMissionRanks::Set(name, value), "set", name, value);
			return;
		}
		RegistryValue *entry = Find_Value(Key, name, true);
		if (entry != NULL) {
			entry->binary_size = 0;
			snprintf(entry->value, MAX_REGISTRY_VALUE, "%d", value);
		}
	}
}

bool RegistryClass::Get_Bool(const char *name, bool def_value)
{
	return Get_Int(name, def_value ? 1 : 0) != 0;
}

void RegistryClass::Set_Bool(const char *name, bool value)
{
	Set_Int(name, value ? 1 : 0);
}

float RegistryClass::Get_Float(const char *name, float def_value)
{
	RegistryValue *value = Find_Value(Key, name, false);
	return value == NULL ? def_value : (float)strtod(value->value, NULL);
}

void RegistryClass::Set_Float(const char *name, float value)
{
	if (!IsLocked) {
		RegistryValue *entry = Find_Value(Key, name, true);
		if (entry != NULL) {
			entry->binary_size = 0;
			snprintf(entry->value, MAX_REGISTRY_VALUE, "%.9g", value);
		}
	}
}

char *RegistryClass::Get_String(const char *name, char *value, int value_size,
	const char *default_string)
{
	if (value == NULL || value_size <= 0) return value;
	if (Is_Movie_Key(Key)) {
		if (!RenegadeMovieUnlocks::Get(name, value, (size_t)value_size)) {
			const char *fallback = default_string == NULL ? "" : default_string;
			strncpy(value, fallback, (size_t)value_size - 1U);
			value[value_size - 1] = 0;
		}
		return value;
	}
	RegistryValue *entry = Find_Value(Key, name, false);
	const char *selected = entry == NULL ? (default_string == NULL ? "" : default_string) : entry->value;
	strncpy(value, selected, (size_t)value_size - 1U);
	value[value_size - 1] = 0;
	return value;
}

void RegistryClass::Get_String(const char *name, StringClass &string, const char *default_string)
{
	if (Is_Movie_Key(Key)) {
		char value[MAX_REGISTRY_VALUE];
		if (RenegadeMovieUnlocks::Get(name, value, sizeof(value))) string = value;
		else string = default_string == NULL ? "" : default_string;
		return;
	}
	char value[MAX_REGISTRY_VALUE];
	Get_String(name, value, sizeof(value), default_string);
	string = value;
}

void RegistryClass::Set_String(const char *name, const char *value)
{
	Set_String_Checked(name, value);
}

bool RegistryClass::Set_String_Checked(const char *name, const char *value)
{
	if (IsLocked || !IsValid || name == NULL || name[0] == 0) return false;
	if (Is_Movie_Key(Key)) {
		return RenegadeMovieUnlocks::Set(name, value == NULL ? "" : value);
	}
	RegistryValue *entry = Find_Value(Key, name, true);
	if (entry == NULL) return false;
	entry->binary_size = 0;
	strncpy(entry->value, value == NULL ? "" : value, MAX_REGISTRY_VALUE - 1U);
	entry->value[MAX_REGISTRY_VALUE - 1U] = 0;
	return true;
}

void RegistryClass::Get_String(const WCHAR *name, WideStringClass &string,
	const WCHAR *default_string)
{
	char narrow_name[MAX_REGISTRY_NAME];
	char narrow_default[MAX_REGISTRY_VALUE];
	char narrow_value[MAX_REGISTRY_VALUE];
	Copy_Wide_To_Narrow(name, narrow_name, sizeof(narrow_name));
	Copy_Wide_To_Narrow(default_string, narrow_default, sizeof(narrow_default));
	Get_String(narrow_name, narrow_value, sizeof(narrow_value), narrow_default);
	WCHAR wide_value[MAX_REGISTRY_VALUE];
	Copy_Narrow_To_Wide(narrow_value, wide_value, sizeof(wide_value) / sizeof(wide_value[0]));
	string = wide_value;
}

void RegistryClass::Set_String(const WCHAR *name, const WCHAR *value)
{
	char narrow_name[MAX_REGISTRY_NAME];
	char narrow_value[MAX_REGISTRY_VALUE];
	Copy_Wide_To_Narrow(name, narrow_name, sizeof(narrow_name));
	Copy_Wide_To_Narrow(value, narrow_value, sizeof(narrow_value));
	Set_String(narrow_name, narrow_value);
}

void RegistryClass::Get_Bin(const char *name, void *buffer, int buffer_size)
{
	RegistryValue *entry = Find_Value(Key, name, false);
	if (buffer != NULL && buffer_size > 0) {
		memset(buffer, 0, (size_t)buffer_size);
		if (entry != NULL) memcpy(buffer, entry->value,
			(size_t)(entry->binary_size < buffer_size ? entry->binary_size : buffer_size));
	}
}

int RegistryClass::Get_Bin_Size(const char *name)
{
	RegistryValue *entry = Find_Value(Key, name, false);
	return entry == NULL ? 0 : entry->binary_size;
}

void RegistryClass::Set_Bin(const char *name, const void *buffer, int buffer_size)
{
	if (IsLocked || buffer == NULL || buffer_size < 0) return;
	RegistryValue *entry = Find_Value(Key, name, true);
	if (entry != NULL) {
		const int copy_size = buffer_size < MAX_REGISTRY_VALUE ? buffer_size : MAX_REGISTRY_VALUE;
		memcpy(entry->value, buffer, (size_t)copy_size);
		entry->value[copy_size] = 0;
		entry->binary_size = copy_size;
	}
}

void RegistryClass::Get_Value_List(DynamicVectorClass<StringClass> &list)
{
	if (Is_Mission_Rank_Key(Key)) {
		char name[RenegadeMissionRanks::NameBytes];
		for (unsigned i = 0; RenegadeMissionRanks::Get_Name(i, name, sizeof(name)); ++i)
			list.Add(StringClass(name));
		return;
	}
	if (Is_Movie_Key(Key)) {
		char name[RenegadeMovieUnlocks::NameBytes];
		for (unsigned index = 0; RenegadeMovieUnlocks::Get_Name(index, name, sizeof(name)); ++index)
			list.Add(StringClass(name));
		return;
	}
	if (Key < 0 || g_registry_count <= Key) return;
	RegistryStore &store = g_registry[Key];
	for (int index = 0; index < store.value_count; ++index) {
		list.Add(StringClass(store.At(index).name));
	}
}

void RegistryClass::Delete_Value(const char *name)
{
	if (IsLocked || Key < 0 || g_registry_count <= Key || name == NULL) return;
	if (Is_Mission_Rank_Key(Key)) {
		Report_Mission_Rank_Write(RenegadeMissionRanks::Delete(name), "delete", name, 0);
		return;
	}
	if (Is_Movie_Key(Key)) {
		RenegadeMovieUnlocks::Delete(name);
		return;
	}
	RegistryStore &store = g_registry[Key];
	for (int index = 0; index < store.value_count; ++index) {
		if (strcmp(store.At(index).name, name) == 0) {
			store.Remove(index);
			return;
		}
	}
}

void RegistryClass::Deleta_All_Values(void)
{
	if (!IsLocked && Is_Mission_Rank_Key(Key)) {
		Report_Mission_Rank_Write(RenegadeMissionRanks::Clear(), "clear", NULL, 0);
		return;
	}
	if (!IsLocked && Is_Movie_Key(Key)) {
		RenegadeMovieUnlocks::Clear();
		return;
	}
	if (!IsLocked && Key >= 0 && g_registry_count > Key) g_registry[Key].Clear();
}

void RegistryClass::Delete_Registry_Tree(char *) {}
void RegistryClass::Load_Registry(const char *, char *, char *) {}
void RegistryClass::Save_Registry(const char *, char *) {}
void RegistryClass::Delete_Registry_Values(HKEY) {}
void RegistryClass::Save_Registry_Tree(char *, INIClass *) {}
void RegistryClass::Save_Registry_Values(HKEY, char *, INIClass *) {}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
