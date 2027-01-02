// The old and the new _FindMP3s side by side: folders of up to eight files, each of which may be too long, a link, no song, or come when there is no memory; every call with what it gets, and the list that is left, compared
// not compared under: AUDIO_MSS, without it the file holds none of these functions
// missed: _FindMP3s: `+` for `*` in `char filepath[MAX_PATH*2];`, the names here are short, so a smaller buffer changes nothing; the line is the old one
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <new>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef uint8 bool8; typedef int32 S32;
#define TRUE 1
#define FALSE 0
#undef NULL
#define NULL 0
#define MAX_PATH 260
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
struct WIN32_FIND_DATA{char cFileName[MAX_PATH];};typedef int HANDLE;bool noMemory;
struct tMP3Entry{uint32 id;tMP3Entry*pNext;void*operator new(size_t n)throw(){L(20);if(noMemory)return 0;tMP3Entry*e=(tMP3Entry*)malloc(n);e->id=0;e->pNext=0;return e;}};
tMP3Entry*_pMP3List;uint32 nNumMP3s;int files,at;FILE*const REPORT=(FILE*)77;
void Name(WIN32_FIND_DATA&fd){sprintf(fd.cFileName,"song%d-%d",at,(int)R(1000));noMemory=R(12)==0;}
bool StartSearch(char*p,HANDLE&h,WIN32_FIND_DATA&fd){L(1);strcpy(p,"p");h=5;if(!files)return false;at=1;Name(fd);return true;}
int FindNextFile(HANDLE h,WIN32_FIND_DATA*fd){L(2);L(h);if(at>=files)return 0;at++;Name(*fd);return 1;}
void FindClose(HANDLE h){L(3);L(h);} FILE*report(const char*a,const char*b){L(4);S(a);S(b);return REPORT;}
#define fopen report
void File(FILE*f){L(f==REPORT);}
int32 MakeMP3Path(char*p,const WIN32_FIND_DATA&fd){L(5);S(fd.cFileName);sprintf(p,"MP3/%s",fd.cFileName);int32 n=R(6)?(int32)strlen(p):-(int32)R(2);L(n);return n;}
void StartReport(FILE*f,const char*n){L(6);File(f);S(n);} void ReportName(FILE*f,const WIN32_FIND_DATA&fd){L(7);File(f);S(fd.cFileName);}
bool8 Link(char*p,int32 n,bool8&b,FILE*f,int k){L(k);S(p);L(n);File(f);if(at==1||R(4))b=R(3)==0;if(b)strcat(p,"-link");return R(5)!=0;}
void CheckShortcutOfLongPath(char*p,int32 n,bool8&b,FILE*f){Link(p,n,b,f,8);}
bool8 MeasureMP3(char*p,FILE*f,S32&ms){L(9);S(p);File(f);ms=R(100000);return R(4)!=0;}
bool8 StartMP3List(const WIN32_FIND_DATA&fd,const S32&ms){L(10);S(fd.cFileName);L(ms);_pMP3List=new tMP3Entry;if(!_pMP3List)return FALSE;_pMP3List->id=ms+1;nNumMP3s=1;return TRUE;}
void StopSearch(HANDLE h,FILE*f){L(11);L(h);File(f);} void FinishReport(FILE*f){L(12);File(f);} void ReportValidMP3(FILE*f){L(13);File(f);}
void KeepLinkOfFirstMP3(const bool8&b,const char*p){L(14);L(b);S(p);L(_pMP3List->id);} void KeepLinkPath(tMP3Entry*e,const bool8&b,const char*p){L(15);L(e->id);L(b);S(p);}
void FillMP3(tMP3Entry*e,const WIN32_FIND_DATA&fd,const S32&ms){L(16);S(fd.cFileName);e->id=ms+1;L(ms);e->pNext=0;} void OutputDebugString(const char*s){L(17);S(s);}
bool8 PrepareFirstMP3(char*p,const WIN32_FIND_DATA&fd,bool8&b,FILE*f){int32 n=MakeMP3Path(p,fd);ReportName(f,fd);if(n<=0)return FALSE;return Link(p,n,b,f,18);}
namespace Old {
static void
_FindMP3s(void)
{
	tMP3Entry *pList;
	bool8 bShortcut;	
	bool8 bInitFirstEntry;	
	HANDLE hFind;
	char path[MAX_PATH];
	char filepath[MAX_PATH*2];
	S32 total_ms;
	WIN32_FIND_DATA fd;
	
	
	if ( !StartSearch(path, hFind, fd) )
		return;
	
	int32 filepathlen = MakeMP3Path(filepath, fd);
	
	if ( filepathlen <= 0)
	{
		FindClose(hFind);
		return;
	}
	
	FILE *f = fopen("MP3\\MP3Report.txt", "w");
	
	StartReport(f, fd.cFileName);
	

	CheckShortcutOfLongPath(filepath, filepathlen, bShortcut, f);
	
	if ( MeasureMP3(filepath, f, total_ms) )
	{
		if ( !StartMP3List(fd, total_ms) )
		{
			StopSearch(hFind, f);
			
			return;
		}
		
		pList = _pMP3List;
		
		KeepLinkOfFirstMP3(bShortcut, filepath);
		
		ReportValidMP3(f);
		
		bInitFirstEntry = FALSE;
	}
	else
	{
		bInitFirstEntry = TRUE;
	}
	
	while ( FindNextFile(hFind, &fd) )
	{
		if ( bInitFirstEntry )
		{
			if ( !PrepareFirstMP3(filepath, fd, bShortcut, f) )
				continue;

			
			if ( !MeasureMP3(filepath, f, total_ms) )
				continue;
			
			if ( !StartMP3List(fd, total_ms) )
				break;
			
			KeepLinkOfFirstMP3(bShortcut, filepath);
			
			pList = _pMP3List;
			
			ReportValidMP3(f);
			
			bInitFirstEntry = FALSE;
		}
		else
		{
			int32 filepathlen = MakeMP3Path(filepath, fd);
			
			if ( filepathlen <= 0 )
				continue;

			ReportName(f, fd);
		
			CheckShortcutOfLongPath(filepath, filepathlen, bShortcut, f);
			
			if ( !MeasureMP3(filepath, f, total_ms) )
				continue;
			
			pList->pNext = new tMP3Entry;
			
			tMP3Entry *e = pList->pNext;
			
			if ( e == NULL )
				break;
			
			pList = pList->pNext;
			
			FillMP3(e, fd, total_ms);
			
			KeepLinkPath(e, bShortcut, filepath);
			
			nNumMP3s++;
			
			OutputDebugString(fd.cFileName);
			
			ReportValidMP3(f);
		}
	}
	
	FinishReport(f);
	
	FindClose(hFind);
}

}
// END OF OLD
namespace New {
struct FoundFile
{
	const WIN32_FIND_DATA *fd;
	char *filepath;
	FILE *f;
	bool8 *bShortcut;
	S32 *total_ms;
};

static bool
AppendMP3(const FoundFile &file, tMP3Entry *&pList)
{
	int32 filepathlen = MakeMP3Path(file.filepath, *file.fd);
	
	if ( filepathlen <= 0 )
		return true;

	ReportName(file.f, *file.fd);

	CheckShortcutOfLongPath(file.filepath, filepathlen, *file.bShortcut, file.f);
	
	if ( !MeasureMP3(file.filepath, file.f, *file.total_ms) )
		return true;
	
	pList->pNext = new tMP3Entry;
	
	tMP3Entry *e = pList->pNext;
	
	if ( e == NULL )
		return false;
	
	pList = pList->pNext;
	
	FillMP3(e, *file.fd, *file.total_ms);
	
	KeepLinkPath(e, *file.bShortcut, file.filepath);
	
	nNumMP3s++;
	
	OutputDebugString(file.fd->cFileName);
	
	ReportValidMP3(file.f);
	return true;
}

static bool
BeginWithMP3(const FoundFile &file, tMP3Entry *&pList, bool8 &bInitFirstEntry)
{
	if ( !PrepareFirstMP3(file.filepath, *file.fd, *file.bShortcut, file.f) )
		return true;

	
	if ( !MeasureMP3(file.filepath, file.f, *file.total_ms) )
		return true;
	
	if ( !StartMP3List(*file.fd, *file.total_ms) )
		return false;
	
	KeepLinkOfFirstMP3(*file.bShortcut, file.filepath);
	
	pList = _pMP3List;
	
	ReportValidMP3(file.f);
	
	bInitFirstEntry = FALSE;
	return true;
}

static bool
AddMP3(const FoundFile &file, tMP3Entry *&pList, bool8 &bInitFirstEntry)
{
	if ( bInitFirstEntry )
		return BeginWithMP3(file, pList, bInitFirstEntry);
	return AppendMP3(file, pList);
}

static void
_FindMP3s(void)
{
	tMP3Entry *pList;
	bool8 bShortcut;	
	bool8 bInitFirstEntry;	
	HANDLE hFind;
	char path[MAX_PATH];
	char filepath[MAX_PATH*2];
	S32 total_ms;
	WIN32_FIND_DATA fd;
	
	
	if ( !StartSearch(path, hFind, fd) )
		return;
	
	int32 filepathlen = MakeMP3Path(filepath, fd);
	
	if ( filepathlen <= 0)
	{
		FindClose(hFind);
		return;
	}
	
	FILE *f = fopen("MP3\\MP3Report.txt", "w");
	
	StartReport(f, fd.cFileName);
	

	CheckShortcutOfLongPath(filepath, filepathlen, bShortcut, f);
	
	if ( MeasureMP3(filepath, f, total_ms) )
	{
		if ( !StartMP3List(fd, total_ms) )
		{
			StopSearch(hFind, f);
			
			return;
		}
		
		pList = _pMP3List;
		
		KeepLinkOfFirstMP3(bShortcut, filepath);
		
		ReportValidMP3(f);
		
		bInitFirstEntry = FALSE;
	}
	else
	{
		bInitFirstEntry = TRUE;
	}
	
	while ( FindNextFile(hFind, &fd) )
	{
		if ( !AddMP3({ &fd, filepath, f, &bShortcut, &total_ms }, pList, bInitFirstEntry) )
			break;
	}
	
	FinishReport(f);
	
	FindClose(hFind);
}

}
// END OF NEW

template<class T>void run(uint32 seed,T find){sd=seed;files=R(9);_pMP3List=0;nNumMP3s=0;at=0;find();L(99);L(nNumMP3s);L(sd);for(tMP3Entry*e=_pMP3List;e;){L(e->id);tMP3Entry*n=e->pNext;free(e);e=n;}}
int main(){std::vector<uint32>a,b;const int n=200000;for(int k=1;k<=n;k++){a.clear();lg=&a;run(k*2654435u+1,Old::_FindMP3s);b.clear();lg=&b;run(k*2654435u+1,New::_FindMP3s);if(a!=b){printf("differs: folder %d\n",k);return 1;}}printf("same: %d folders\n",n);}
