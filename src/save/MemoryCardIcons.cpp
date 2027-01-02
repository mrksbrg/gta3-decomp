#define WITHWINDOWS
#include "common.h"
#ifdef PS2_MENU
#include "crossplatform.h"
#include "MemoryCard.h"
#include "main.h"
#include "DMAudio.h"
#include "AudioScriptObject.h"
#include "Camera.h"
#include "CarGen.h"
#include "Cranes.h"
#include "Clock.h"
#include "MBlur.h"
#include "Date.h"
#include "Font.h"
#include "FileMgr.h"
#include "Game.h"
#include "GameLogic.h"
#include "Gangs.h"
#include "Garages.h"
#include "GenericGameStorage.h"
#include "Pad.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "PathFind.h"
#include "PCSave.h"
#include "Phones.h"
#include "Pickups.h"
#include "PlayerPed.h"
#include "ProjectileInfo.h"
#include "Pools.h"
#include "Radar.h"
#include "Restart.h"
#include "Script.h"
#include "Stats.h"
#include "Streaming.h"
#include "Sprite2d.h"
#include "Timer.h"
#include "TimeStep.h"
#include "Weather.h"
#include "World.h"
#include "Zones.h"
#include "Frontend_PS2.h"

extern char icon_one[16];
extern char icon_two[16];
extern char icon_three[16];
extern char HostFileLocationOfIcons[64];

#if defined(PS2)
static void
SetTitle(sceMcIconSys &icon, const char *title)
{
	unsigned short *titleName = (unsigned short *)icon.TitleName;
	
	uint32 titlec = 0;
	while ( titlec < strlen(title) )
	{
		unsigned short sjis = Ascii2Sjis(title[titlec]);
		titleName[titlec] = (sjis << 8) | (sjis >> 8);
		titlec++;
	}
	
	titleName[titlec] = L'\0';
}
#endif

int32
CMemoryCard::CreateIconFiles(int32 cardID, char *icon_one, char *icon_two, char *icon_three)
{
#if defined(PS2)
	sceMcIconSys icon;
	static sceVu0IVECTOR bgcolor[4] = {
		{ 0x80,    0,    0, 0 },
		{    0, 0x80,    0, 0 },
		{    0,    0, 0x80, 0 },
		{ 0x80, 0x80, 0x80, 0 },
	};
	static sceVu0FVECTOR lightdir[3] = {
		{ 0.5, 0.5, 0.5, 0.0 },
		{ 0.0,-0.4,-0.1, 0.0 },
		{-0.5,-0.5, 0.5, 0.0 },
	};
	static sceVu0FVECTOR lightcol[3] = {
		{ 0.48, 0.48, 0.03, 0.00 },
		{ 0.50, 0.33, 0.20, 0.00 },
		{ 0.14, 0.14, 0.38, 0.00 },
	};
	static sceVu0FVECTOR ambient = { 0.50, 0.50, 0.50, 0.00 };
	char head[8]  = "PS2D";
	char title[8] = "GTA3";
	
	memset(&icon, 0, sizeof(icon));
	
	memcpy(icon.BgColor,    bgcolor,  sizeof(bgcolor));
	memcpy(icon.LightDir,   lightdir, sizeof(lightdir));
	memcpy(icon.LightColor, lightcol, sizeof(lightcol));
	memcpy(icon.Ambient,    ambient,  sizeof(ambient));
	
	icon.OffsLF = 24;
	icon.TransRate = 0x60;
	
	SetTitle(icon, title);

	char icon1[80];
	char icon2[80];
	char icon3[80];
	
	strncpy(icon1, icon_one,   sizeof(icon1) - 1);
	strncpy(icon2, icon_two,   sizeof(icon2) - 1);
	strncpy(icon3, icon_three, sizeof(icon3) - 1);
	
	strncpy((char *)icon.FnameView, icon1, sizeof(icon.FnameView) - 1);
	strncpy((char *)icon.FnameCopy, icon2, sizeof(icon.FnameCopy) - 1);
	strncpy((char *)icon.FnameDel,  icon3, sizeof(icon.FnameDel) - 1);
	strncpy((char *)icon.Head, head, sizeof(icon.Head));
	
	int32 iconFile = CreateMemCardFileReadWrite(Cards[cardID].port, "icon.sys");
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	WritetoMemCard(iconFile, &icon, sizeof(icon));
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	CloseMemCardFile(iconFile);
	
	if ( nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	if ( LoadIconFiles(Cards[cardID].port, icon_one, icon_two, icon_three) == RES_SUCCESS )
	{
		printf("All Icon files Created and loaded. \n");
		return RES_SUCCESS;
	}
	
	printf("Could not load all the icon files \n");
	
	return RES_FAILED;
#else
	return RES_SUCCESS;
#endif
}

#if defined(PS2)
static void
ReadIcon(char *path, uint8 *data, uint32 size)
{
	int32 file = CFileMgr::OpenFile(path);
	CFileMgr::Read(file, (char *)data, size);
	CFileMgr::CloseFile(file);
}
#endif

#if defined(PS2)
// Frees the data if the last call to the card went wrong, and says whether it did
static bool
StopOnError(CMemoryCard *card, uint8 *data)
{
	if ( card->nError != CMemoryCard::NO_ERR_SUCCESS )
	{
		delete [] data;
		return true;
	}
	
	return false;
}
#endif

#if defined(PS2)
// Closes the file of an icon. True if that or the write before it went wrong; the data is freed then
static bool
FailsToCloseIcon(CMemoryCard *card, int32 file, uint8 *data)
{
	if ( StopOnError(card, data) )
		return true;
	
	card->CloseMemCardFile(file);
	
	if ( StopOnError(card, data) )
		return true;
	
	return false;
}
#endif

int32
CMemoryCard::LoadIconFiles(int32 cardID, char *icon_one, char *icon_two, char *icon_three)
{
#if defined(PS2)
	const uint32 size = 50968;
	uint8 *data = new uint8[size];
	
	char icon1_path[80];
	char icon2_path[80];
	char icon3_path[80];
	char icon1[32];
	char icon2[32];
	char icon3[32];
	
	strncpy(icon1, icon_one, sizeof(icon1) - 1);
	strncpy(icon2, icon_two, sizeof(icon2) - 1);
	strncpy(icon3, icon_three, sizeof(icon3) - 1);
	
	int hostlen = strlen(HostFileLocationOfIcons);

	strncpy(icon1_path, HostFileLocationOfIcons, sizeof(icon1_path) - 1);
	strncpy(icon2_path, HostFileLocationOfIcons, sizeof(icon2_path) - 1);
	strncpy(icon3_path, HostFileLocationOfIcons, sizeof(icon3_path) - 1);
	
	strncpy(icon1_path+hostlen, icon_one,   sizeof(icon1_path) - 1 - hostlen);
	strncpy(icon2_path+hostlen, icon_two,   sizeof(icon2_path) - 1 - hostlen);
	strncpy(icon3_path+hostlen, icon_three, sizeof(icon3_path) - 1 - hostlen);
	
	// ico1 copy
	ReadIcon(icon1_path, data, size);
	
	int32 ico1mc = CreateMemCardFileReadWrite(Cards[cardID].port, icon1);
	
	if ( StopOnError(this, data) )
		return RES_FAILED;
	
	WritetoMemCard(ico1mc, data, size);
	
	if ( FailsToCloseIcon(this, ico1mc, data) )
		return RES_FAILED;
	
	// ico2 copy
	ReadIcon(icon2_path, data, size);
	
	int32 ico2mc = CreateMemCardFileReadWrite(Cards[cardID].port, icon2);
	
	if ( StopOnError(this, data) )
		return RES_FAILED;
	
	WritetoMemCard(ico2mc, data, size);
	
	if ( FailsToCloseIcon(this, ico2mc, data) )
		return RES_FAILED;
	
	// ico3 copy
	ReadIcon(icon3_path, data, size);
	
	int32 ico3mc = CreateMemCardFileReadWrite(Cards[cardID].port, icon3);
	
	if ( StopOnError(this, data) )
		return RES_FAILED;
	
	WritetoMemCard(ico3mc, data, size);
	
	if ( FailsToCloseIcon(this, ico3mc, data) )
		return RES_FAILED;
	
	delete [] data;
	
	return RES_SUCCESS;
#else
	return RES_SUCCESS;
#endif
}

#endif
