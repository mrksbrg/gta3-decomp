// The old and the new CCamera::LoadPathSplines side by side: texts of numbers by chance; every value and every read compared
// settings: FIX_BUGS
// drawn: src/core/CameraCutscene.cpp a8da82ee6 7057199a9
// missed: CameraCutscene.cpp:123 `32` -> `33` void StartToken(void) { memset(token, 0, 32); n = 0; }, n follows the text and is set to 0 next
// missed: CameraCutscene.cpp:123 `0` -> `1` void StartToken(void) { memset(token, 0, 32); n = 0; }, n follows the text and is set to 0 next
// missed: ClearPathSplines: ` <= ` for ` < ` in `for(j = 0; j < CCamPathSplines::MAXPATHLENGTH; j++)`, one place too far is the first of the next row, and behind the last row stands a value that is set later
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
#include <string>
#include <cstdlib>
enum{MAX_NUM_OF_SPLINETYPES=4};std::string in;size_t at;template<class... T>bool IsOneOf(char c,T... t){bool r=false;int x[]={(r=r||c==t,0)...};(void)x;return r;}
struct CFileMgr{static int Read(int f,char*c,int n){L(f);L(n);*c=at<in.size()?in[at]:0;at++;return 1;}};
namespace Old {
struct CCamPathSplines{enum{MAXPATHLENGTH=60};float m_arr_PathData[MAXPATHLENGTH];};struct CCamera{CCamPathSplines m_arrPathArray[MAX_NUM_OF_SPLINETYPES];bool m_bStartingSpline;void LoadPathSplines(int file);};


static void
StorePathValue(CCamera *camera, int i, int j, const char *token)
{
#ifdef FIX_BUGS
	if(i < MAX_NUM_OF_SPLINETYPES && j < CCamPathSplines::MAXPATHLENGTH)
#endif
	camera->m_arrPathArray[i].m_arr_PathData[j] = atof(token);
}

static void
ClearPathSplines(CCamera *camera)
{
	int i, j;

	for(i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
		for(j = 0; j < CCamPathSplines::MAXPATHLENGTH; j++)
			camera->m_arrPathArray[i].m_arr_PathData[j] = 0.0f;
}

void
CCamera::LoadPathSplines(int file)
{
	bool reading = true;
	char c, token[32] = { 0 };
	int i, j, n;

	n = 0;

	ClearPathSplines(this);

	m_bStartingSpline = false;

	i = 0;
	j = 0;
	while(reading){
		CFileMgr::Read(file, &c, 1);
		if(IsOneOf(c, '+', '-', '.',
		              '0', '1', '2', '3', '4',
		              '5', '6', '7', '8', '9',
		              'e', 'E')){
			token[n++] = c;
		}else switch(c){
		case '\0':
			reading = false;
			break;

		case ',':
			StorePathValue(this, i, j, token);
			j++;
			memset(token, 0, 32);
			n = 0;
			break;

		case ';':
			StorePathValue(this, i, j, token);
			i++;
			j = 0;
			memset(token, 0, 32);
			n = 0;
		}
	}
}

}
namespace New {
struct CCamPathSplines{enum{MAXPATHLENGTH=60};float m_arr_PathData[MAXPATHLENGTH];};struct CCamera{CCamPathSplines m_arrPathArray[MAX_NUM_OF_SPLINETYPES];bool m_bStartingSpline;void LoadPathSplines(int file);};
// NEW CODE: above stand the stand-ins, below the words of the draft


static void
StorePathValue(CCamera *camera, int i, int j, const char *token)
{
#ifdef FIX_BUGS
	if(i < MAX_NUM_OF_SPLINETYPES && j < CCamPathSplines::MAXPATHLENGTH)
#endif
	camera->m_arrPathArray[i].m_arr_PathData[j] = atof(token);
}

static void
ClearPathSplines(CCamera *camera)
{
	int i, j;

	for(i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
		for(j = 0; j < CCamPathSplines::MAXPATHLENGTH; j++)
			camera->m_arrPathArray[i].m_arr_PathData[j] = 0.0f;
}

// Which value comes next, and the part of its text that was read
struct PathValueReader
{
	int i;
	int j;
	int n;
	char token[32];

	void StartToken(void) { memset(token, 0, 32); n = 0; }
};

static bool
IsPartOfNumber(char c)
{
	return IsOneOf(c, '+', '-', '.',
	                  '0', '1', '2', '3', '4',
	                  '5', '6', '7', '8', '9',
	                  'e', 'E');
}

// false at the end of the text
static bool
TakePathCharacter(CCamera *cam, PathValueReader &reader, char c)
{
	if(IsPartOfNumber(c)){
		reader.token[reader.n++] = c;
		return true;
	}
	if(c == ',' || c == ';'){
		StorePathValue(cam, reader.i, reader.j, reader.token);
		if(c == ','){
			reader.j++;
		}else{
			reader.i++;
			reader.j = 0;
		}
		reader.StartToken();
	}
	return c != '\0';
}

void
CCamera::LoadPathSplines(int file)
{
	bool reading = true;
	char c;
	PathValueReader reader;

	reader.i = 0;
	reader.j = 0;
	reader.StartToken();

	ClearPathSplines(this);

	m_bStartingSpline = false;

	while(reading){
		CFileMgr::Read(file, &c, 1);
		reading = TakePathCharacter(this, reader, c);
	}
}

}
// END OF NEW
#ifdef FIX_BUGS
enum{ENDS=5,ROWS=70}; // what doesn't fit is left out with FIX_BUGS only
#else
enum{ENDS=3,ROWS=58};
#endif
template<class C>void run(){static struct{C c;float behind[200];}all;C&c=all.c;for(float&f:all.behind)f=7;for(int i=0;i<4;i++)for(int j=0;j<60;j++)c.m_arrPathArray[i].m_arr_PathData[j]=7;c.m_bStartingSpline=true;at=0;c.LoadPathSplines(3);L((uint32)at);L(c.m_bStartingSpline);for(int i=0;i<4;i++)for(int j=0;j<60;j++)F(c.m_arrPathArray[i].m_arr_PathData[j]);for(float f:all.behind)F(f);}
int main(){const int n=200000;std::vector<uint32>a,b;const char al[]="0123456789+-.eE,,,,; \nxf";for(int k=0;k<n;k++){in="";int run_=0,ends=0,row=0,len=R(R(4)?200:700);bool few=R(4)==0;if(few)len=300+R(500);for(int i=0;i<len;i++){char c=al[R(24)];if(c==';'&&few&&R(20))c=',';if(c==';'&&++ends>ENDS)c=' ';if(c==','&&++row>ROWS)c=' ';if(c==',')run_=0;else if(c==';')run_=row=0;else if(++run_>31)c=' ';in+=c;}
 a.clear();lg=&a;run<Old::CCamera>();b.clear();lg=&b;run<New::CCamera>();if(a!=b){printf("differs at text %d: %s\n",k,in.c_str());return 1;}}printf("same: %d texts\n",n);}
