#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "sampman.h"

// what the player's own music is kept in; sampman_oal.cpp of the first version declares it in the .cpp file
struct tMP3Entry
{
	char aFilename[MAX_PATH];

	uint32 nTrackLength;
	uint32 nTrackStreamPos;

	tMP3Entry* pNext;
	char* pLinkPath;
};

extern uint32 nNumMP3s;
extern tMP3Entry *_pMP3List;
extern char _mp3DirectoryPath[MAX_PATH];
extern uint32 _CurMP3Index;
extern int32 _CurMP3Pos;
extern bool8 _bIsMp3Active;
extern uint32 nStreamLength[TOTAL_STREAMED_SOUNDS];

namespace harness {

// "songs": use it with "freeroam". The player's own music, without any: the driver writes silent files into the user files, makes
// lists of them, also with files that are no music or that are missing, and starts the player at many places of them.
bool gSongs;

enum { SONG_FRAMES = 12, SONGS_AT_MOST = 3, SONG_BYTES = 417 };

struct SongFile
{
	const char *name;
	int32 seconds; // 0: no music in it, -1: no such file
	bool byLink;
};

static const SongFile aSongFiles[] = {
	{ "one.mp3", 20, false },
	{ "two.mp3", 35, true },
	{ "none.mp3", 0, false },
	{ "gone.mp3", -1, true },
};

// the numbers of the files in a list, -1 behind the last one
static const int32 aSongLists[][SONGS_AT_MOST + 1] = {
	{ 0, 1, -1, -1 }, { 1, 0, 1, -1 }, { 2, 1, -1, -1 }, { 3, 2, 0, -1 }, { 2, 3, -1, -1 }, { 0, -1, -1, -1 }, { -1, -1, -1, -1 }
};

struct SongStart
{
	uint32 index;
	bool active;
	uint32 position;
};

static const SongStart aSongStarts[] = {
	{ 0, false, 0 }, { 0, false, 5500 }, { 1, false, 25500 }, { 0, true, 0 }, { 1, true, 7500 }, { 2, true, 0 }, { 0, false, 999500 }, { 7, true, 3500 }, { 1, false, 20000 }
};

static tMP3Entry aSongs[SONGS_AT_MOST];
static char aSongLinks[SONGS_AT_MOST][MAX_PATH];

static void
WriteSong(const SongFile &song)
{
	static uint8 part[SONG_BYTES] = { 0xFF, 0xFB, 0x90, 0xC4 }; // 1152 silent samples, 44100 a second
	char path[MAX_PATH];
	snprintf(path, sizeof(path), "%s\\%s", CHarness::GetUserFilesFolder(), song.name);
	FILE *file = song.seconds < 0 ? nil : fopen(path, "wb");
	if(file == nil)
		return;
	for(int32 i = 0; i < song.seconds * 44100 / 1152; i++)
		fwrite(part, sizeof(part), 1, file);
	fclose(file);
}

static tMP3Entry *
MakeSong(int32 i, const SongFile &song, uint32 position)
{
	tMP3Entry &entry = aSongs[i];
	strcpy(entry.aFilename, song.name);
	entry.nTrackLength = song.seconds > 0 ? song.seconds * 1000 : 1000;
	entry.nTrackStreamPos = position;
	entry.pNext = nil;
	snprintf(aSongLinks[i], sizeof(aSongLinks[i]), "%s\\%s", CHarness::GetUserFilesFolder(), song.name);
	entry.pLinkPath = song.byLink ? aSongLinks[i] : nil;
	if(i > 0)
		aSongs[i - 1].pNext = &entry;
	return &entry;
}

static void
MakeSongList(const int32 *files)
{
	uint32 length = 0;
	nNumMP3s = 0;
	for(; files[nNumMP3s] >= 0; nNumMP3s++)
		length += MakeSong(nNumMP3s, aSongFiles[files[nNumMP3s]], length)->nTrackLength;
	_pMP3List = nNumMP3s ? aSongs : nil;
	nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] = length;
	snprintf(_mp3DirectoryPath, sizeof(_mp3DirectoryPath), "%s\\", CHarness::GetUserFilesFolder());
}

static void
HashSongPlayer(void)
{
	gOpHash.I32(_CurMP3Index);
	gOpHash.I32(_CurMP3Pos);
	gOpHash.I32(_bIsMp3Active);
	gOpHash.I32(SampleManager.GetStreamedFilePosition(0) / 1000); // the sound goes on by the clock on the wall, so whole seconds
}

static void
StartSong(const SongStart &start)
{
	_CurMP3Index = start.index;
	_CurMP3Pos = 0;
	_bIsMp3Active = start.active;
	gOpHash.I32(SampleManager.IsMP3RadioChannelAvailable());
	gOpHash.I32(SampleManager.StartStreamedFile(STREAMED_SOUND_RADIO_MP3_PLAYER, start.position, 0));
	HashSongPlayer();
	SampleManager.StopStreamedFile(0);
	HashSongPlayer();
}

// the game's own list, if there is music in its folder, comes back at once
static void
TryList(const int32 *files, const SongStart &start)
{
	uint32 count = nNumMP3s, length = nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER];
	tMP3Entry *list = _pMP3List;
	char folder[MAX_PATH];
	strcpy(folder, _mp3DirectoryPath);
	MakeSongList(files);
	StartSong(start);
	nNumMP3s = count;
	_pMP3List = list;
	nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] = length;
	strcpy(_mp3DirectoryPath, folder);
}

// what the game found itself: a note, as it depends on the game's folder
static void
NoteSongsOfGame(void)
{
	for(tMP3Entry *e = _pMP3List; e && gTrace; e = e->pNext)
		fprintf(gTrace, "# song %s: %u ms, from %u, %s\n", e->aFilename, e->nTrackLength, e->nTrackStreamPos, e->pLinkPath ? e->pLinkPath : "no link");
}

void
UpdateSongs(void)
{
	int32 frame = ViewFrame();
	if(frame < 0)
		return;
	if(frame == 0){
		NoteSongsOfGame();
		for(uint32 i = 0; i < ARRAY_SIZE(aSongFiles); i++)
			WriteSong(aSongFiles[i]);
	}
	if(frame % SONG_FRAMES)
		return;
	int32 round = frame / SONG_FRAMES;
	TryList(aSongLists[round % ARRAY_SIZE(aSongLists)], aSongStarts[round / ARRAY_SIZE(aSongLists) % ARRAY_SIZE(aSongStarts)]);
}

} // namespace harness

#endif
