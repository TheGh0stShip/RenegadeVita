#pragma once

#include "renegade_paths.h"

#include "bufffile.h"
#include "ffactory.h"

#include <stdint.h>

/*
** Bounded resource-boundary counters. These deliberately describe only the
** Vita rooted FileFactoryClass boundary; they do not replace or instrument
** original MixFileFactoryClass ownership, and they never retain file names or
** payload bytes. The 32-bit per-session counters are sufficient for a normal
** load/play/exit capture and keep the hot path allocation-free.
*/
struct RenegadeFileFactoryStatistics
{
	uint32_t get_file_calls;
	uint32_t return_file_calls;
	uint32_t resolution_attempts;
	uint32_t resolution_cache_hits;
	uint32_t read_resolution_attempts;
	uint32_t write_resolution_attempts;
	uint32_t resolution_failures;
	uint32_t open_attempts;
	uint32_t open_failures;
	uint32_t availability_attempts;
	uint32_t availability_failures;
	uint32_t create_attempts;
	uint32_t create_failures;
	uint32_t delete_attempts;
	uint32_t delete_failures;
	uint32_t read_calls;
	uint32_t read_bytes;
	uint32_t write_calls;
	uint32_t write_bytes;
	uint32_t readonly_availability_skips;
	uint32_t readonly_open_skips;
	uint32_t readonly_availability_hits;
	uint32_t staged_write_files;
	uint32_t staged_write_bytes;
	uint32_t staged_write_fallbacks;
	// RVIO1 (renegade_load_io.h): read-only retail streams switched to
	// unbuffered stdio, MIX member Bias calls that reused a measured archive
	// size, and archive sizes recorded from original Bias probes.
	uint32_t direct_read_streams;
	uint32_t archive_size_reuses;
	uint32_t archive_size_probes;
	uint32_t archive_stream_hits, archive_stream_misses, archive_stream_rejects;
	uint32_t positional_reads, positional_bytes, positional_fallbacks;
	uint32_t wave_member_hits;
	uint32_t wave_member_bytes;
};

void Renegade_File_Factory_Reset_Statistics(void);
// Moves source over destination, also when the platform rename refuses an
// existing destination; on failure the previous destination is kept.
bool Renegade_Replace_File(const char *source, const char *destination);
// A save interrupted between Renegade_Replace_File's two renames leaves only
// "<destination>.previous". Moves it back; returns true when it restored it.
bool Renegade_Recover_Interrupted_Replace(const char *destination);
// Game thread at startup, before the original menus search for *.sav.
// Without the engine callbacks only absent slots are restored. For an
// occupied pair, recover a readable backup into a free manual slot.
unsigned Renegade_Recover_Interrupted_Saves(const RenegadePathRoots &roots,
	bool (*intact)(const char *) = nullptr, int (*free_slot)() = nullptr);
RenegadeFileFactoryStatistics Renegade_File_Factory_Get_Statistics(void);
// RVIO1 load-time I/O mask (renegade_load_io.h). Set once before the retail
// MIX factories are constructed. A zero override restores reference I/O.
void Renegade_File_Factory_Set_Load_Io_Mode(unsigned mode);
unsigned Renegade_File_Factory_Get_Load_Io_Mode(void);
// Drop idle retail handles and invalidate outstanding loans. When enabled,
// only the calling game thread may reuse streams in this generation.
void Renegade_File_Factory_Reset_Archive_Streams(bool enabled);
// Shared files that are already in memory, see renegade_asset_store.h. Set once
// and never taken back: any thread may be reading one of them.
class RenegadeAssetStore;
void Renegade_File_Factory_Set_Asset_Store(const RenegadeAssetStore *store);
#if !defined(__vita__)
// For tests: told of every archive member that is opened on storage.
typedef void (*RenegadeMemberOpenHook)(const char *archive, int start, int length);
void Renegade_File_Factory_Set_Member_Open_Hook(RenegadeMemberOpenHook hook);
#endif

// A quick save is collected in memory in one frame. Writing it, closing the
// file and moving it into its slot takes the card another 85 ms, and that part
// can run on a thread beside the game. Game thread only:
enum RenegadeSaveWriteState {
	RENEGADE_SAVE_WRITE_NONE,
	RENEGADE_SAVE_WRITE_RUNNING,
	RENEGADE_SAVE_WRITE_DONE,
	RENEGADE_SAVE_WRITE_FAILED
};
// The next write-only file that is closed goes to the thread. Without a thread
// it is written by Close as usual, with the same result here.
void Renegade_File_Factory_Write_Next_Beside_Play(void);
// Reports the end of a write once, then NONE. Also withdraws a request that
// met no file, so that it cannot reach a later one.
RenegadeSaveWriteState Renegade_File_Factory_Poll_Write(void);
// Waits until the card has the file, five seconds at most; false when it still
// has not. Opening, probing or deleting anything in a writable folder waits by
// itself; a search through a folder and leaving the game have to ask.
bool Renegade_File_Factory_Finish_Write(void);
// Game thread only. Check a Load Game slot without waiting or consuming the
// writer's result. The menu passes a basename from the flat save directory.
bool Renegade_File_Factory_Is_Pending_Save_Slot(const char *name);

class RenegadeRootedFileClass : public BufferedFileClass
{
public:
	RenegadeRootedFileClass(const RenegadePathRoots &roots, const char *logical_name);
	virtual ~RenegadeRootedFileClass(void);

	virtual char const *File_Name(void) const;
	virtual char const *Set_Name(char const *filename);
	virtual int Create(void);
	virtual int Delete(void);
	virtual bool Is_Available(int forced = false);
	virtual bool Is_Open(void) const;
	virtual unsigned long Get_Date_Time(void);
	virtual int Open(char const *filename, int rights = READ);
	virtual int Open(int rights = READ);
	virtual int Read(void *buffer, int size);
	virtual int Seek(int pos, int dir = SEEK_CUR);
	virtual int Tell(void);
	virtual void *Get_File_Handle(void);
	virtual int Size(void);
	virtual int Write(void const *buffer, int size);
	virtual void Close(void);
	virtual void Error(int error, int canretry = false, char const *filename = NULL);
	virtual void Bias(int start, int length = -1);
	virtual bool Get_Place(char const **archive, int *start, int *size) const;

	const RenegadeResolvedPath &Get_Last_Resolution(void) const { return LastResolution; }
	bool Has_Write_Failed(void) const { return WriteFailed; }
	void Abort_Write(void) { WriteFailed = true; }
	unsigned char const *Peek_Staged_Write(int &size) const { size = Staging ? StagedSize : 0; return Staging ? StagedData : NULL; }

private:
	bool Resolve_And_Set_Physical_Name(int rights);
	bool Stage_Write(void const *buffer, int size);
	bool Flush_Staged_Writes(void);
	bool Hand_To_Writer(unsigned long long flush_start);
	bool Is_Immutable_Retail_Read(void) const;
	void Apply_Direct_Reads(void);
	bool Sync_Member_Cursor(void);
	bool Leave_Asset_Store(void);
	int Read_Stored(void *buffer, int size);
	int Read_Stream(void *buffer, int size, int start);

	RenegadePathRoots Roots;
	char LogicalName[768];
	RenegadeResolvedPath LastResolution;
	bool PhysicalNamePrepared;
	RenegadePathAccess PreparedAccess;
	bool NativeProbeForced;
	// Write-only files (saves, configuration) are assembled in memory and
	// written to the card in one piece when they are closed.
	unsigned char *StagedData;
	int StagedSize;
	int StagedCapacity;
	int StagedPosition;
	// Include backpatches in logical traffic, independently of final file size.
	uint32_t StagedCalls = 0;
	uint32_t StagedBytes = 0;
	bool Staging;
	bool WriteFailed;
	bool AtomicWrite;
	// Set while RawFileClass::Open runs its leading virtual Close().
	bool NativeOpening;
	// RVIO1 bit 0: switch the stream to unbuffered before its first operation.
	bool DirectReadPending;
	// RVIO1 bit 1: an original Bias is measuring this retail archive's size.
	bool ArchiveSizeProbe;
	bool TrackMember = false;
	bool DeferredCursor = false;
	// Optional first refill for immutable members no larger than the
	// original 16 KiB WWLib buffer. Owned only while the cursor is deferred.
	unsigned char *MemberImage = nullptr;
	// Set while this file is read from the asset store. No native handle is
	// open then; whatever the store cannot do opens one at the same position.
	const unsigned char *StoredMember = nullptr;
	uint32_t ArchiveGeneration = 0;
	int MemberPosition = -1;
	unsigned long long AtomicStartUs;
	int AtomicBytes;
	char AtomicTarget[1024];
	char AtomicTemporary[1024];
};

// Called once per committed-or-failed atomic (write-only) session, e.g. each
// quicksave, manual save, autosave or config write. The platform runtime sets
// it to route the line into its log; NULL disables reporting.
typedef void (*RenegadeAtomicWriteReportHook)(const char *target_path, int bytes,
	unsigned long long elapsed_us, bool success, unsigned long long flush_close_us,
	unsigned long long replace_us, bool staged);
void Renegade_File_Factory_Set_Atomic_Write_Report_Hook(RenegadeAtomicWriteReportHook hook);

class RenegadeRootedFileFactoryClass : public FileFactoryClass
{
public:
	explicit RenegadeRootedFileFactoryClass(const RenegadePathRoots &roots) : Roots(roots) {}
	virtual FileClass *Get_File(char const *filename);
	virtual void Return_File(FileClass *file);

private:
	RenegadePathRoots Roots;
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
