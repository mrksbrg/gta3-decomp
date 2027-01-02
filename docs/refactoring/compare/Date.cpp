// The old and the new comparison of two dates side by side: every pair of dates whose fields are 0, 1 or 2, and two million pairs by chance
// drawn: src/save/Date.cpp a8da82ee6 c08a2c0a3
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
namespace Old {
class CDate{public:int m_nSecond;int m_nMinute;int m_nHour;int m_nDay;int m_nMonth;int m_nYear;CDate();bool operator>(const CDate &right);bool operator<(const CDate &right);bool operator==(const CDate &right);};

CDate::CDate()
{
	m_nYear = 0;
	m_nSecond = 0;
	m_nMinute = 0;
	m_nHour = 0;
	m_nDay = 0;
	m_nMonth = 0;
}

static bool
IsLaterInDay(const CDate &left, const CDate &right)
{
	if (left.m_nHour > right.m_nHour)
		return true;
	if (left.m_nHour != right.m_nHour)
		return false;

	if (left.m_nMinute > right.m_nMinute)
		return true;
	if (left.m_nMinute != right.m_nMinute)
		return false;
	return left.m_nSecond > right.m_nSecond;
}

bool
CDate::operator>(const CDate &right)
{
	if (m_nYear > right.m_nYear)
		return true;
	if (m_nYear != right.m_nYear)
		return false;

	if (m_nMonth > right.m_nMonth)
		return true;
	if (m_nMonth != right.m_nMonth)
		return false;

	if (m_nDay > right.m_nDay)
		return true;
	if (m_nDay != right.m_nDay)
		return false;

	return IsLaterInDay(*this, right);
}

bool
CDate::operator<(const CDate &right)
{
	if (m_nYear < right.m_nYear)
		return true;
	if (m_nYear != right.m_nYear)
		return false;

	if (m_nMonth < right.m_nMonth)
		return true;
	if (m_nMonth != right.m_nMonth)
		return false;

	if (m_nDay < right.m_nDay)
		return true;
	if (m_nDay != right.m_nDay)
		return false;

	if (m_nHour < right.m_nHour)
		return true;
	if (m_nHour != right.m_nHour)
		return false;

	if (m_nMinute < right.m_nMinute)
		return true;
	if (m_nMinute != right.m_nMinute)
		return false;
	return m_nSecond < right.m_nSecond;
}

static bool
IsInAnotherMinute(const CDate &left, const CDate &right)
{
	return left.m_nYear != right.m_nYear || left.m_nMonth != right.m_nMonth || left.m_nDay != right.m_nDay || left.m_nHour != right.m_nHour || left.m_nMinute != right.m_nMinute;
}

bool
CDate::operator==(const CDate &right)
{
	if (IsInAnotherMinute(*this, right))
		return false;
	return m_nSecond == right.m_nSecond;
}

}
namespace New {
class CDate{public:int m_nSecond;int m_nMinute;int m_nHour;int m_nDay;int m_nMonth;int m_nYear;CDate();bool operator>(const CDate &right);bool operator<(const CDate &right);bool operator==(const CDate &right);};
// NEW CODE: above stand the stand-ins, below the words of the draft

CDate::CDate()
{
	m_nYear = 0;
	m_nSecond = 0;
	m_nMinute = 0;
	m_nHour = 0;
	m_nDay = 0;
	m_nMonth = 0;
}

static bool
IsLaterInDay(const CDate &left, const CDate &right)
{
	if (left.m_nHour > right.m_nHour)
		return true;
	if (left.m_nHour != right.m_nHour)
		return false;

	if (left.m_nMinute > right.m_nMinute)
		return true;
	if (left.m_nMinute != right.m_nMinute)
		return false;
	return left.m_nSecond > right.m_nSecond;
}

bool
CDate::operator>(const CDate &right)
{
	if (m_nYear > right.m_nYear)
		return true;
	if (m_nYear != right.m_nYear)
		return false;

	if (m_nMonth > right.m_nMonth)
		return true;
	if (m_nMonth != right.m_nMonth)
		return false;

	if (m_nDay > right.m_nDay)
		return true;
	if (m_nDay != right.m_nDay)
		return false;

	return IsLaterInDay(*this, right);
}

bool
CDate::operator<(const CDate &right)
{
	if (m_nYear < right.m_nYear)
		return true;
	if (m_nYear != right.m_nYear)
		return false;

	if (m_nMonth < right.m_nMonth)
		return true;
	if (m_nMonth != right.m_nMonth)
		return false;

	if (m_nDay < right.m_nDay)
		return true;
	if (m_nDay != right.m_nDay)
		return false;

	return IsLaterInDay(right, *this);
}

static bool
IsInAnotherMinute(const CDate &left, const CDate &right)
{
	return left.m_nYear != right.m_nYear || left.m_nMonth != right.m_nMonth || left.m_nDay != right.m_nDay || left.m_nHour != right.m_nHour || left.m_nMinute != right.m_nMinute;
}

bool
CDate::operator==(const CDate &right)
{
	if (IsInAnotherMinute(*this, right))
		return false;
	return m_nSecond == right.m_nSecond;
}

}
// END OF NEW
int*at(void*d,int i){return(int*)d+i;}
int main(){int n=0;Old::CDate a,b;New::CDate c,d;int v[12];for(int k=0;k<531441+2000000;k++){int q=k;for(int i=0;i<12;i++){v[i]=k<531441?q%3:R(3)?(i<6?(int)R(61):v[i-6]):(int)R(3000)-1500;q/=3;}
 for(int i=0;i<6;i++){*at(&a,i)=*at(&c,i)=v[i];*at(&b,i)=*at(&d,i)=v[i+6];}if((a<b)!=(c<d)||(a>b)!=(c>d)||(a==b)!=(c==d)){printf("differs at pair %d\n",k);return 1;}n++;}printf("same: %d pairs of dates\n",n);}
