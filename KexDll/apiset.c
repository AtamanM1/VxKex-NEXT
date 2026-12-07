#include "buildcfg.h"
#include "kexdllp.h"

typedef struct _KEX_WIN7_API_SET_ENTRY {
	ULONG NameOffset;
	ULONG NameLength;
	ULONG HostArrayOffset;
} KEX_WIN7_API_SET_ENTRY;

typedef struct _KEX_WIN7_API_SET_MAP {
	ULONG Version;
	ULONG Count;
	KEX_WIN7_API_SET_ENTRY Entries[ANYSIZE_ARRAY];
} KEX_WIN7_API_SET_MAP;

typedef struct _KEX_WIN7_API_SET_HOST {
	ULONG AliasOffset;
	ULONG AliasLength;
	ULONG HostOffset;
	ULONG HostLength;
} KEX_WIN7_API_SET_HOST;

typedef struct _KEX_WIN7_API_SET_HOST_ARRAY {
	ULONG Count;
	KEX_WIN7_API_SET_HOST Hosts[ANYSIZE_ARRAY];
} KEX_WIN7_API_SET_HOST_ARRAY;

KEXAPI BOOL WINAPI KexIsApiSetImplemented(
	IN	PCSTR	Contract)
{
	CONST KEX_WIN7_API_SET_MAP *Map;
	CONST BYTE *Base;
	ANSI_STRING AnsiName;
	UNICODE_STRING Name;
	UNICODE_STRING Prefix = RTL_CONSTANT_STRING(L"api-");
	UNICODE_STRING Extension = RTL_CONSTANT_STRING(L".dll");
	WCHAR Buffer[MAX_PATH];
	ULONG Index;

	// Consult the OS schema before advertising a contract. VxKex DLL
	// redirects can cover only part of a contract and do not establish support.
	Map = (CONST KEX_WIN7_API_SET_MAP *) NtCurrentPeb()->ApiSetMap;
	if (!Contract || !Map || Map->Version != 2) {
		return FALSE;
	}

	Base = (CONST BYTE *) Map;
	Name.Buffer = Buffer;
	Name.Length = 0;
	Name.MaximumLength = sizeof(Buffer);
	if (!NT_SUCCESS(RtlInitAnsiStringEx(&AnsiName, Contract)) ||
		!NT_SUCCESS(RtlAnsiStringToUnicodeString(&Name, &AnsiName, FALSE)) ||
		!RtlPrefixUnicodeString(&Prefix, &Name, TRUE)) {
		return FALSE;
	}

	Name.Buffer += Prefix.Length / sizeof(WCHAR);
	Name.Length -= Prefix.Length;
	Name.MaximumLength -= Prefix.Length;
	if (Name.Length >= Extension.Length) {
		UNICODE_STRING Tail;
		Tail.Length = Extension.Length;
		Tail.MaximumLength = Extension.Length;
		Tail.Buffer = Name.Buffer + (Name.Length - Tail.Length) / sizeof(WCHAR);
		if (RtlEqualUnicodeString(&Tail, &Extension, TRUE)) {
			Name.Length -= Extension.Length;
		}
	}

	for (Index = 0; Index < Map->Count; ++Index) {
		CONST KEX_WIN7_API_SET_ENTRY *Entry = &Map->Entries[Index];
		UNICODE_STRING EntryName;
		CONST KEX_WIN7_API_SET_HOST_ARRAY *Hosts;
		ULONG HostIndex;

		if (Entry->NameLength != Name.Length) {
			continue;
		}

		EntryName.Buffer = (PWSTR) (Base + Entry->NameOffset);
		EntryName.Length = Name.Length;
		EntryName.MaximumLength = Name.Length;
		if (!RtlEqualUnicodeString(&EntryName, &Name, TRUE)) {
			continue;
		}

		Hosts = (CONST KEX_WIN7_API_SET_HOST_ARRAY *) (Base + Entry->HostArrayOffset);
		for (HostIndex = 0; HostIndex < Hosts->Count; ++HostIndex) {
			if (Hosts->Hosts[HostIndex].AliasLength == 0 &&
				Hosts->Hosts[HostIndex].HostLength != 0) {
				return TRUE;
			}
		}

		return FALSE;
	}

	return FALSE;
}

NTSTATUS NTAPI ApiSetQueryApiSetPresence(
	IN	PUNICODE_STRING	Namespace,
	OUT	PBOOLEAN		Present)
{
	KexLogDebugEvent(L"ApiSetQueryApiSetPresence called with \"%wZ\"", Namespace);
	*Present = TRUE;
	return STATUS_SUCCESS;
}