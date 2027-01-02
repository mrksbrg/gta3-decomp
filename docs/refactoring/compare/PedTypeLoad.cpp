// The old and the new CPedType::LoadPedData side by side: made-up texts of PED.DAT, with tabs, commas, empty lines and words without a break at the end
// drawn: src/peds/PedTypeLoad.cpp a8da82ee6 280d0016c
// missed: PedTypeLoad.cpp:257 `>=` -> `>` if(lp >= linelen || // FIX: game uses == here, but this is safer if we have empty lines, the end of a line counts as white space, so lp is never just linelen
// missed: PedTypeLoad.cpp:171 `0` -> `1` return c != '\n' && c != '\0';, past the end of the line the loop of the caller stops as well
// missed: PedTypeLoad.cpp:243 `type = NUM_PEDTYPES;` -> `nothing` type = NUM_PEDTYPES;, a text begins with the line of a type
// missed: PedTypeLoad.cpp:250 `<` -> `<=` while(text.bp < text.len){, behind the last end of a line there is nothing to take
// missed: PedTypeLoad.cpp:171 `&&` -> `||` return c != '\n' && c != '\0';, past the end of the line the loop of the caller stops as well
// missed: AddPedFlags: `<` for `<=` in `while(sscanf(&rest.line[lp], "%s", rest.word) == 1 && lp <= rest.len){`, at the end of the line there is no word, and that is asked for first
// missed: IsBeforeLineEnd: `||` for `&&` in `return c != '\n' && c != '\0';`, past the end of the line the loop of the caller stops as well
// missed: IsBeforeLineEnd: `` for `!` in `return c != '\n' && c != '\0';`, past the end of the line the loop of the caller stops as well
// missed: CPedType::LoadPedData: `>` for `>=` in `if(lp >= linelen ||		// FIX: game uses == here, but this is safer if we have empty lines`, the end of a line counts as white space, so lp is never just linelen
// missed: CPedType::LoadPedData: ` <= ` for ` < ` in `while(text.bp < text.len){`, behind the last end of a line there is nothing to take
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <sys/types.h>
#ifdef _WIN32
typedef int ssize_t;
#endif
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32;
#define nil NULL
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
std::string text; size_t asked; void*operator new[](size_t n){asked=n;return malloc(n);} void operator delete[](void*p)noexcept{free(p);}
struct CFileMgr{static void SetDir(const char*d){L(1);S(d);}static ssize_t LoadFile(const char*n,uint8*b,int max,const char*m){L(2);S(n);L(max);S(m);L(asked);if(asked<(size_t)max)return 0;memset(b,'Z',max); // what follows the text is no end of a line
 memcpy(b,text.data(),text.size());return text.size();}};
struct Kind{uint32 m_flag;float unknown1,unknown2,unknown3,unknown4,unknown5;uint32 m_threats,m_avoid;}; enum{NUM_PEDTYPES=5}; Kind kinds[NUM_PEDTYPES+1];
namespace Old {
struct CPedType{static Kind*ms_apPedType[NUM_PEDTYPES+1];static void LoadPedData(void);static uint32 FindPedFlag(char*w){L(3);S(w);return 1u<<(w[0]*7+w[1])%31;}static int32 FindPedType(char*w){L(4);S(w);return w[0]%NUM_PEDTYPES;}};Kind*CPedType::ms_apPedType[NUM_PEDTYPES+1]={&kinds[0],&kinds[1],&kinds[2],&kinds[3],&kinds[4],&kinds[5]};


static bool
IsReturnOrComma(char *buf, ssize_t bp)
{
	return buf[bp] == '\r' || buf[bp] == ',';
}

static bool
IsBeforeLineEnd(char *line, int lp)
{
	return line[lp] != '\n' && line[lp] != '\0';
}

static void
SkipWord(char *line, int &lp)
{
	while(line[lp] != ' ' && IsBeforeLineEnd(line, lp))
		lp++;
	// skip white space
	while(line[lp] == ' ')
		lp++;
}

static bool
IsSeparator(char *buf, ssize_t bp)
{
	return IsReturnOrComma(buf, bp) || buf[bp] == '\t';
}

static int
ReadLine(char *buf, ssize_t buflen, ssize_t &bp, char *line)
{
	int linelen;
	for(linelen = 0; buf[bp] != '\n' && bp < buflen; bp++){
		if(IsSeparator(buf, bp))
			line[linelen++] = ' ';
		else
			line[linelen++] = buf[bp];
	}
	bp++;
	line[linelen] = '\0';
	return linelen;
}

// The rest of a line, from the first flag on, and room for one word of it
struct RestOfLine
{
	char *line;
	char *word;
	int start;
	int len;
};

static void
AddPedFlags(const RestOfLine &rest, uint32 &flags)
{
	int lp = rest.start;
	while(sscanf(&rest.line[lp], "%s", rest.word) == 1 && lp <= rest.len){
		flags |= CPedType::FindPedFlag(rest.word);
		SkipWord(rest.line, lp);
	}
}

void
CPedType::LoadPedData(void)
{
	char *buf;
	char line[256];
	char word[32];
	ssize_t bp, buflen;
	int lp, linelen;
	int type;
	uint32 flags;
	float f1, f2, f3, f4, f5;

	type = NUM_PEDTYPES;
	buf = new char[16 * 1024];

	CFileMgr::SetDir("DATA");
	buflen = CFileMgr::LoadFile("PED.DAT", (uint8*)buf, 16 * 1024, "r");
	CFileMgr::SetDir("");

	for(bp = 0; bp < buflen; ){
		// read file line by line
		linelen = ReadLine(buf, buflen, bp, line);

		// skip white space
		for(lp = 0; line[lp] <= ' '; lp++);

		if(lp >= linelen ||		// FIX: game uses == here, but this is safer if we have empty lines
		   line[lp] == '#')
			continue;

		// Game uses just "line" here since sscanf already trims whitespace, but this is safer
		sscanf(&line[lp], "%s", word);

		if(strcmp(word, "Threat") == 0){
			flags = 0;
			lp += 7;
			AddPedFlags({ line, word, lp, linelen }, flags);
			ms_apPedType[type]->m_threats = flags;
		}else if(strcmp(word, "Avoid") == 0){
			flags = 0;
			lp += 6;
			AddPedFlags({ line, word, lp, linelen }, flags);
			ms_apPedType[type]->m_avoid = flags;
		}else{
			sscanf(line, "%s %f %f %f %f %f", word, &f1, &f2, &f3, &f4, &f5);
			type = FindPedType(word);
			ms_apPedType[type]->m_flag = FindPedFlag(word);
			// unknown values
			ms_apPedType[type]->unknown1 = f1 / 50.0f;
			ms_apPedType[type]->unknown2 = f2 / 50.0f;
			ms_apPedType[type]->unknown3 = f3 / 50.0f;
			ms_apPedType[type]->unknown4 = f4;
			ms_apPedType[type]->unknown5 = f5;

		}
	}

	delete[] buf;
}
}
namespace New {
struct CPedType{static Kind*ms_apPedType[NUM_PEDTYPES+1];static void LoadPedData(void);static uint32 FindPedFlag(char*w){L(3);S(w);return 1u<<(w[0]*7+w[1])%31;}static int32 FindPedType(char*w){L(4);S(w);return w[0]%NUM_PEDTYPES;}};Kind*CPedType::ms_apPedType[NUM_PEDTYPES+1]={&kinds[0],&kinds[1],&kinds[2],&kinds[3],&kinds[4],&kinds[5]};
// NEW CODE: above stand the stand-ins, below the words of the draft


static bool
IsReturnOrComma(char c)
{
	return c == '\r' || c == ',';
}

static bool
IsBeforeLineEnd(char c)
{
	return c != '\n' && c != '\0';
}

static void
SkipWord(char *line, int &lp)
{
	while(line[lp] != ' ' && IsBeforeLineEnd(line[lp]))
		lp++;
	// skip white space
	while(line[lp] == ' ')
		lp++;
}

static bool
IsSeparator(char c)
{
	return IsReturnOrComma(c) || c == '\t';
}

// The text of a file, and how far it has been read
struct TextOfFile
{
	char *buf;
	ssize_t len;
	ssize_t bp;
};

static int
ReadLine(TextOfFile &text, char *line)
{
	int linelen;
	for(linelen = 0; text.buf[text.bp] != '\n' && text.bp < text.len; text.bp++){
		if(IsSeparator(text.buf[text.bp]))
			line[linelen++] = ' ';
		else
			line[linelen++] = text.buf[text.bp];
	}
	text.bp++;
	line[linelen] = '\0';
	return linelen;
}

// The rest of a line, from the first flag on, and room for one word of it
struct RestOfLine
{
	char *line;
	char *word;
	int start;
	int len;
};

static void
AddPedFlags(const RestOfLine &rest, uint32 &flags)
{
	int lp = rest.start;
	while(sscanf(&rest.line[lp], "%s", rest.word) == 1 && lp <= rest.len){
		flags |= CPedType::FindPedFlag(rest.word);
		SkipWord(rest.line, lp);
	}
}

void
CPedType::LoadPedData(void)
{
	char *buf;
	char line[256];
	char word[32];
	int lp, linelen;
	int type;
	uint32 flags;
	float f1, f2, f3, f4, f5;

	type = NUM_PEDTYPES;
	buf = new char[16 * 1024];

	CFileMgr::SetDir("DATA");
	TextOfFile text = { buf, CFileMgr::LoadFile("PED.DAT", (uint8*)buf, 16 * 1024, "r"), 0 };
	CFileMgr::SetDir("");

	while(text.bp < text.len){
		// read file line by line
		linelen = ReadLine(text, line);

		// skip white space
		for(lp = 0; line[lp] <= ' '; lp++);

		if(lp >= linelen ||		// FIX: game uses == here, but this is safer if we have empty lines
		   line[lp] == '#')
			continue;

		// Game uses just "line" here since sscanf already trims whitespace, but this is safer
		sscanf(&line[lp], "%s", word);

		if(strcmp(word, "Threat") == 0){
			flags = 0;
			lp += 7;
			AddPedFlags({ line, word, lp, linelen }, flags);
			ms_apPedType[type]->m_threats = flags;
		}else if(strcmp(word, "Avoid") == 0){
			flags = 0;
			lp += 6;
			AddPedFlags({ line, word, lp, linelen }, flags);
			ms_apPedType[type]->m_avoid = flags;
		}else{
			sscanf(line, "%s %f %f %f %f %f", word, &f1, &f2, &f3, &f4, &f5);
			type = FindPedType(word);
			ms_apPedType[type]->m_flag = FindPedFlag(word);
			// unknown values
			ms_apPedType[type]->unknown1 = f1 / 50.0f;
			ms_apPedType[type]->unknown2 = f2 / 50.0f;
			ms_apPedType[type]->unknown3 = f3 / 50.0f;
			ms_apPedType[type]->unknown4 = f4;
			ms_apPedType[type]->unknown5 = f5;

		}
	}

	delete[] buf;
}
}
// END OF NEW
std::string gap(){const char*g[]={" ","\t",",","  "," \t ",", "};return g[R(6)];}
std::string word(){const char*w[]={"PLAYER1","COP","GANG1","CIVMALE","GUN","FAST_CAR","Threat","Avoid","x","EMERGENCY"};return w[R(10)];}
int main(){const int n=200000;std::vector<uint32>a,b;for(int k=0;k<n;k++){text="";int c=1+R(12);for(int i=0;i<c;i++){std::string l;int w=i?R(7):0;if(R(4)==0)l+=gap();
   if(w<2){l+=word()=="x"?"COP":"GANG2";for(int j=0;j<5;j++){l+=gap();l+=std::to_string((int)R(2000)-1000);if(R(2))l+="."+std::to_string(R(100));}}
   else if(w<6){l+=w<4?"Threat":"Avoid";int f=R(6);for(int j=0;j<f;j++)l+=gap()+word();}else l+="# "+word();
   if(R(5)==0)l+=gap();if(R(3)==0)l+="\r";text+=l;if(i<c-1||R(3))text+="\n";}
  std::vector<uint32>*o[]={&a,&b};for(int q=0;q<2;q++){lg=o[q];lg->clear();memset((void*)kinds,0,sizeof kinds);q?New::CPedType::LoadPedData():Old::CPedType::LoadPedData();for(Kind&i:kinds){L(i.m_flag);F(i.unknown1);F(i.unknown2);F(i.unknown3);F(i.unknown4);F(i.unknown5);L(i.m_threats);L(i.m_avoid);}}
  if(a!=b){printf("differs at text %d:\n%s\n",k,text.c_str());return 1;}}printf("same: %d texts\n",n);}
