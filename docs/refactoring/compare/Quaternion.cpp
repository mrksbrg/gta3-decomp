// The old and the new operators of CQuaternion side by side, bit by bit
// With GTA_PS2 the operator += is written for the processor of the PS2 and builds on no other machine; the code of both halves is the same there but for the operator that is compared here
// not compared under: GTA_PS2, its halves are assembler of the PS2 and build on no other machine, so somebody has to read them
// drawn: src/math/Quaternion.cpp a8da82ee6 39382b89d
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
struct CQuaternion{float x,y,z,w;CQuaternion(){}CQuaternion(float a,float b,float c,float d):x(a),y(b),z(c),w(d){}void Copy(const CQuaternion&q){x=q.x;y=q.y;z=q.z;w=q.w;}CQuaternion&operator=(CQuaternion const&);const CQuaternion&operator+=(CQuaternion const&);const CQuaternion&operator-=(CQuaternion const&);CQuaternion operator-()const{return CQuaternion(-x,-y,-z,-w);}};

CQuaternion&
CQuaternion::operator=(CQuaternion const &rhs)
{
#ifdef GTA_PS2
	__asm__ __volatile__("\n\
		lq	$8,(%1)\n\
		sq	$8,(%0)\n\
		": : "r" (this), "r" (&rhs)
		 : "$8", "memory");
#else
	x = rhs.x;
	y = rhs.y;
	z = rhs.z;
	w = rhs.w;
#endif
	return *this;
}

const CQuaternion &
CQuaternion::operator+=(CQuaternion const &right)
{
#ifdef GTA_PS2
	__asm__ __volatile__("\n\
		lqc2	vf01,(%0)\n\
		lqc2	vf02,(%1)\n\
		vadd	vf01,vf01,vf02\n\
		sqc2	vf01,(%0)\n\
		": : "r" (this), "r" (&right)
		 : "memory");
#else
	x += right.x;
	y += right.y;
	z += right.z;
	w += right.w;
#endif
	return *this;
}

const CQuaternion &
CQuaternion::operator-=(CQuaternion const &right)
{
#ifdef GTA_PS2
	__asm__ __volatile__("\n\
		lqc2	vf01,(%0)\n\
		lqc2	vf02,(%1)\n\
		vsub	vf01,vf01,vf02\n\
		sqc2	vf01,(%0)\n\
		": : "r" (this), "r" (&right)
		 : "memory");
#else
	x -= right.x;
	y -= right.y;
	z -= right.z;
	w -= right.w;
#endif
	return *this;
}
}
namespace New {
struct CQuaternion{float x,y,z,w;CQuaternion(){}CQuaternion(float a,float b,float c,float d):x(a),y(b),z(c),w(d){}void Copy(const CQuaternion&q){x=q.x;y=q.y;z=q.z;w=q.w;}CQuaternion&operator=(CQuaternion const&);const CQuaternion&operator+=(CQuaternion const&);const CQuaternion&operator-=(CQuaternion const&);CQuaternion operator-()const{return CQuaternion(-x,-y,-z,-w);}};
// NEW CODE: above stand the stand-ins, below the words of the draft

CQuaternion&
CQuaternion::operator=(CQuaternion const &rhs)
{
	Copy(rhs);
	return *this;
}

const CQuaternion &
CQuaternion::operator+=(CQuaternion const &right)
{
#ifdef GTA_PS2
	__asm__ __volatile__("\n\
		lqc2	vf01,(%0)\n\
		lqc2	vf02,(%1)\n\
		vadd	vf01,vf01,vf02\n\
		sqc2	vf01,(%0)\n\
		": : "r" (this), "r" (&right)
		 : "memory");
#else
	x += right.x;
	y += right.y;
	z += right.z;
	w += right.w;
#endif
	return *this;
}

const CQuaternion &
CQuaternion::operator-=(CQuaternion const &right)
{
	*this += -right;
	return *this;
}
}
// END OF NEW
float any(){uint32 u=R(65536)<<16;u|=R(65536);float f;if(R(6)==0){static const float s[]={0.0f,-0.0f,1.0f,-1.0f,INFINITY,-INFINITY,1e-42f,3.4e38f};return s[R(8)];}memcpy(&f,&u,4);return f==f?f:0;}
void W(float f){if(f==f)F(f);else L(1);} // which not-a-number comes out is not compared
template<class Q>void run(const float*f,int own,std::vector<uint32>&l){lg=&l;l.clear();Q a(f[0],f[1],f[2],f[3]),b(f[4],f[5],f[6],f[7]),c(1,2,3,4);const Q*r=&(a-=own?a:b);L(r==&a);W(a.x);W(a.y);W(a.z);W(a.w);r=&(c=b);L(r==&c);W(c.x);W(c.y);W(c.z);W(c.w);a+=c;W(a.x);W(a.y);W(a.z);W(a.w);a=a;W(a.x);W(b.x);W(b.w);}
int main(){const int n=3000000;std::vector<uint32>a,b;for(int k=0;k<n;k++){float f[8];for(float&x:f)x=any();if(R(9)==0)f[4]=f[0];int own=R(8)==0;run<Old::CQuaternion>(f,own,a);run<New::CQuaternion>(f,own,b);if(a!=b){printf("differs at try %d\n",k);return 1;}}printf("same: %d pairs\n",n);}
