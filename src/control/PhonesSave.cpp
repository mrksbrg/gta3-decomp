#include "common.h"
#include "Phones.h"
#include "Pools.h"
#include "SaveBuf.h"

#ifdef COMPATIBLE_SAVES
#define PHONEINFO_SAVE_SIZE 0xA30
#else
#define PHONEINFO_SAVE_SIZE sizeof(CPhoneInfo)
#endif

#ifdef COMPATIBLE_SAVES
static inline void
LoadPhone(CPhone &phone, uint8 *&buf)
{
	ReadSaveBuf(&phone.m_vecPos, buf);
	SkipSaveBuf(buf, 6 * 4);
	ReadSaveBuf<uint32>(&phone.m_repeatedMessagePickupStart, buf);
	uint32 tmp;
	ReadSaveBuf(&tmp, buf);
	phone.m_pEntity = (CEntity*)(uintptr)tmp;
	ReadSaveBuf<PhoneState>(&phone.m_nState, buf);
	ReadSaveBuf<bool>(&phone.m_visibleToCam, buf);
	SkipSaveBuf(buf, 3);
}
#endif

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
static void
TakeOverPhone(CPhone &phone, const CPhone &phoneToLoad)
{
	phone = phoneToLoad;
	// It's saved as building pool index in save file, convert it to true entity
	if (phone.m_pEntity) {
		phone.m_pEntity = CPools::GetBuildingPool()->GetSlot((uintptr)phone.m_pEntity - 1);
	}
}
#endif

#ifndef PEDS_REPORT_CRIMES_ON_PHONE
static void
LoadEveryPhone(CPhone *phones, uint8 *&buf)
{
	for (int i = 0; i < NUMPHONES; i++) {
#ifdef COMPATIBLE_SAVES
		LoadPhone(phones[i], buf);
#else
		ReadSaveBuf(&phones[i], buf);
#endif
		// It's saved as building pool index in save file, convert it to true entity
		if (phones[i].m_pEntity) {
			phones[i].m_pEntity = CPools::GetBuildingPool()->GetSlot((uintptr)phones[i].m_pEntity - 1);
		}
	}
}
#endif

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
static void
LoadScriptPhone(CPhoneInfo *phoneInfo, const CPhone &phoneToLoad, int i, bool &ignoreOtherPhones)
{
	if (i >= phoneInfo->m_nMax) {
		assert(0 && "Number of phones used by script exceeds the NUMPHONES or the stored phones in save file. Ignoring some phones");
		ignoreOtherPhones = true;
		return;
	}
	phoneInfo->SwapPhone(phoneToLoad.m_vecPos.x, phoneToLoad.m_vecPos.y, i);

	TakeOverPhone(phoneInfo->m_aPhones[i], phoneToLoad);
}
#endif

void
CPhoneInfo::Load(uint8 *buf, uint32 size)
{
INITSAVEBUF
	int32 max, scriptPhonesMax;
	ReadSaveBuf(&max, buf);
	ReadSaveBuf(&scriptPhonesMax, buf);

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	m_nMax = Min(NUMPHONES, max);
	m_nScriptPhonesMax = 0;

	bool ignoreOtherPhones = false;

	// We can do it without touching saves. We'll only load script phones, others are already loaded in Initialise
	for (int i = 0; i < 50; i++) {
		CPhone phoneToLoad;
#ifdef COMPATIBLE_SAVES
		phoneToLoad.m_apMessages[0]=phoneToLoad.m_apMessages[1]=phoneToLoad.m_apMessages[2]=phoneToLoad.m_apMessages[3]=phoneToLoad.m_apMessages[4]=phoneToLoad.m_apMessages[5] = nil;
		LoadPhone(phoneToLoad, buf);
#else
		ReadSaveBuf(&phoneToLoad, buf);
#endif

		if (ignoreOtherPhones)
			continue;

		if (i < scriptPhonesMax) {
			LoadScriptPhone(this, phoneToLoad, i, ignoreOtherPhones);
		} else 
			ignoreOtherPhones = true;
	}
#else
	m_nMax = max;
	m_nScriptPhonesMax = scriptPhonesMax;

	LoadEveryPhone(m_aPhones, buf);
#endif
VALIDATESAVEBUF(size)
}

void
CPhoneInfo::Save(uint8 *buf, uint32 *size)
{
	*size = PHONEINFO_SAVE_SIZE;
INITSAVEBUF
	WriteSaveBuf(buf, m_nMax);
	WriteSaveBuf(buf, m_nScriptPhonesMax);
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	for (int phoneId = 0; phoneId < 50; phoneId++) { // We can do it without touching saves
#else
	for (int phoneId = 0; phoneId < NUMPHONES; phoneId++) {
#endif
#ifdef COMPATIBLE_SAVES
		WriteSaveBuf(buf, m_aPhones[phoneId].m_vecPos);
		ZeroSaveBuf(buf, 6 * 4);
		WriteSaveBuf(buf, m_aPhones[phoneId].m_repeatedMessagePickupStart);
		// Convert entity pointer to building pool index while saving
		int32 tmp = m_aPhones[phoneId].m_pEntity ? CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert((CBuilding*)m_aPhones[phoneId].m_pEntity) + 1 : 0;
		WriteSaveBuf(buf, tmp);
		WriteSaveBuf(buf, m_aPhones[phoneId].m_nState);
		WriteSaveBuf(buf, m_aPhones[phoneId].m_visibleToCam);
		ZeroSaveBuf(buf, 3);
#else
		CPhone* phone = WriteSaveBuf(buf, m_aPhones[phoneId]);

		// Convert entity pointer to building pool index while saving
		if (phone->m_pEntity) {
			phone->m_pEntity = (CEntity*) (CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert((CBuilding*)phone->m_pEntity) + 1);
		}
#endif
	}
VALIDATESAVEBUF(*size)
}
