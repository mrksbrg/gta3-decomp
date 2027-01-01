// The old and the new CAutomobile::PreRender side by side: cars of every kind with their sirens, and the rain on their roofs; every call compared, in order
// drawn: src/vehicles/CarPreRender.cpp a8da82ee6 176dbce45
// missed: CarPreRender.cpp:428 `<` -> `<=` tSirenLight light = t < 512 ? siren.light1 : siren.light2;, at 512 the light is dimmed to 0
// missed: CarPreRender.cpp:434 `100` -> `101` if(t < 100), at 100 the factor is 1
// missed: CarPreRender.cpp:428 `512` -> `513` tSirenLight light = t < 512 ? siren.light1 : siren.light2;, at 512 the light is dimmed to 0
// missed: CarPreRender.cpp:466 `break;` -> `nothing` break;, the last case of the switch
// missed: CarPreRender.cpp:436 `100` -> `101` else if(t > (512-100)), at 412 the factor is 1
// missed: CarPreRender.cpp:434 `<` -> `<=` if(t < 100), at 100 the factor is 1
// missed: CarPreRender.cpp:411 `<` -> `<=` while(i < ARRAY_SIZE(aSirens)-1 && aSirens[i].modelIndex != modelIndex), the last row is the answer for every other model
// missed: CarPreRender.cpp:436 `>` -> `>=` else if(t > (512-100)), at 412 the factor is 1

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
#include <initializer_list>
#include <cstdlib>
#include <cstdarg>
#define Abs(a) ((a) < 0 ? -(a) : (a))
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}};void V(const CVector&v){F(v.x);F(v.y);F(v.z);}
CVector operator*(const CVector&a,float f){return CVector(a.x*f,a.y*f,a.z*f);}CVector operator*(float f,const CVector&a){return CVector(a.x*f,a.y*f,a.z*f);}CVector operator/(const CVector&a,float f){return CVector(a.x/f,a.y/f,a.z/f);}CVector operator+(const CVector&a,const CVector&b){return CVector(a.x+b.x,a.y+b.y,a.z+b.z);}CVector operator-(const CVector&a,const CVector&b){return CVector(a.x-b.x,a.y-b.y,a.z-b.z);}float DotProduct(const CVector&a,const CVector&b){return a.x*b.x+a.y*b.y+a.z*b.z;}
float rf(){return((int)R(20001)-10000)*.001f;}CVector rv(){float a=rf(),b=rf(),c=rf();return CVector(a,b,c);}
#define TWOPI 6.28318531f
typedef uintptr_t uintptr;uint32 now,rs;struct CTimer{static uint32 GetTimeInMilliseconds(){return now;}};struct Mat{CVector a,b,c,p;CVector operator*(const CVector&v)const{return a*v.x+b*v.y+c*v.z+p;}};
enum{MI_FIRETRUCK=97,MI_AMBULAN=106,MI_FBICAR=107,MI_TAXI=110,MI_POLICE=116,MI_ENFORCER=117,MI_RHINO=122,MI_DODO=126,MI_CABBIE=128,MI_RCBANDIT=131,MI_BORGNINE=148};const int models[]={97,106,107,110,116,117,122,126,128,131,148,90};
struct CGeneral{static int GetRandomNumber(){rs=rs*69069+1;L(7);return rs>>16;}static float GetRandomNumberInRange(float a,float b){L(8);F(a);F(b);rs=rs*69069+1;return a+(b-a)*(rs>>16)/65536.0f;}};
struct CWeather{static float Rain;};float CWeather::Rain;bool dry1,dry2;struct CCullZones{static bool CamNoRain(){return dry1;}static bool PlayerNoRain(){return dry2;}};enum{PARTICLE_RAIN_SPLASHUP=33,CAR_WHEEL_RM=5,CARWHEEL_REAR_LEFT=1,CARWHEEL_REAR_RIGHT=3};
struct CParticle{static void AddParticle(int t,const CVector&p,const CVector&d,void*e,float s,int r,int q,int f){L(20);L(t);V(p);V(d);L(e!=nil);F(s);L(r);L(q);L(f);}};struct CAntennas{static void RegisterOne(uintptr,const CVector&u,const CVector&p,float f){L(21);V(u);V(p);F(f);}};
struct CVehicleModelInfo{int i;}info;struct CModelInfo{static void*GetModelInfo(int i){L(22);L(i);info.i=i;return&info;}};struct CColTriangle{uint16 a,b,c;};struct CColModel{int numTriangles;CColTriangle triangles[6];CVector v[8];void GetTrianglePoint(CVector&p,int i){L(23);L(i);p=v[i];}}col;
struct CCoronas{enum{TYPE_STAR,FLARE_NONE=0,FLARE_HEADLIGHTS=2,REFLECTION_OFF=0,LOSCHECK_OFF=0,STREAK_OFF=0};
static void RegisterCorona(uint32 id,uint8 r,uint8 g,uint8 b,uint8 a,const CVector&p,float s,float d,uint8 t,int8 f,uint8 x,uint8 y,uint8 z,float w){L(1);L(id);L(r);L(g);L(b);L(a);V(p);F(s);F(d);L(t);L(f);L(x);L(y);L(z);F(w);}
static void UpdateCoronaCoors(uint32 id,const CVector&p,float d,float w){L(2);L(id);V(p);F(d);F(w);}};
namespace Old {
struct CAutomobile{int m;Mat t;CVector m_vecMoveSpeed;void*m_aCarNodes[6];bool m_bSirenOrAlarm,bTaxiLight,bEngineOn;uint32 id;int GetModelIndex(){return m;}Mat&GetMatrix(){return t;}CVector GetPosition(){return t.p;}CVector GetUp(){return t.c;}CVector GetForward(){return t.b;}CColModel*GetColModel(){L(24);return&col;}void AddDamagedVehicleParticles(){L(25);}void PreRender(void);};
struct CShadows{static void StoreShadowForCar(CAutomobile*){L(26);}};void SmokeFromWheels(CAutomobile*,float f){L(27);F(f);}void SmokeFromMiddleWheel(CAutomobile*,int w,int i,const CVector&o){L(28);L(w);L(i);V(o);}void SmokeFromExhaust(CAutomobile*,CVehicleModelInfo*i,float f){L(29);L(i->i);F(f);}void ShowLights(CAutomobile*,CVehicleModelInfo*i){L(30);L(i->i);}void AddFbiLight(CAutomobile*){L(31);}void ShowTaxiSign(CAutomobile*){L(32);}
struct tSirenLight;void ShineWithSiren(CAutomobile*,CVector&pos,const tSirenLight&l);


static bool
HasCarLights(CAutomobile *car)
{
	return car->GetModelIndex() != MI_RCBANDIT && car->GetModelIndex() != MI_DODO &&
	       car->GetModelIndex() != MI_RHINO;
}

static bool
ShouldAddRainOnCar(float fwdSpeed)
{
	return !CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() &&
	       Abs(fwdSpeed) < 20.0f && CWeather::Rain > 0.02f;
}




struct SpinningWheel
{
	int i;
	int drawParticles;
};



struct SkiddingWheel
{
	int i;
	int drawParticles;
};


// How the front of a car is seen, and whether its lights are off for a moment
// How the back of a car is seen, and whether its lights are off for a moment
struct RollingWheel
{
	int i;
	float fwdSpeed;
	int drawParticles;
};






struct tSirenLight
{
	uint8 r;
	uint8 g;
	uint8 b;
};


static void
ShowSiren(CAutomobile *car)
{
	int i;
	CVector pos1, pos2;
	uint8 r1, g1, b1;
	uint8 r2, g2, b2;
	uint8 r, g, b;

	switch(car->GetModelIndex()){
	case MI_FIRETRUCK:
		pos1 = CVector(1.1f,  1.7f, 2.0f);
		pos2 = CVector(-1.1f, 1.7f, 2.0f);
		r1 = 255; g1 = 0; b1 = 0;
		r2 = 255; g2 = 255; b2 = 0;
		break;
	case MI_AMBULAN:
		pos1 = CVector(1.1f,  0.9f, 1.6f);
		pos2 = CVector(-1.1f, 0.9f, 1.6f);
		r1 = 255; g1 = 0; b1 = 0;
		r2 = 255; g2 = 255; b2 = 255;
		break;
	case MI_POLICE:
		pos1 = CVector(0.7f,  -0.4f, 1.0f);
		pos2 = CVector(-0.7f, -0.4f, 1.0f);
		r1 = 255; g1 = 0; b1 = 0;
		r2 = 0; g2 = 0; b2 = 255;
		break;
	case MI_ENFORCER:
		pos1 = CVector(1.1f,  0.8f, 1.2f);
		pos2 = CVector(-1.1f, 0.8f, 1.2f);
		r1 = 255; g1 = 0; b1 = 0;
		r2 = 0; g2 = 0; b2 = 255;
		break;
	}

	uint32 t = CTimer::GetTimeInMilliseconds() & 0x3FF; // 1023
	if(t < 512){
		r = r1/6;
		g = g1/6;
		b = b1/6;
	}else{
		r = r2/6;
		g = g2/6;
		b = b2/6;
	}

	t = CTimer::GetTimeInMilliseconds() & 0x1FF; // 511
	if(t < 100){
		float f = t/100.0f;
		r *= f;
		g *= f;
		b *= f;
	}else if(t > (512-100)){
		float f = (512-t)/100.0f;
		r *= f;
		g *= f;
		b *= f;
	}

	CVector pos = car->GetPosition();
	ShineWithSiren(car, pos, { r, g, b });

	pos1 = car->GetMatrix() * pos1;
	pos2 = car->GetMatrix() * pos2;

	for(i = 0; i < 4; i++){
		uint8 sirenTimer = ((CTimer::GetTimeInMilliseconds() + (i<<6))>>8) & 3;
		pos = (pos1*i + pos2*(3.0f-i))/3.0f;

		switch(sirenTimer){
		case 0:
			CCoronas::RegisterCorona((uintptr)car + 21 + i,
				r1, g1, b1, 255,
				pos, 0.4f, 50.0f,
				CCoronas::TYPE_STAR,
				i == 1 ? CCoronas::FLARE_HEADLIGHTS : CCoronas::FLARE_NONE,
				CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
			break;
		case 2:
			CCoronas::RegisterCorona((uintptr)car + 21 + i,
				r2, g2, b2, 255,
				pos, 0.4f, 50.0f,
				CCoronas::TYPE_STAR,
				CCoronas::FLARE_NONE,
				CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
			break;
		default:
			CCoronas::UpdateCoronaCoors((uintptr)car + 21 + i, pos, 50.0f, 0.0f);
			break;
		}
	}
}





static void
ShowSirenIfOn(CAutomobile *car)
{
	if(car->m_bSirenOrAlarm){
		ShowSiren(car);
	}
}

static void
ShowLightOfFbiCar(CAutomobile *car)
{
	if(car->m_bSirenOrAlarm){
		AddFbiLight(car);
	}
}

static void
ShowTaxiSignIfOn(CAutomobile *car)
{
	if(car->bTaxiLight){
		ShowTaxiSign(car);
	}
}

static void
ShowSignOnRoof(CAutomobile *car)
{
	switch(car->GetModelIndex()){
	case MI_FBICAR:
		ShowLightOfFbiCar(car);
		break;

	case MI_TAXI:
	case MI_CABBIE:
	case MI_BORGNINE:
		ShowTaxiSignIfOn(car);
		break;
	}
}

static void
ShowSirenOrSign(CAutomobile *car)
{
	switch(car->GetModelIndex()){
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_POLICE:
	case MI_ENFORCER:
		ShowSirenIfOn(car);
		break;

	default:
		ShowSignOnRoof(car);
		break;
	}
}



void
CAutomobile::PreRender(void)
{
	int i, j, n;
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());

	if(GetModelIndex() == MI_RCBANDIT){
		CVector pos = GetMatrix() * CVector(0.218f, -0.444f, 0.391f);
		CAntennas::RegisterOne((uintptr)this, GetUp(), pos, 1.0f);
	}

	float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward())*180.0f;


	// Wheel particles

	SmokeFromWheels(this, fwdSpeed);

	if(m_aCarNodes[CAR_WHEEL_RM]){
		// assume middle wheels are two units before rear ones
		CVector offset = GetForward()*2.0f;

		SmokeFromMiddleWheel(this, CARWHEEL_REAR_LEFT, 5, offset);
		SmokeFromMiddleWheel(this, CARWHEEL_REAR_RIGHT, 6, offset);
	}


	// Rain on roof
	if(ShouldAddRainOnCar(fwdSpeed)){
		CColModel *colModel = GetColModel();

		for(i = 0; i < colModel->numTriangles; i++){
			CVector p1, p2, p3, c;

			colModel->GetTrianglePoint(p1, colModel->triangles[i].a);
			p1 = GetMatrix() * p1;
			colModel->GetTrianglePoint(p2, colModel->triangles[i].b);
			p2 = GetMatrix() * p2;
			colModel->GetTrianglePoint(p3, colModel->triangles[i].c);
			p3 = GetMatrix() * p3;
			c = (p1 + p2 + p3)/3.0f;

			n = 6.0f*CWeather::Rain;
			for(j = 0; j <= n; j++)
				CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP,
					c + CVector(CGeneral::GetRandomNumberInRange(-0.4f, 0.4f), CGeneral::GetRandomNumberInRange(-0.4f, 0.4f), 0.0f),
					CVector(0.0f, 0.0f, 0.0f),
					nil, 0.0f, 0, 0, CGeneral::GetRandomNumber() & 1);
		}
	}

	AddDamagedVehicleParticles();

	// Exhaust smoke
	if(bEngineOn && fwdSpeed < 90.0f){
		SmokeFromExhaust(this, mi, fwdSpeed);
	}


	// Siren and taxi lights
	ShowSirenOrSign(this);

	if(HasCarLights(this)) {
	ShowLights(this, mi);
	// end of lights
	}

	CShadows::StoreShadowForCar(this);
}
}
namespace New {
struct CAutomobile{int m;Mat t;CVector m_vecMoveSpeed;void*m_aCarNodes[6];bool m_bSirenOrAlarm,bTaxiLight,bEngineOn;uint32 id;int GetModelIndex(){return m;}Mat&GetMatrix(){return t;}CVector GetPosition(){return t.p;}CVector GetUp(){return t.c;}CVector GetForward(){return t.b;}CColModel*GetColModel(){L(24);return&col;}void AddDamagedVehicleParticles(){L(25);}void PreRender(void);};
struct CShadows{static void StoreShadowForCar(CAutomobile*){L(26);}};void SmokeFromWheels(CAutomobile*,float f){L(27);F(f);}void SmokeFromMiddleWheel(CAutomobile*,int w,int i,const CVector&o){L(28);L(w);L(i);V(o);}void SmokeFromExhaust(CAutomobile*,CVehicleModelInfo*i,float f){L(29);L(i->i);F(f);}void ShowLights(CAutomobile*,CVehicleModelInfo*i){L(30);L(i->i);}void AddFbiLight(CAutomobile*){L(31);}void ShowTaxiSign(CAutomobile*){L(32);}
struct tSirenLight;void ShineWithSiren(CAutomobile*,CVector&pos,const tSirenLight&l);
// NEW CODE: above stand the stand-ins, below the words of the draft


static bool
HasCarLights(CAutomobile *car)
{
	return car->GetModelIndex() != MI_RCBANDIT && car->GetModelIndex() != MI_DODO &&
	       car->GetModelIndex() != MI_RHINO;
}

static bool
ShouldAddRainOnCar(float fwdSpeed)
{
	return !CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() &&
	       Abs(fwdSpeed) < 20.0f && CWeather::Rain > 0.02f;
}




struct SpinningWheel
{
	int i;
	int drawParticles;
};



struct SkiddingWheel
{
	int i;
	int drawParticles;
};


// How the front of a car is seen, and whether its lights are off for a moment
// How the back of a car is seen, and whether its lights are off for a moment
struct RollingWheel
{
	int i;
	float fwdSpeed;
	int drawParticles;
};






struct tSirenLight
{
	uint8 r;
	uint8 g;
	uint8 b;
};


// The two ends of the siren of a car and their colours
struct tSirenOfModel
{
	int32 modelIndex;
	float x;
	float y;
	float z;
	tSirenLight light1;
	tSirenLight light2;
};

static const tSirenOfModel aSirens[] = {
	{ MI_FIRETRUCK, 1.1f, 1.7f, 2.0f, { 255, 0, 0 }, { 255, 255, 0 } },
	{ MI_AMBULAN, 1.1f, 0.9f, 1.6f, { 255, 0, 0 }, { 255, 255, 255 } },
	{ MI_POLICE, 0.7f, -0.4f, 1.0f, { 255, 0, 0 }, { 0, 0, 255 } },
	{ MI_ENFORCER, 1.1f, 0.8f, 1.2f, { 255, 0, 0 }, { 0, 0, 255 } },
};

static const tSirenOfModel &
FindSirenOfModel(int32 modelIndex)
{
	uint32 i = 0;
	while(i < ARRAY_SIZE(aSirens)-1 && aSirens[i].modelIndex != modelIndex)
		i++;
	return aSirens[i];
}

static void
DimSirenLight(tSirenLight &light, float f)
{
	light.r *= f;
	light.g *= f;
	light.b *= f;
}

static tSirenLight
FindSirenLightNow(const tSirenOfModel &siren)
{
	uint32 t = CTimer::GetTimeInMilliseconds() & 0x3FF; // 1023
	tSirenLight light = t < 512 ? siren.light1 : siren.light2;
	light.r /= 6;
	light.g /= 6;
	light.b /= 6;

	t = CTimer::GetTimeInMilliseconds() & 0x1FF; // 511
	if(t < 100)
		DimSirenLight(light, t/100.0f);
	else if(t > (512-100))
		DimSirenLight(light, (512-t)/100.0f);
	return light;
}

static void
RegisterSirenCorona(uint32 id, const CVector &pos, const tSirenLight &light, int8 flareType)
{
	CCoronas::RegisterCorona(id,
		light.r, light.g, light.b, 255,
		pos, 0.4f, 50.0f,
		CCoronas::TYPE_STAR,
		flareType,
		CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
}

static void
ShowSirenCorona(CAutomobile *car, int i, const CVector &pos, const tSirenOfModel &siren)
{
	uint8 sirenTimer = ((CTimer::GetTimeInMilliseconds() + (i<<6))>>8) & 3;

	switch(sirenTimer){
	case 0:
		RegisterSirenCorona((uintptr)car + 21 + i, pos, siren.light1, i == 1 ? CCoronas::FLARE_HEADLIGHTS : CCoronas::FLARE_NONE);
		break;
	case 2:
		RegisterSirenCorona((uintptr)car + 21 + i, pos, siren.light2, CCoronas::FLARE_NONE);
		break;
	default:
		CCoronas::UpdateCoronaCoors((uintptr)car + 21 + i, pos, 50.0f, 0.0f);
		break;
	}
}

static void
ShowSiren(CAutomobile *car)
{
	const tSirenOfModel &siren = FindSirenOfModel(car->GetModelIndex());

	CVector pos = car->GetPosition();
	ShineWithSiren(car, pos, FindSirenLightNow(siren));

	CVector pos1 = car->GetMatrix() * CVector(siren.x, siren.y, siren.z);
	CVector pos2 = car->GetMatrix() * CVector(-siren.x, siren.y, siren.z);

	for(int i = 0; i < 4; i++)
		ShowSirenCorona(car, i, (pos1*i + pos2*(3.0f-i))/3.0f, siren);
}





static void
ShowSirenIfOn(CAutomobile *car)
{
	if(car->m_bSirenOrAlarm){
		ShowSiren(car);
	}
}

static void
ShowLightOfFbiCar(CAutomobile *car)
{
	if(car->m_bSirenOrAlarm){
		AddFbiLight(car);
	}
}

static void
ShowTaxiSignIfOn(CAutomobile *car)
{
	if(car->bTaxiLight){
		ShowTaxiSign(car);
	}
}

static void
ShowSignOnRoof(CAutomobile *car)
{
	switch(car->GetModelIndex()){
	case MI_FBICAR:
		ShowLightOfFbiCar(car);
		break;

	case MI_TAXI:
	case MI_CABBIE:
	case MI_BORGNINE:
		ShowTaxiSignIfOn(car);
		break;
	}
}

static void
ShowSirenOrSign(CAutomobile *car)
{
	switch(car->GetModelIndex()){
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_POLICE:
	case MI_ENFORCER:
		ShowSirenIfOn(car);
		break;

	default:
		ShowSignOnRoof(car);
		break;
	}
}



static void
SplashOnTriangle(CAutomobile *car, CColModel *colModel, int triangle)
{
	int j, n;
	CVector p1, p2, p3, c;

	colModel->GetTrianglePoint(p1, colModel->triangles[triangle].a);
	p1 = car->GetMatrix() * p1;
	colModel->GetTrianglePoint(p2, colModel->triangles[triangle].b);
	p2 = car->GetMatrix() * p2;
	colModel->GetTrianglePoint(p3, colModel->triangles[triangle].c);
	p3 = car->GetMatrix() * p3;
	c = (p1 + p2 + p3)/3.0f;

	n = 6.0f*CWeather::Rain;
	for(j = 0; j <= n; j++)
		CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP,
			c + CVector(CGeneral::GetRandomNumberInRange(-0.4f, 0.4f), CGeneral::GetRandomNumberInRange(-0.4f, 0.4f), 0.0f),
			CVector(0.0f, 0.0f, 0.0f),
			nil, 0.0f, 0, 0, CGeneral::GetRandomNumber() & 1);
}

void
CAutomobile::PreRender(void)
{
	int i;
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());

	if(GetModelIndex() == MI_RCBANDIT){
		CVector pos = GetMatrix() * CVector(0.218f, -0.444f, 0.391f);
		CAntennas::RegisterOne((uintptr)this, GetUp(), pos, 1.0f);
	}

	float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward())*180.0f;


	// Wheel particles

	SmokeFromWheels(this, fwdSpeed);

	if(m_aCarNodes[CAR_WHEEL_RM]){
		// assume middle wheels are two units before rear ones
		CVector offset = GetForward()*2.0f;

		SmokeFromMiddleWheel(this, CARWHEEL_REAR_LEFT, 5, offset);
		SmokeFromMiddleWheel(this, CARWHEEL_REAR_RIGHT, 6, offset);
	}


	// Rain on roof
	if(ShouldAddRainOnCar(fwdSpeed)){
		CColModel *colModel = GetColModel();

		for(i = 0; i < colModel->numTriangles; i++){
			SplashOnTriangle(this, colModel, i);
		}
	}

	AddDamagedVehicleParticles();

	// Exhaust smoke
	if(bEngineOn && fwdSpeed < 90.0f){
		SmokeFromExhaust(this, mi, fwdSpeed);
	}


	// Siren and taxi lights
	ShowSirenOrSign(this);

	if(HasCarLights(this)) {
	ShowLights(this, mi);
	// end of lights
	}

	CShadows::StoreShadowForCar(this);
}
}
// END OF NEW
#define REST(NS) namespace NS{void ShineWithSiren(CAutomobile*,CVector&pos,const tSirenLight&l){L(33);V(pos);L(l.r);L(l.g);L(l.b);}}
REST(Old) REST(New)
struct CarData{int m;Mat t;CVector v;bool node,siren,taxi,engine;};alignas(16) char room[1024];
template<class A>void run(const CarData&d){static_assert(sizeof(A)<=sizeof room,"");A&c=*(A*)room;memset(room,0,sizeof room);c.m=d.m;c.t=d.t;c.m_vecMoveSpeed=d.v;c.m_aCarNodes[CAR_WHEEL_RM]=d.node?room:nil;c.m_bSirenOrAlarm=d.siren;c.bTaxiLight=d.taxi;c.bEngineOn=d.engine;c.PreRender();}
int main(){const int n=1000000;std::vector<uint32>a,b;for(int k=0;k<n;k++){CarData d={models[R(12)],{rv(),rv(),rv(),rv()},rv(),R(2)!=0,R(4)!=0,R(2)!=0,R(2)!=0};d.v=d.v*(R(3)?.002f:.05f);if(R(40)==0){d.t.b=CVector(0,1,0);d.v=CVector(0,.5f,0);}now=k<262144?k/2:sd;CWeather::Rain=R(3)?0:R(101)*.01f;dry1=R(8)==0;dry2=R(8)==0;col.numTriangles=R(7);for(auto&q:col.triangles)q={(uint16)R(8),(uint16)R(8),(uint16)R(8)};for(auto&q:col.v)q=rv();if(k<262144)d.siren=true,d.m=k&1?models[R(2)]:models[4+R(2)];uint32 r0=sd;
 a.clear();lg=&a;rs=r0;run<Old::CAutomobile>(d);b.clear();lg=&b;rs=r0;run<New::CAutomobile>(d);if(a!=b){printf("differs at car %d, model %d, time %u\n",k,d.m,now);return 1;}}printf("same: %d cars\n",n);}
