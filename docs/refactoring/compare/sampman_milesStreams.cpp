// The old and the new PlayMP3s side by side: up to six songs, songs that open and songs that don't, each start position, the player on and off; each call of the sound library, each answer and everything that is left compared
// settings: FIX_BUGS
// not compared under: AUDIO_MSS, without it the file holds none of these functions
// not compared under: PS2_AUDIO_PATHS, it changes none of these functions
// missed: _GetMP3EntryByIndex: ` <= ` for ` < ` in `uint32 n = ( idx < nNumMP3s ) ? idx : 0;`, GoToNextMP3 has wrapped the number just before, so it is never as large as the count; the line is the old one
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int16_t int16; typedef uint8 bool8;
std::vector<uint32>*lg; void L(uint32 v){if(lg->size()>100000)exit(3);lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
#define TRUE 1
#define FALSE 0
#undef NULL
#define NULL 0
enum{MAX_PATH=260,STREAMED_SOUND_RADIO_MP3_PLAYER=2,MAX_STREAMS=3};typedef int HSTREAM;int DIG=7;uint32 opens;int tries;
struct tMP3Entry{char aFilename[16];uint32 nTrackLength,nTrackStreamPos;tMP3Entry*pNext;char*pLinkPath;};void S(const char*s){while(*s)L(*s++);L(0);}
HSTREAM AIL_open_stream(int d,const char*f,int z){L(1);L(d);S(f);L(z);return opens>>tries++%10&1?tries+1:0;}
void AIL_set_stream_loop_count(HSTREAM s,int n){L(2);L(s);L(n);}void AIL_set_stream_ms_position(HSTREAM s,int n){L(3);L(s);L(n);}void AIL_pause_stream(HSTREAM s,int n){L(4);L(s);L(n);}
tMP3Entry songs[6];char links[6][16];
namespace Old {
static uint32 nStreamLength[4]; static uint32 nNumMP3s; static tMP3Entry *_pMP3List; static char _mp3DirectoryPath[8]="mp3/"; static HSTREAM mp3Stream[MAX_STREAMS]; static uint32 _CurMP3Index; static int32 _CurMP3Pos; static bool8 _bIsMp3Active;
static tMP3Entry *
_GetMP3EntryByIndex(uint32 idx)
{
	uint32 n = ( idx < nNumMP3s ) ? idx : 0;
	
	if ( _pMP3List != NULL )
	{
		tMP3Entry *e = _pMP3List;
		
		for ( uint32 i = 0; i < n; i++ )
			e = e->pNext;
		
		return e;
			
	}
	
	return NULL;
}

static inline bool8
_GetMP3PosFromStreamPos(uint32 *pPosition, tMP3Entry **pEntry)
{
	_CurMP3Index = 0;
	
	for ( *pEntry = _pMP3List; *pEntry != NULL; *pEntry = (*pEntry)->pNext )
	{
		if (   *pPosition >= (*pEntry)->nTrackStreamPos
			&& *pPosition <  (*pEntry)->nTrackLength + (*pEntry)->nTrackStreamPos )
		{
			*pPosition -= (*pEntry)->nTrackStreamPos;
			_CurMP3Pos = *pPosition;
			
			return TRUE;
		}
		
		_CurMP3Index++;
	}
				
	*pPosition = 0;
	*pEntry = _pMP3List;
	_CurMP3Pos = 0;
	_CurMP3Index = 0;
	
	return FALSE;
}

static void
OpenMP3(char *filename, tMP3Entry *mp3, uint8 nStream)
{
	if ( mp3->pLinkPath != NULL )
		mp3Stream[nStream] = AIL_open_stream(DIG, mp3->pLinkPath, 0);
	else
	{
		strcpy(filename, _mp3DirectoryPath);
		strcat(filename, mp3->aFilename);

		mp3Stream[nStream] = AIL_open_stream(DIG, filename, 0);
	}
}

static void
GoToNextMP3(void)
{
	if(++_CurMP3Index >= nNumMP3s) _CurMP3Index = 0;

	_CurMP3Pos = 0;
}

static void
PlayStreamOnce(uint8 nStream, uint32 position)
{
	AIL_set_stream_loop_count(mp3Stream[nStream], 1);
	AIL_set_stream_ms_position(mp3Stream[nStream], position);
	AIL_pause_stream(mp3Stream[nStream], 0);
}

static bool8
ResumeMP3(char *filename, tMP3Entry *e, uint8 nStream, uint32 position)
{
	OpenMP3(filename, e, nStream);
						
	if ( mp3Stream[nStream] ) {
		PlayStreamOnce(nStream, position);
		
		_bIsMp3Active = TRUE;

		return TRUE;
	}
	return FALSE;
}

static bool8
PlayMP3FromStart(char *filename, tMP3Entry *mp3, uint8 nStream)
{
	OpenMP3(filename, mp3, nStream);

	if(mp3Stream[nStream]) {
		PlayStreamOnce(nStream, 0);
#ifdef FIX_BUGS
		_bIsMp3Active = TRUE;
#endif
		return TRUE;
	}
	return FALSE;
}

static bool8
FindNextMP3(tMP3Entry *&mp3)
{
	GoToNextMP3();

	mp3 = _GetMP3EntryByIndex(_CurMP3Index);
	if ( !mp3 )
	{
		mp3 = _pMP3List;
		if ( !_pMP3List )
			return FALSE;
	}
	return TRUE;
}

static bool8
FindCurrentMP3(uint32 nPos, uint32 &position, tMP3Entry *&e)
{
	if ( nPos > nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] )
		position = 0;
	e = _pMP3List;

	// Try to continue from previous song, if already started
	if(!_GetMP3PosFromStreamPos(&position, &e) && !e)
		return FALSE;
	return TRUE;
}

// Where the MP3s start, on which stream, and room for a path
struct StartOfMP3s
{
	char *filename;
	uint32 nPos;
	uint8 nStream;
};

static bool8
PlayMP3s(const StartOfMP3s &start, uint32 &position, uint8 &nFile)
{
	uint32 i = 0;

	do
	{
		// Just switched to MP3 player
		if ( !_bIsMp3Active && i == 0 )
		{
			tMP3Entry *e;
			if ( !FindCurrentMP3(start.nPos, position, e) )
			{
				nFile = 0;
				return FALSE;
			}
			
			if ( ResumeMP3(start.filename, e, start.nStream, position) )
				return TRUE;
			// fall through, start playing from another song
		} else {
			tMP3Entry *mp3;
			if ( !FindNextMP3(mp3) )
			{
				nFile = 0;
				_bIsMp3Active = FALSE;
				return FALSE;
			}
			if ( PlayMP3FromStart(start.filename, mp3, start.nStream) )
				return TRUE;

		}
		_bIsMp3Active = FALSE;
	}
	while ( ++i < nNumMP3s );
	position = 0;
	nFile = 0;
	return FALSE;
}
}
// END OF OLD
namespace New {
static uint32 nStreamLength[4]; static uint32 nNumMP3s; static tMP3Entry *_pMP3List; static char _mp3DirectoryPath[8]="mp3/"; static HSTREAM mp3Stream[MAX_STREAMS]; static uint32 _CurMP3Index; static int32 _CurMP3Pos; static bool8 _bIsMp3Active;
static tMP3Entry *
_GetMP3EntryByIndex(uint32 idx)
{
	uint32 n = ( idx < nNumMP3s ) ? idx : 0;
	
	if ( _pMP3List != NULL )
	{
		tMP3Entry *e = _pMP3List;
		
		for ( uint32 i = 0; i < n; i++ )
			e = e->pNext;
		
		return e;
			
	}
	
	return NULL;
}

static inline bool8
_GetMP3PosFromStreamPos(uint32 *pPosition, tMP3Entry **pEntry)
{
	_CurMP3Index = 0;
	
	for ( *pEntry = _pMP3List; *pEntry != NULL; *pEntry = (*pEntry)->pNext )
	{
		if (   *pPosition >= (*pEntry)->nTrackStreamPos
			&& *pPosition <  (*pEntry)->nTrackLength + (*pEntry)->nTrackStreamPos )
		{
			*pPosition -= (*pEntry)->nTrackStreamPos;
			_CurMP3Pos = *pPosition;
			
			return TRUE;
		}
		
		_CurMP3Index++;
	}
				
	*pPosition = 0;
	*pEntry = _pMP3List;
	_CurMP3Pos = 0;
	_CurMP3Index = 0;
	
	return FALSE;
}

static void
OpenMP3(char *filename, tMP3Entry *mp3, uint8 nStream)
{
	if ( mp3->pLinkPath != NULL )
		mp3Stream[nStream] = AIL_open_stream(DIG, mp3->pLinkPath, 0);
	else
	{
		strcpy(filename, _mp3DirectoryPath);
		strcat(filename, mp3->aFilename);

		mp3Stream[nStream] = AIL_open_stream(DIG, filename, 0);
	}
}

static void
GoToNextMP3(void)
{
	if(++_CurMP3Index >= nNumMP3s) _CurMP3Index = 0;

	_CurMP3Pos = 0;
}

static void
PlayStreamOnce(uint8 nStream, uint32 position)
{
	AIL_set_stream_loop_count(mp3Stream[nStream], 1);
	AIL_set_stream_ms_position(mp3Stream[nStream], position);
	AIL_pause_stream(mp3Stream[nStream], 0);
}

static bool8
ResumeMP3(char *filename, tMP3Entry *e, uint8 nStream, uint32 position)
{
	OpenMP3(filename, e, nStream);
						
	if ( mp3Stream[nStream] ) {
		PlayStreamOnce(nStream, position);
		
		_bIsMp3Active = TRUE;

		return TRUE;
	}
	return FALSE;
}

static bool8
PlayMP3FromStart(char *filename, tMP3Entry *mp3, uint8 nStream)
{
	OpenMP3(filename, mp3, nStream);

	if(mp3Stream[nStream]) {
		PlayStreamOnce(nStream, 0);
#ifdef FIX_BUGS
		_bIsMp3Active = TRUE;
#endif
		return TRUE;
	}
	return FALSE;
}

static bool8
FindNextMP3(tMP3Entry *&mp3)
{
	GoToNextMP3();

	mp3 = _GetMP3EntryByIndex(_CurMP3Index);
	if ( !mp3 )
	{
		mp3 = _pMP3List;
		if ( !_pMP3List )
			return FALSE;
	}
	return TRUE;
}

static bool8
FindCurrentMP3(uint32 nPos, uint32 &position, tMP3Entry *&e)
{
	if ( nPos > nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] )
		position = 0;
	e = _pMP3List;

	// Try to continue from previous song, if already started
	if(!_GetMP3PosFromStreamPos(&position, &e) && !e)
		return FALSE;
	return TRUE;
}

// Where the MP3s start, on which stream, and room for a path
struct StartOfMP3s
{
	char *filename;
	uint32 nPos;
	uint8 nStream;
};

// Both return FALSE if there is no song at all
static bool8
TryCurrentMP3(const StartOfMP3s &start, uint32 &position, bool8 &bPlays)
{
	tMP3Entry *e;
	if ( !FindCurrentMP3(start.nPos, position, e) )
		return FALSE;

	bPlays = ResumeMP3(start.filename, e, start.nStream, position);
	return TRUE;
}

static bool8
TryNextMP3(const StartOfMP3s &start, bool8 &bPlays)
{
	tMP3Entry *mp3;
	if ( !FindNextMP3(mp3) )
		return FALSE;

	bPlays = PlayMP3FromStart(start.filename, mp3, start.nStream);
	return TRUE;
}

static bool8
PlayMP3s(const StartOfMP3s &start, uint32 &position, uint8 &nFile)
{
	// Just switched to MP3 player: resume, and if that fails, start playing from another song
	bool8 bPlays = FALSE;
	bool8 bFound = _bIsMp3Active ? TryNextMP3(start, bPlays) : TryCurrentMP3(start, position, bPlays);

	for ( uint32 i = 1; bFound && !bPlays && i < nNumMP3s; i++ )
	{
		_bIsMp3Active = FALSE;
		bFound = TryNextMP3(start, bPlays);
	}
	if ( bPlays )
		return TRUE;

	_bIsMp3Active = FALSE;
	if ( bFound )
		position = 0;
	nFile = 0;
	return FALSE;
}
}
// END OF NEW

#define RUN(N) void run##N(uint32 seed){using namespace N;sd=seed;opens=R(4)?R(1024)&R(1024):0;tries=0;int n=R(7);uint32 at=0;for(int i=0;i<n;i++){sprintf(songs[i].aFilename,"song%d",i);sprintf(links[i],"link%d",i);songs[i].pLinkPath=R(3)?0:links[i];songs[i].nTrackLength=R(500)+1;songs[i].nTrackStreamPos=at;at+=songs[i].nTrackLength;songs[i].pNext=i+1<n?&songs[i+1]:0;}\
nNumMP3s=n;_pMP3List=n?songs:0;_CurMP3Index=R(8);_CurMP3Pos=R(100);_bIsMp3Active=R(3)==0;nStreamLength[2]=at;for(int i=0;i<3;i++)mp3Stream[i]=0;uint32 position=R(at+200);uint32 nPos=R(5)?position:R(at+200);uint8 nFile=2,nStream=R(3);char filename[MAX_PATH]="none";\
bool8 x=PlayMP3s({filename,nPos,nStream},position,nFile);L(99);L(x);L(position);L(nFile);S(filename);L(_CurMP3Index);L(_CurMP3Pos);L(_bIsMp3Active);for(int i=0;i<3;i++)L(mp3Stream[i]);}
RUN(Old) RUN(New)
int main(){std::vector<uint32>a,b;const int n=500000;for(int k=1;k<=n;k++){a.clear();lg=&a;runOld(k*2654435u+1);b.clear();lg=&b;runNew(k*2654435u+1);if(a!=b){printf("differs: start %d\n",k);return 1;}}printf("same: %d starts\n",n);}
