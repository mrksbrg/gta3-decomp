// The old and the new LoadSettings of the controls side by side, with made-up files of every length
// settings: BIND_VEHICLE_FIREWEAPON
// not compared under: GTA_PC_CONTROLS, without it the file holds none of these functions
// drawn: src/core/ControllerSettingsFile.cpp 3b0d2fe18 46e9061d9
// missed: ControllerSettingsFile.cpp:260 `false` -> `true` ReadBinds(file, false);, without the setting nobody reads the parameter
// missed: CControllerConfigManager::LoadSettings: `true` for `false` in `ReadBinds(file, false);`, without the setting nobody reads the parameter
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#define GTA_PC_CONTROLS
typedef int32_t int32; typedef uint32_t uint32;
enum{MAX_CONTROLLERTYPES=4,VEHICLE_FIREWEAPON=3,MAX_CONTROLLERACTIONS=52,KEYBOARD=0,OPTIONAL_EXTRA=1,rsPADINS=1045,rsLCTRL=1071};
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);}
std::vector<char> file; size_t at; const char TopLineEmptyFile[]="THIS FILE IS NOT VALID YET";
struct CFileMgr{static size_t Read(int32 f,char*b,size_t n){L(1);L(f);L(n);size_t m=at<file.size()?file.size()-at:0;if(m>n)m=n;if(m)memcpy(b,&file[at],m);at+=m;return m;}static void Write(int32,char*,size_t){}static void Seek(int32 f,int32 o,int32 w){L(2);L(f);L(o);L(w);at=o;}};
namespace Old {
class CControllerConfigManager{public:struct tControllerConfigBind{int32 m_Key,m_ContSetOrder;};tControllerConfigBind m_aSettings[MAX_CONTROLLERACTIONS][MAX_CONTROLLERTYPES];bool m_bMouseAssociated;
 void SaveSettings(int32);void LoadSettings(int32);void MakeControllerActionsBlank(){L(3);for(auto&r:m_aSettings)for(auto&s:r)s={0,0};}void SetControllerKeyAssociatedWithAction(int a,int k,int t){L(4);L(a);L(k);L(t);m_aSettings[a][t]={k,1};}void SetMouseButtonAssociatedWithAction(int a,int k){L(5);L(a);L(k);m_aSettings[a][2]={k,2};}}; CControllerConfigManager ControlsManager;
#define WITHDINPUT

#ifdef GTA_PC_CONTROLS
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static void
CheckForOldSettingsFile(int32 file, bool &skipVehicleFireWeapon)
{
	// HACK!
	// All of this is hacky as fuck.
	// We are checking the file size to read the .set file correctly.
	// But because .set file is opened in text mode we have to read
	// the WHOLE file to get the size we should be working with.
	// Joy, ain't it?
	char tempBuf[0x1000];
	size_t fileSize = 0, blockSize;
	do
	{
		blockSize = CFileMgr::Read(file, tempBuf, sizeof(tempBuf));
		fileSize += blockSize;
	} while (blockSize == sizeof(tempBuf));

	CFileMgr::Seek(file, 0, 0);

	if (fileSize == 0x671)
		skipVehicleFireWeapon = true;
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static void
SetDefaultVehicleFireWeapon(CControllerConfigManager *self)
{
	self->SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON, rsPADINS, KEYBOARD);
	self->SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON, rsLCTRL, OPTIONAL_EXTRA);
	if (self->m_bMouseAssociated)
		self->SetMouseButtonAssociatedWithAction(VEHICLE_FIREWEAPON, 1);
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static bool
IsSkippedAction(bool skipVehicleFireWeapon, int32 action)
{
	return skipVehicleFireWeapon && action == VEHICLE_FIREWEAPON;
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static void
SetVehicleFireWeaponIfSkipped(CControllerConfigManager *manager, bool skipVehicleFireWeapon)
{
	if (skipVehicleFireWeapon) {
		SetDefaultVehicleFireWeapon(manager);
	}
}
#endif

void CControllerConfigManager::LoadSettings(int32 file)
{
	bool bValid = true;

#ifdef BIND_VEHICLE_FIREWEAPON
	bool skipVehicleFireWeapon = false;
#endif

	if (file)
	{
		char buff[29];
		CFileMgr::Read(file, buff, sizeof(buff));

		if (!strncmp(buff, TopLineEmptyFile, sizeof(TopLineEmptyFile)-1))
			bValid = false;
		else {
			CFileMgr::Seek(file, 0, 0);
			
#ifdef BIND_VEHICLE_FIREWEAPON
			CheckForOldSettingsFile(file, skipVehicleFireWeapon);
#endif
		}
	}

	if (!bValid)
		return;

	ControlsManager.MakeControllerActionsBlank();

#ifdef BIND_VEHICLE_FIREWEAPON
	// Set the default settings of VEHICLE_FIREWEAPON
	SetVehicleFireWeaponIfSkipped(this, skipVehicleFireWeapon);
#endif

	for (int32 i = 0; i < MAX_CONTROLLERTYPES; i++)
	{
		for (int32 j = 0; j < MAX_CONTROLLERACTIONS; j++)
		{
#ifdef BIND_VEHICLE_FIREWEAPON
			// Skip file read
			if (IsSkippedAction(skipVehicleFireWeapon, j))
				continue;
#endif
			CFileMgr::Read(file, (char *)&ControlsManager.m_aSettings[j][i], sizeof(tControllerConfigBind));
		}
	}
}
#endif
}
namespace New {
class CControllerConfigManager{public:struct tControllerConfigBind{int32 m_Key,m_ContSetOrder;};tControllerConfigBind m_aSettings[MAX_CONTROLLERACTIONS][MAX_CONTROLLERTYPES];bool m_bMouseAssociated;
 void SaveSettings(int32);void LoadSettings(int32);void MakeControllerActionsBlank(){L(3);for(auto&r:m_aSettings)for(auto&s:r)s={0,0};}void SetControllerKeyAssociatedWithAction(int a,int k,int t){L(4);L(a);L(k);L(t);m_aSettings[a][t]={k,1};}void SetMouseButtonAssociatedWithAction(int a,int k){L(5);L(a);L(k);m_aSettings[a][2]={k,2};}}; CControllerConfigManager ControlsManager;
// NEW CODE: above stand the stand-ins, below the words of the draft
#define WITHDINPUT

#ifdef GTA_PC_CONTROLS
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static void
CheckForOldSettingsFile(int32 file, bool &skipVehicleFireWeapon)
{
	// HACK!
	// All of this is hacky as fuck.
	// We are checking the file size to read the .set file correctly.
	// But because .set file is opened in text mode we have to read
	// the WHOLE file to get the size we should be working with.
	// Joy, ain't it?
	char tempBuf[0x1000];
	size_t fileSize = 0, blockSize;
	do
	{
		blockSize = CFileMgr::Read(file, tempBuf, sizeof(tempBuf));
		fileSize += blockSize;
	} while (blockSize == sizeof(tempBuf));

	CFileMgr::Seek(file, 0, 0);

	if (fileSize == 0x671)
		skipVehicleFireWeapon = true;
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static void
SetDefaultVehicleFireWeapon(CControllerConfigManager *self)
{
	self->SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON, rsPADINS, KEYBOARD);
	self->SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON, rsLCTRL, OPTIONAL_EXTRA);
	if (self->m_bMouseAssociated)
		self->SetMouseButtonAssociatedWithAction(VEHICLE_FIREWEAPON, 1);
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static bool
IsSkippedAction(bool skipVehicleFireWeapon, int32 action)
{
	return skipVehicleFireWeapon && action == VEHICLE_FIREWEAPON;
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
#ifdef BIND_VEHICLE_FIREWEAPON
static void
SetVehicleFireWeaponIfSkipped(CControllerConfigManager *manager, bool skipVehicleFireWeapon)
{
	if (skipVehicleFireWeapon) {
		SetDefaultVehicleFireWeapon(manager);
	}
}
#endif

static void
ReadBinds(int32 file, bool skipVehicleFireWeapon)
{
	for (int32 i = 0; i < MAX_CONTROLLERTYPES; i++)
	{
		for (int32 j = 0; j < MAX_CONTROLLERACTIONS; j++)
		{
#ifdef BIND_VEHICLE_FIREWEAPON
			// Skip file read
			if (IsSkippedAction(skipVehicleFireWeapon, j))
				continue;
#endif
			CFileMgr::Read(file, (char *)&ControlsManager.m_aSettings[j][i], sizeof(CControllerConfigManager::tControllerConfigBind));
		}
	}
}

void CControllerConfigManager::LoadSettings(int32 file)
{
	bool bValid = true;

#ifdef BIND_VEHICLE_FIREWEAPON
	bool skipVehicleFireWeapon = false;
#endif

	if (file)
	{
		char buff[29];
		CFileMgr::Read(file, buff, sizeof(buff));

		if (!strncmp(buff, TopLineEmptyFile, sizeof(TopLineEmptyFile)-1))
			bValid = false;
		else {
			CFileMgr::Seek(file, 0, 0);
			
#ifdef BIND_VEHICLE_FIREWEAPON
			CheckForOldSettingsFile(file, skipVehicleFireWeapon);
#endif
		}
	}

	if (!bValid)
		return;

	ControlsManager.MakeControllerActionsBlank();

#ifdef BIND_VEHICLE_FIREWEAPON
	// Set the default settings of VEHICLE_FIREWEAPON
	SetVehicleFireWeaponIfSkipped(this, skipVehicleFireWeapon);
#endif

#ifdef BIND_VEHICLE_FIREWEAPON
	ReadBinds(file, skipVehicleFireWeapon);
#else
	ReadBinds(file, false);
#endif
}
#endif
}
// END OF NEW
int main(){const int n=60000;std::vector<uint32>a,b;
 for(int k=0;k<n;k++){file.resize(R(3)==0?0x671:R(3)==0?0x691:R(9)==0?0x1000:R(6000));for(char&c:file)c=(char)R(256);if(R(5)==0&&file.size()>40){strcpy(&file[0],TopLineEmptyFile);if(R(3)==0)file[sizeof TopLineEmptyFile-2]=0;}int32 f=R(12)?1+R(5):0;bool m=R(2);for(int i=0;i<(int)sizeof Old::ControlsManager.m_aSettings;i++)((char*)Old::ControlsManager.m_aSettings)[i]=((char*)New::ControlsManager.m_aSettings)[i]=(char)k;
  Old::ControlsManager.m_bMouseAssociated=New::ControlsManager.m_bMouseAssociated=m;a.clear();b.clear();lg=&a;at=0;Old::ControlsManager.LoadSettings(f);L(at);lg=&b;at=0;New::ControlsManager.LoadSettings(f);L(at);
  if(a!=b||memcmp(Old::ControlsManager.m_aSettings,New::ControlsManager.m_aSettings,sizeof Old::ControlsManager.m_aSettings)){printf("differs at file %d\n",k);return 1;}}
 printf("same: %d files\n",n);}
