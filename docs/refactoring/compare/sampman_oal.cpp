// The old and the new PlayMP3s side by side: lists of up to five songs, songs that do not open, links, and a player that was on or off
// settings: FIX_BUGS
// drawn: src/audio/sampman_oal.cpp 826d20716^ 826d20716
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
typedef uint8_t uint8; typedef uint8_t bool8; typedef uint32_t uint32; typedef int32_t int32;
#define TRUE 1
#define FALSE 0
enum{MAX_PATH=260,STREAMED_SOUND_RADIO_MP3_PLAYER=2,MAX_STREAMS=3};
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void S(const char*s){while(*s)L(*s++);}
struct tMP3Entry{char aFilename[16];uint32 nTrackLength,nTrackStreamPos;tMP3Entry*pNext;char*pLinkPath;};
uint32 opens; struct CStream{int id,tries;bool Open(const char*f,int hz=0){L(1);L(id);S(f);L(hz);return true;}bool Setup(){L(2);L(id);return opens>>tries++%8&1;}void SetPosMS(uint32 p){L(3);L(id);L(p);}void Start(){L(4);L(id);}void Close(){L(5);L(id);}};
bool IsThisTrackAt16KHz(uint32 f){return f&1;}
namespace Old {
CStream streams[MAX_STREAMS]; CStream*aStream[MAX_STREAMS]={&streams[0],&streams[1],&streams[2]}; uint32 nStreamLength[4]; tMP3Entry*_pMP3List; char _mp3DirectoryPath[8]="mp3/"; bool8 _bIsMp3Active; uint32 nNumMP3s,_CurMP3Index,_CurMP3Pos;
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
OpenSong(tMP3Entry *mp3, uint8 nFile, uint8 nStream, char *filename)
{
	if (mp3->pLinkPath != NULL)
		aStream[nStream]->Open(mp3->pLinkPath, IsThisTrackAt16KHz(nFile) ? 16000 : 32000);
	else {
		strcpy(filename, _mp3DirectoryPath);
		strcat(filename, mp3->aFilename);
		aStream[nStream]->Open(filename, IsThisTrackAt16KHz(nFile) ? 16000 : 32000);
	}
}

static void
OpenPreviousSong(tMP3Entry *e, uint8 nFile, uint8 nStream, char *filename)
{
	if (e->pLinkPath != NULL)
		aStream[nStream]->Open(e->pLinkPath, IsThisTrackAt16KHz(nFile) ? 16000 : 32000);
	else {
		strcpy(filename, _mp3DirectoryPath);
		strcat(filename, e->aFilename);

		aStream[nStream]->Open(filename);
	}
}

static void
StartStreamAt(uint8 nStream, uint32 position)
{
	if (position != 0)
		aStream[nStream]->SetPosMS(position);

	aStream[nStream]->Start();

	_bIsMp3Active = TRUE;
}

static void
StartFromPosition(CStream *stream, uint32 position)
{
	if (position != 0)
		stream->SetPosMS(position);

	stream->Start();
}

static void
MoveToNextMP3()
{
	if(++_CurMP3Index >= nNumMP3s) _CurMP3Index = 0;

	_CurMP3Pos = 0;
}

static bool
IsMp3PlayerJustStarted(uint32 i)
{
	return !_bIsMp3Active && i == 0;
}

static bool
HasNoSongAtPosition(uint32 &position, tMP3Entry *&e)
{
	return !_GetMP3PosFromStreamPos(&position, &e) && !e;
}


static bool
ResumeSong(uint8 nStream, uint32 position)
{
	if (aStream[nStream]->Setup()) {
		StartStreamAt(nStream, position);
		return true;
	} else {
		aStream[nStream]->Close();
	}
	return false;
}

static bool
PlaySongFromStart(uint8 nStream)
{
	if (aStream[nStream]->Setup()) {
		aStream[nStream]->Start();
#ifdef FIX_BUGS
		_bIsMp3Active = TRUE;
#endif
		return true;
	} else {
		aStream[nStream]->Close();
	}
	return false;
}

static bool
FindNextMP3(tMP3Entry *&mp3)
{
	MoveToNextMP3();

	mp3 = _GetMP3EntryByIndex(_CurMP3Index);
	if ( !mp3 )
	{
		mp3 = _pMP3List;
		if ( !_pMP3List )
			return false;
	}
	return true;
}

static bool
PlayMP3s(uint32 nPos, uint8 nStream, uint32 &position, uint8 &nFile)
{
	uint32 i = 0;
	char filename[MAX_PATH];

	do
	{
		// Switched to MP3 player just now
		if ( IsMp3PlayerJustStarted(i) )
		{
			if ( nPos > nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] )
				position = 0;
			tMP3Entry *e = _pMP3List;

			// Try to continue from previous song, if already started
			if(HasNoSongAtPosition(position, e)) {
				nFile = 0;
				return false;

			}
			OpenPreviousSong(e, nFile, nStream, filename);
			
			if (ResumeSong(nStream, position))
				return true;
			// fall through, start playing from another song
		} else {
			tMP3Entry *mp3;
			if ( !FindNextMP3(mp3) )
			{
				nFile = 0;
				_bIsMp3Active = FALSE;
				return false;
			}
			OpenSong(mp3, nFile, nStream, filename);

			if (PlaySongFromStart(nStream))
				return true;
		}
		_bIsMp3Active = FALSE;
	}
	while ( ++i < nNumMP3s );
	position = 0;
	nFile = 0;
	return false;
}

}
namespace New {
CStream streams[MAX_STREAMS]; CStream*aStream[MAX_STREAMS]={&streams[0],&streams[1],&streams[2]}; uint32 nStreamLength[4]; tMP3Entry*_pMP3List; char _mp3DirectoryPath[8]="mp3/"; bool8 _bIsMp3Active; uint32 nNumMP3s,_CurMP3Index,_CurMP3Pos;
// NEW CODE: above stand the stand-ins, below the words of the draft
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
OpenSong(tMP3Entry *mp3, uint8 nFile, uint8 nStream, char *filename)
{
	if (mp3->pLinkPath != NULL)
		aStream[nStream]->Open(mp3->pLinkPath, IsThisTrackAt16KHz(nFile) ? 16000 : 32000);
	else {
		strcpy(filename, _mp3DirectoryPath);
		strcat(filename, mp3->aFilename);
		aStream[nStream]->Open(filename, IsThisTrackAt16KHz(nFile) ? 16000 : 32000);
	}
}

static void
OpenPreviousSong(tMP3Entry *e, uint8 nFile, uint8 nStream, char *filename)
{
	if (e->pLinkPath != NULL)
		aStream[nStream]->Open(e->pLinkPath, IsThisTrackAt16KHz(nFile) ? 16000 : 32000);
	else {
		strcpy(filename, _mp3DirectoryPath);
		strcat(filename, e->aFilename);

		aStream[nStream]->Open(filename);
	}
}

static void
StartStreamAt(uint8 nStream, uint32 position)
{
	if (position != 0)
		aStream[nStream]->SetPosMS(position);

	aStream[nStream]->Start();

	_bIsMp3Active = TRUE;
}

static void
StartFromPosition(CStream *stream, uint32 position)
{
	if (position != 0)
		stream->SetPosMS(position);

	stream->Start();
}

static void
MoveToNextMP3()
{
	if(++_CurMP3Index >= nNumMP3s) _CurMP3Index = 0;

	_CurMP3Pos = 0;
}

static bool
IsMp3PlayerJustStarted(uint32 i)
{
	return !_bIsMp3Active && i == 0;
}

static bool
HasNoSongAtPosition(uint32 &position, tMP3Entry *&e)
{
	return !_GetMP3PosFromStreamPos(&position, &e) && !e;
}


static bool
ResumeSong(uint8 nStream, uint32 position)
{
	if (aStream[nStream]->Setup()) {
		StartStreamAt(nStream, position);
		return true;
	} else {
		aStream[nStream]->Close();
	}
	return false;
}

static bool
PlaySongFromStart(uint8 nStream)
{
	if (aStream[nStream]->Setup()) {
		aStream[nStream]->Start();
#ifdef FIX_BUGS
		_bIsMp3Active = TRUE;
#endif
		return true;
	} else {
		aStream[nStream]->Close();
	}
	return false;
}

static bool
FindNextMP3(tMP3Entry *&mp3)
{
	MoveToNextMP3();

	mp3 = _GetMP3EntryByIndex(_CurMP3Index);
	if ( !mp3 )
	{
		mp3 = _pMP3List;
		if ( !_pMP3List )
			return false;
	}
	return true;
}

// What comes of a try to play a song
enum eSongResult
{
	SONG_PLAYS,
	SONG_FAILS,
	NO_SONG_LEFT,
};

// Try to continue from previous song, if already started
static eSongResult
TryPreviousSong(uint32 nPos, uint8 nStream, uint32 &position, uint8 &nFile)
{
	char filename[MAX_PATH];

	if ( nPos > nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] )
		position = 0;
	tMP3Entry *e = _pMP3List;

	if(HasNoSongAtPosition(position, e)) {
		nFile = 0;
		return NO_SONG_LEFT;
	}
	OpenPreviousSong(e, nFile, nStream, filename);

	return ResumeSong(nStream, position) ? SONG_PLAYS : SONG_FAILS;
}

static eSongResult
TryNextSong(uint8 nStream, uint8 &nFile)
{
	char filename[MAX_PATH];
	tMP3Entry *mp3;

	if ( !FindNextMP3(mp3) )
	{
		nFile = 0;
		_bIsMp3Active = FALSE;
		return NO_SONG_LEFT;
	}
	OpenSong(mp3, nFile, nStream, filename);

	return PlaySongFromStart(nStream) ? SONG_PLAYS : SONG_FAILS;
}

static bool
PlayMP3s(uint32 nPos, uint8 nStream, uint32 &position, uint8 &nFile)
{
	uint32 i = 0;

	do
	{
		// Switched to MP3 player just now
		eSongResult result = IsMp3PlayerJustStarted(i) ?
			TryPreviousSong(nPos, nStream, position, nFile) :
			TryNextSong(nStream, nFile);
		if ( result != SONG_FAILS )
			return result == SONG_PLAYS;
		// start playing from another song
		_bIsMp3Active = FALSE;
	}
	while ( ++i < nNumMP3s );
	position = 0;
	nFile = 0;
	return false;
}

}
// END OF NEW
template<class P>void look(P play,uint32 nPos,uint8 st,uint32 p,uint8 f,std::vector<uint32>&l,bool8&on,uint32&i,uint32&at){lg=&l;l.clear();L(play(nPos,st,p,f));L(p);L(f);L(on);L(i);L(at);}
#define SET(NS) for(int q=0;q<3;q++)NS::streams[q]={q,0};NS::nStreamLength[2]=len;NS::_pMP3List=c?e:NULL;NS::_bIsMp3Active=on;NS::nNumMP3s=num;NS::_CurMP3Index=cur;NS::_CurMP3Pos=at;
int main(){const int n=500000;std::vector<uint32>a,b;char link[]="C:/music/far.mp3";
 for(int k=0;k<n;k++){tMP3Entry e[5];int c=R(6);uint32 pos=0;for(int i=0;i<c;i++){snprintf(e[i].aFilename,16,"song%d.mp3",i);e[i].nTrackLength=R(4)?R(300):0;e[i].nTrackStreamPos=pos;pos+=e[i].nTrackLength;e[i].pNext=i+1<c?&e[i+1]:NULL;e[i].pLinkPath=R(3)?NULL:link;}
  uint32 num=c?c:R(4),len=R(900),cur=R(7),at=R(300),nPos=R(1200),p=R(4)?nPos:R(1200);bool8 on=R(2);uint8 st=R(3),f=R(200);opens=R(2)?R(256):R(3)?0:1u<<R(8);SET(Old)SET(New)
  look(Old::PlayMP3s,nPos,st,p,f,a,Old::_bIsMp3Active,Old::_CurMP3Index,Old::_CurMP3Pos);look(New::PlayMP3s,nPos,st,p,f,b,New::_bIsMp3Active,New::_CurMP3Index,New::_CurMP3Pos);if(a!=b){printf("differs at list %d\n",k);return 1;}}
 printf("same: %d lists\n",n);}
