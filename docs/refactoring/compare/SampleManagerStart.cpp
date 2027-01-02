// The old and the new _FindMP3s side by side: folders with files, shortcuts, broken files and long names by chance; every text that is written and the whole list compared
// not compared under: AUDIO_OAL, without it the file holds none of these functions
// drawn: src/audio/SampleManagerStart.cpp a8da82ee6 ce279045a
// missed: SampleManagerStart.cpp:437 `true` -> `false` return true;, the path is never empty
// missed: SampleManagerStart.cpp:436 `>` -> `>=` if ( !(strlen(filepath) > 0) ), the path begins with the folder and is never empty
// missed: SampleManagerStart.cpp:436 `0` -> `1` if ( !(strlen(filepath) > 0) ), the path begins with the folder and is never empty
// missed: SampleManagerStart.cpp:423 `false` -> `true` return false;, only without memory, and then new does not come back
// missed: SampleManagerStart.cpp:497 `break;` -> `nothing` break;, only without memory, and then new does not come back
// missed: SampleManagerStart.cpp:417 `false` -> `true` return false;, only without memory, and then new does not come back
// missed: SampleManagerStart.cpp:416 `0` -> `1` if (!(filepathlen > 0)), the path begins with the folder and is never empty
// missed: SampleManagerStart.cpp:416 `>` -> `>=` if (!(filepathlen > 0)), the path begins with the folder and is never empty
// missed: SampleManagerStart.cpp:449 `false` -> `true` return false;, only without memory, and then new does not come back
// missed: SampleManagerStart.cpp:391 `false` -> `true` return false;, only without memory, and then new does not come back
// missed: TakeFirstMP3: ` >= ` for ` > ` in `if (!(filepathlen > 0))`, the path begins with the folder and is never empty
// missed: StartMP3List: `true` for `false` in `return false;`, only without memory, and then new does not come back
// missed: TakeNextMP3: `true` for `false` in `return false;`, only without memory, and then new does not come back
// missed: _FindMP3s: `;` for `break;` in `break;`, only without memory, and then new does not come back
// missed: TakeNextMP3: ` >= ` for ` > ` in `if ( !(strlen(filepath) > 0) )`, the path begins with the folder and is never empty
// missed: TakeFirstMP3: `true` for `false` in `return false;`, only without memory, and then new does not come back
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
#include <cstdlib>
#include <string>
#define TRUE 1
#define FALSE 0
#define MAX_PATH 64
#define INVALID_HANDLE_VALUE nil
typedef void*HANDLE;struct WIN32_FIND_DATA{char cFileName[80];};struct tMP3Entry{char aFilename[40];uint32 nTrackLength;tMP3Entry*pNext;char*pLinkPath;};
struct File{std::string name,link;int ms;};std::vector<File>dir;size_t at;std::string folder;bool noFolder;tMP3Entry*_pMP3List;uint32 nNumMP3s;char _mp3DirectoryPath[MAX_PATH+40];
void OutputDebugString(const char*s){L(1);S(s);}char*getcwd(char*p,int n){if(noFolder)return nil;strcpy(p,folder.c_str());return p;}void perror_(const char*s){L(2);S(s);}
#define perror perror_
char*casepath(const char*p){L(3);S(p);return nil;}
bool give(WIN32_FIND_DATA*d){if(at>=dir.size())return false;strcpy(d->cFileName,dir[at].name.c_str());return true;}
HANDLE FindFirstFile(const char*p,WIN32_FIND_DATA*d){L(4);S(p);at=0;return give(d)?&at:nil;}bool FindNextFile(HANDLE,WIN32_FIND_DATA*d){L(5);at++;return give(d);}void FindClose(HANDLE){L(6);}
bool _ResolveLink(const char*p,char*o){L(7);S(p);if(dir[at].link.empty())return false;strcpy(o,dir[at].link.c_str());return true;}
struct Stream{bool Open(const char*p){L(8);S(p);return dir[at].ms>0;}uint32 GetLengthMS(){L(9);return dir[at].ms;}void Close(){L(10);}}strm;Stream*aStream[1]={&strm};
#define printf(...) L(77) // the warning about a path that is too long
namespace Old {
static void
SetLinkPath(tMP3Entry *e, bool8 bShortcut, WIN32_FIND_DATA fd, char *filepath)
{
	if ( bShortcut )
	{
		e->pLinkPath = new char [MAX_PATH + sizeof(fd.cFileName)];
		strcpy(e->pLinkPath, filepath);
	}
	else
	{
		e->pLinkPath = NULL;
	}
}

static void
ResolveShortcut(bool8 &bShortcut, char *filepath)
{
	if ( _ResolveLink(filepath, filepath) )
	{
		OutputDebugString("Resolving Link");
		OutputDebugString(filepath);
		bShortcut = TRUE;
	}
	else
		bShortcut = FALSE;
}

static void
FillNewEntry(bool8 bShortcut, int total_ms, WIN32_FIND_DATA fd, char *filepath)
{
	_pMP3List->nTrackLength = total_ms;
	_pMP3List->pNext = NULL;

	if (bShortcut)
	{
		_pMP3List->pLinkPath = new char[MAX_PATH + sizeof(fd.cFileName)];
		strcpy(_pMP3List->pLinkPath, filepath);
	}
	else
	{
		_pMP3List->pLinkPath = NULL;
	}
}

static bool8
FindMP3Folder(char (&path)[MAX_PATH])
{
	if (getcwd(_mp3DirectoryPath, MAX_PATH) == NULL) {
		perror("getcwd: ");
		return FALSE;
	}

	if (strlen(_mp3DirectoryPath) + 1 > MAX_PATH - 10) {
		// This is not gonna end well
		printf("MP3 folder path is too long, no place left for file names. MP3 finding aborted.\n");
		return FALSE;
	}
	
	OutputDebugString("Finding MP3s...");
	strcpy(path, _mp3DirectoryPath);
	strcat(path, "\\MP3\\");

#if !defined(_WIN32)
	char *actualPath = casepath(path);
	if (actualPath) {
		strcpy(path, actualPath);
		free(actualPath);
	}
#endif
	
	strcpy(_mp3DirectoryPath, path);
	OutputDebugString(_mp3DirectoryPath);
	
	strcat(path, "*");
	return TRUE;
}

static bool
ResolveFirstLink(char *filepath, size_t filepathlen, bool8 &bShortcut)
{
	if (_ResolveLink(filepath, filepath))
	{
		OutputDebugString("Resolving Link");
		OutputDebugString(filepath);
		bShortcut = TRUE;
	}
	else
	{
		bShortcut = FALSE;
		if (filepathlen > MAX_PATH) {
			return false;
		}
	}
	return true;
}

static bool
MeasureMP3(char *filepath, int &total_ms)
{
	if (aStream[0] && aStream[0]->Open(filepath))
	{
		total_ms = aStream[0]->GetLengthMS();
		aStream[0]->Close();
		return true;
	}

	strcat(filepath, " - NOT A VALID MP3");
	OutputDebugString(filepath);
	return false;
}

static bool
StartMP3List(const WIN32_FIND_DATA &fd, char *filepath, int total_ms, bool8 bShortcut)
{
	OutputDebugString(fd.cFileName);

	_pMP3List = new tMP3Entry;

	if (_pMP3List == NULL)
		return false;

	nNumMP3s = 1;

	strcpy(_pMP3List->aFilename, fd.cFileName);

	FillNewEntry(bShortcut, total_ms, fd, filepath);
	return true;
}

static void
FillMP3(tMP3Entry *e, const WIN32_FIND_DATA &fd, int total_ms)
{
	strcpy(e->aFilename, fd.cFileName);
	e->nTrackLength = total_ms;
	e->pNext = NULL;
}

static void
_FindMP3s(void)
{
	tMP3Entry *pList;
	bool8 bShortcut;	
	bool8 bInitFirstEntry;	
	HANDLE hFind;
	char path[MAX_PATH];
	int total_ms;
	WIN32_FIND_DATA fd;
	char filepath[MAX_PATH + sizeof(fd.cFileName)];
	
	if (!FindMP3Folder(path))
		return;
	
	hFind = FindFirstFile(path, &fd);
	
	if ( hFind == INVALID_HANDLE_VALUE ) 
	{
		return;
	}

	bShortcut = FALSE;
	bInitFirstEntry = TRUE;

	do
	{	
		strcpy(filepath, _mp3DirectoryPath);
		strcat(filepath, fd.cFileName);
			
		if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, ".."))
			continue;

		size_t filepathlen = strlen(filepath);

		if ( bInitFirstEntry )
		{
			if (!(filepathlen > 0))
				break;
			if (!ResolveFirstLink(filepath, filepathlen, bShortcut))
				continue;
			if ( !MeasureMP3(filepath, total_ms) )
				continue;
			if ( !StartMP3List(fd, filepath, total_ms, bShortcut) )
				break;

			pList = _pMP3List;

			bInitFirstEntry = FALSE;
		}
		else
		{
			if ( !(filepathlen > 0) )
				continue;
			ResolveShortcut(bShortcut, filepath);
			
			if ( !MeasureMP3(filepath, total_ms) )
				continue;
			OutputDebugString(fd.cFileName);
			
			pList->pNext = new tMP3Entry;
			
			tMP3Entry *e = pList->pNext;
			
			if ( e == NULL )
				break;
			
			pList = pList->pNext;
			
			FillMP3(e, fd, total_ms);
			
			SetLinkPath(e, bShortcut, fd, filepath);
			
			nNumMP3s++;
			
			OutputDebugString(fd.cFileName);
		}
	} while (FindNextFile(hFind, &fd));

	FindClose(hFind);
}

}
namespace New {
// NEW CODE: above stand the stand-ins, below the words of the draft
static void
SetLinkPath(tMP3Entry *e, bool8 bShortcut, WIN32_FIND_DATA fd, char *filepath)
{
	if ( bShortcut )
	{
		e->pLinkPath = new char [MAX_PATH + sizeof(fd.cFileName)];
		strcpy(e->pLinkPath, filepath);
	}
	else
	{
		e->pLinkPath = NULL;
	}
}

static void
ResolveShortcut(bool8 &bShortcut, char *filepath)
{
	if ( _ResolveLink(filepath, filepath) )
	{
		OutputDebugString("Resolving Link");
		OutputDebugString(filepath);
		bShortcut = TRUE;
	}
	else
		bShortcut = FALSE;
}

static void
FillNewEntry(bool8 bShortcut, int total_ms, WIN32_FIND_DATA fd, char *filepath)
{
	_pMP3List->nTrackLength = total_ms;
	_pMP3List->pNext = NULL;

	if (bShortcut)
	{
		_pMP3List->pLinkPath = new char[MAX_PATH + sizeof(fd.cFileName)];
		strcpy(_pMP3List->pLinkPath, filepath);
	}
	else
	{
		_pMP3List->pLinkPath = NULL;
	}
}

static bool8
FindMP3Folder(char (&path)[MAX_PATH])
{
	if (getcwd(_mp3DirectoryPath, MAX_PATH) == NULL) {
		perror("getcwd: ");
		return FALSE;
	}

	if (strlen(_mp3DirectoryPath) + 1 > MAX_PATH - 10) {
		// This is not gonna end well
		printf("MP3 folder path is too long, no place left for file names. MP3 finding aborted.\n");
		return FALSE;
	}
	
	OutputDebugString("Finding MP3s...");
	strcpy(path, _mp3DirectoryPath);
	strcat(path, "\\MP3\\");

#if !defined(_WIN32)
	char *actualPath = casepath(path);
	if (actualPath) {
		strcpy(path, actualPath);
		free(actualPath);
	}
#endif
	
	strcpy(_mp3DirectoryPath, path);
	OutputDebugString(_mp3DirectoryPath);
	
	strcat(path, "*");
	return TRUE;
}

static bool
ResolveFirstLink(char *filepath, size_t filepathlen, bool8 &bShortcut)
{
	if (_ResolveLink(filepath, filepath))
	{
		OutputDebugString("Resolving Link");
		OutputDebugString(filepath);
		bShortcut = TRUE;
	}
	else
	{
		bShortcut = FALSE;
		if (filepathlen > MAX_PATH) {
			return false;
		}
	}
	return true;
}

static bool
MeasureMP3(char *filepath, int &total_ms)
{
	if (aStream[0] && aStream[0]->Open(filepath))
	{
		total_ms = aStream[0]->GetLengthMS();
		aStream[0]->Close();
		return true;
	}

	strcat(filepath, " - NOT A VALID MP3");
	OutputDebugString(filepath);
	return false;
}

static bool
StartMP3List(const WIN32_FIND_DATA &fd, char *filepath, int total_ms, bool8 bShortcut)
{
	OutputDebugString(fd.cFileName);

	_pMP3List = new tMP3Entry;

	if (_pMP3List == NULL)
		return false;

	nNumMP3s = 1;

	strcpy(_pMP3List->aFilename, fd.cFileName);

	FillNewEntry(bShortcut, total_ms, fd, filepath);
	return true;
}

static void
FillMP3(tMP3Entry *e, const WIN32_FIND_DATA &fd, int total_ms)
{
	strcpy(e->aFilename, fd.cFileName);
	e->nTrackLength = total_ms;
	e->pNext = NULL;
}

// false: the search for music ends here
static bool
TakeFirstMP3(const WIN32_FIND_DATA &fd, char *filepath, tMP3Entry *&pList)
{
	int total_ms;
	bool8 bShortcut;
	size_t filepathlen = strlen(filepath);

	if (!(filepathlen > 0))
		return false;
	if (!ResolveFirstLink(filepath, filepathlen, bShortcut))
		return true;
	if ( !MeasureMP3(filepath, total_ms) )
		return true;
	if ( !StartMP3List(fd, filepath, total_ms, bShortcut) )
		return false;

	pList = _pMP3List;
	return true;
}

// false: the search for music ends here
static bool
TakeNextMP3(const WIN32_FIND_DATA &fd, char *filepath, tMP3Entry *&pList)
{
	int total_ms;
	bool8 bShortcut;

	if ( !(strlen(filepath) > 0) )
		return true;
	ResolveShortcut(bShortcut, filepath);

	if ( !MeasureMP3(filepath, total_ms) )
		return true;
	OutputDebugString(fd.cFileName);

	pList->pNext = new tMP3Entry;

	tMP3Entry *e = pList->pNext;

	if ( e == NULL )
		return false;

	pList = pList->pNext;

	FillMP3(e, fd, total_ms);

	SetLinkPath(e, bShortcut, fd, filepath);

	nNumMP3s++;

	OutputDebugString(fd.cFileName);
	return true;
}

static bool
IsFolderLink(const char *name)
{
	return !strcmp(name, ".") || !strcmp(name, "..");
}

static void
_FindMP3s(void)
{
	tMP3Entry *pList = NULL;
	HANDLE hFind;
	char path[MAX_PATH];
	WIN32_FIND_DATA fd;
	char filepath[MAX_PATH + sizeof(fd.cFileName)];
	
	if (!FindMP3Folder(path))
		return;
	
	hFind = FindFirstFile(path, &fd);
	
	if ( hFind == INVALID_HANDLE_VALUE ) 
	{
		return;
	}

	do
	{	
		strcpy(filepath, _mp3DirectoryPath);
		strcat(filepath, fd.cFileName);
			
		if (IsFolderLink(fd.cFileName))
			continue;

		if ( !(pList == NULL ? TakeFirstMP3(fd, filepath, pList) : TakeNextMP3(fd, filepath, pList)) )
			break;
	} while (FindNextFile(hFind, &fd));

	FindClose(hFind);
}

}
// END OF NEW
#undef printf
int main(){const int n=400000;int files=0;std::vector<uint32>a,b;for(int k=0;k<n;k++){noFolder=R(60)==0;folder=std::string(1+R(60),'d');dir.clear();int c=R(9);for(int i=0;i<c;i++){File f;int w=R(12);int ln=1+R(30);f.name=w==0?".":w==1?"..":std::string(ln,'a'+R(26));if(R(3)==0){int ll=1+R(70);f.link=std::string(ll,'A'+R(26));}f.ms=R(4)?1+R(99999):0;dir.push_back(f);}bool none=R(20)==0;aStream[0]=none?nil:&strm;
 for(int i=0;i<2;i++){std::vector<uint32>&l=i?b:a;l.clear();lg=&l;_pMP3List=nil;nNumMP3s=0;i?New::_FindMP3s():Old::_FindMP3s();L(nNumMP3s);if(!i)files+=nNumMP3s;for(tMP3Entry*e=_pMP3List;e;){S(e->aFilename);L(e->nTrackLength);L(e->pLinkPath!=nil);if(e->pLinkPath)S(e->pLinkPath);tMP3Entry*x=e->pNext;delete[]e->pLinkPath;delete e;e=x;}}
 if(a!=b){printf("differs at folder %d\n",k);return 1;}}printf("same: %d folders, %d files taken\n",n,files);}
