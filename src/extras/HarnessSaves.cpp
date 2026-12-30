#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "ini=empty": the settings are read again from a file that has none of them.
void
ReadEmptyIni(void)
{
#ifdef _WIN32
	char path[300];
	snprintf(path, sizeof(path), "%s\\re3.ini", CHarness::GetUserFilesFolder());
	FILE *f = fopen(path, "w");
	if(f == nil)
		return;
	fputs("[Empty]\nNothing = 0\n", f);
	fclose(f);
	SetCurrentDirectoryA(CHarness::GetUserFilesFolder());
	LoadINISettings();
	SetCurrentDirectoryA(gStartDir);
	CHarness::ApplySettingsOverrides();
#endif
}

// "saves": saves the game, loads it, looks at a broken, a cut off and an empty slot, and starts a new
// game. What was written goes into the trace. The files are in a folder that this process makes new,
// so it cannot meet a save of the player; if the game's path for saves is another, the run ends at once.

bool gSaves;
static char gSavesFolder[260];
uint64 gSavesHash;

static void
CheckSavesFolder(void)
{
	char path[280];
	snprintf(path, sizeof(path), "%s\\GTA3sf", gSavesFolder);
	if(gSavesFolder[0] && strcmp(path, DefaultPCSaveFileName) == 0)
		return;
	if(gTrace){
		fprintf(gTrace, "# crash: the path for saves is not the run's own folder\n");
		fclose(gTrace);
	}
	TerminateProcess(GetCurrentProcess(), 3);
}

static const char*
SlotPath(int32 slot)
{
	static char path[280];
	CheckSavesFolder();
	snprintf(path, sizeof(path), "%s\\GTA3sf%d.b", gSavesFolder, slot + 1);
	return path;
}

bool
StartSaves(void)
{
	snprintf(gSavesFolder, sizeof(gSavesFolder), "%s\\saves_p%lu_%u", CHarness::GetUserFilesFolder(),
		(unsigned long)GetCurrentProcessId(), (unsigned)GetTickCount());
	if(!CreateDirectoryA(gSavesFolder, nil)) // it must not exist yet
		return false;
	C_PcSave::SetSaveDirectory(gSavesFolder);
	CheckSavesFolder();
	gSaves = true;
	return true;
}

// Deletes the slots in the folder that StartSaves made, and the folder.
void
RemoveSaves(void)
{
	if(!gSaves)
		return;
	for(int32 slot = 0; slot < SLOT_COUNT; slot++)
		DeleteFileA(SlotPath(slot));
	RemoveDirectoryA(gSavesFolder); // stays if it holds anything else
	gSaves = false;
}

static std::vector<uint8>
ReadSlot(int32 slot)
{
	std::vector<uint8> data;
	FILE *f = fopen(SlotPath(slot), "rb");
	if(f){
		uint8 buf[4096];
		for(size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0; )
			data.insert(data.end(), buf, buf + n);
		fclose(f);
	}
	return data;
}

static void
WriteSlot(int32 slot, const std::vector<uint8> &data, size_t size)
{
	FILE *f = fopen(SlotPath(slot), "wb");
	if(f){
		fwrite(data.data(), 1, Min(size, data.size()), f);
		fclose(f);
	}
}

// The objects are saved with their matrices, whose last bytes the game never sets: they hold what
// lay on the stack. Of a build that has other code there, they differ. They are made zero here.
static void
ClearUnsetBytes(std::vector<uint8> &data)
{
	enum { UNSET = sizeof(CCompressedMatrix) - sizeof(CVector) - 6*sizeof(int8), OBJECT = 84, HEADER = 8 };
	size_t at = 0;
	for(int32 block = 0; block < 4; block++){
		uint32 size;
		if(at + 4 > data.size())
			return;
		memcpy(&size, &data[at], 4);
		at += 4 + ((size + 3) & ~3u);
	}
	int32 n;
	if(at + 4 + HEADER > data.size())
		return;
	memcpy(&n, &data[at + 8], 4);
	for(int32 i = 0; i < n && at + 4 + HEADER + (i + 1)*OBJECT <= data.size(); i++){
		size_t first = at + 4 + HEADER + i*OBJECT + 6; // after the model and the reference
		size_t second = first + sizeof(CCompressedMatrix) + 4;
		memset(&data[first + sizeof(CCompressedMatrix) - UNSET], 0, UNSET);
		memset(&data[second + sizeof(CCompressedMatrix) - UNSET], 0, UNSET);
	}
}

static void
NoteSave(const char *what, int32 result, int32 slot)
{
	// left out: the name of the last mission, which the game may not have set, the date, and the sum of all
	std::vector<uint8> data = ReadSlot(slot);
	ClearUnsetBytes(data);
	Hasher hs;
	hs.h = gSavesHash;
	hs.I32(result);
	hs.I32((int32)data.size());
	for(size_t i = 4 + 48 + 16; i + 4 < data.size(); i++)
		hs.Bytes(&data[i], 1);
	gSavesHash = hs.h;
	if(gTrace)
		fprintf(gTrace, "# saves frame %d: %s %d, %d bytes\n", gFrame, what, result, (int)data.size());
}

// As the menu does it: see CMenuManager::ProcessUserInput and DoSettingsBeforeStartingAGame.
static void
LoadSlot(int32 slot)
{
	SlotPath(slot); // looks at the folder
	FrontEndMenuManager.m_nCurrSaveSlot = slot;
	bool valid = CheckSlotDataValid(slot);
	NoteSave(valid ? "load, valid" : "load refused, error", PcSaveHelper.nErrorCode, slot);
	if(!valid)
		return;
	FrontEndMenuManager.m_bWantToRestart = true;
	FrontEndMenuManager.m_bWantToLoad = true;
	b_FoundRecentSavedGameWantToLoad = true;
	DMAudio.SetEffectsFadeVol(0);
	DMAudio.SetMusicFadeVol(0);
	DMAudio.ResetTimers(CTimer::GetTimeInMilliseconds());
}

static void
SaveAs(const char *what, int32 slot)
{
	StepOut();
	NoteSave(what, PcSaveHelper.SaveSlot(slot), slot);
}

static void
TryBadSaves(void)
{
	std::vector<uint8> data = ReadSlot(0);
	if(data.size() > 60000){
		WriteSlot(1, data, 50000); // cut off
		data[40000] ^= 0x55;
		WriteSlot(2, data, data.size()); // broken
	}
	PcSaveHelper.PopulateSlotInfo();
	for(int32 i = 1; i <= SLOT_COUNT; i++)
		gSavesHash = gSavesHash*31 + Slots[i];
	LoadSlot(1);
	LoadSlot(2);
	LoadSlot(5); // empty
}

static void
StartNewGame(void)
{
	DMAudio.Service();
	FrontEndMenuManager.m_bWantToRestart = true;
}

static void
DeleteSave(void)
{
	NoteSave("delete", PcSaveHelper.DeleteSlot(3), 3);
	LoadSlot(3);
	LoadSlot(0);
}

void
NextSave(void)
{
	static const struct { int32 frame; void (*act)(void); } acts[] = {
		{ 150, []() { FillWorld(0); } },
		{ 400, []() { SaveAs("save", 0); } },
		{ 410, TryBadSaves },
		{ 800, []() { LoadSlot(0); } },
		{ 830, []() { SaveAs("save after loading", 3); } },
		{ 1500, StartNewGame },
		{ 1700, []() { FillWorld(1); } },
		{ 1900, []() { SaveAs("save over the first", 0); } },
		{ 2100, []() { LoadSlot(3); } }, // that of the earlier game
		{ 2500, DeleteSave }
	};
	CheckSavesFolder();
	for(const auto &act : acts)
		if(gFrame == act.frame)
			act.act();
}

} // namespace harness

#endif
