#include "common.h"

#include "General.h"
#include "FileMgr.h"
#include "PedType.h"
#include "SaveBuf.h"

CPedType *CPedType::ms_apPedType[NUM_PEDTYPES];
CPedStats *CPedStats::ms_apPedStats[NUM_PEDSTATS];

void
CPedType::Initialise(void)
{
	int i;

	debug("Initialising CPedType...\n");
	for(i = 0; i < NUM_PEDTYPES; i++){
		ms_apPedType[i] = new CPedType;
		ms_apPedType[i]->m_flag = PED_FLAG_PLAYER1;
		ms_apPedType[i]->unknown1 = 0.0f;
		ms_apPedType[i]->unknown2 = 0.0f;
		// unknown3 not initialized
		ms_apPedType[i]->unknown4 = 0.0f;
		ms_apPedType[i]->unknown5 = 0.0f;
		ms_apPedType[i]->m_threats = 0;
		ms_apPedType[i]->m_avoid = 0;
	}
	debug("Loading ped data...\n");
	LoadPedData();
	debug("CPedType ready\n");
}

void
CPedType::Shutdown(void)
{
	int i;
	debug("Shutting down CPedType...\n");
	for(i = 0; i < NUM_PEDTYPES; i++)
		delete ms_apPedType[i];
	debug("CPedType shut down\n");
}

ePedType
CPedType::FindPedType(char *type)
{
	struct tPedTypeName
	{
		const char *name;
		ePedType type;
	};
	static const tPedTypeName aPedTypeNames[] = {
		{ "PLAYER1", PEDTYPE_PLAYER1 },
		{ "PLAYER2", PEDTYPE_PLAYER2 },
		{ "PLAYER3", PEDTYPE_PLAYER3 },
		{ "PLAYER4", PEDTYPE_PLAYER4 },
		{ "CIVMALE", PEDTYPE_CIVMALE },
		{ "CIVFEMALE", PEDTYPE_CIVFEMALE },
		{ "COP", PEDTYPE_COP },
		{ "GANG1", PEDTYPE_GANG1 },
		{ "GANG2", PEDTYPE_GANG2 },
		{ "GANG3", PEDTYPE_GANG3 },
		{ "GANG4", PEDTYPE_GANG4 },
		{ "GANG5", PEDTYPE_GANG5 },
		{ "GANG6", PEDTYPE_GANG6 },
		{ "GANG7", PEDTYPE_GANG7 },
		{ "GANG8", PEDTYPE_GANG8 },
		{ "GANG9", PEDTYPE_GANG9 },
		{ "EMERGENCY", PEDTYPE_EMERGENCY },
		{ "FIREMAN", PEDTYPE_FIREMAN },
		{ "CRIMINAL", PEDTYPE_CRIMINAL },
		{ "SPECIAL", PEDTYPE_SPECIAL },
		{ "PROSTITUTE", PEDTYPE_PROSTITUTE },
	};

	for(const tPedTypeName &pedType : aPedTypeNames)
		if(strcmp(type, pedType.name) == 0)
			return pedType.type;
	Error("Unknown ped type, Pedtype.cpp");
	return NUM_PEDTYPES;
}

void
CPedType::Save(uint8 *buf, uint32 *size)
{
	*size = sizeof(CPedType) * NUM_PEDTYPES + SAVE_HEADER_SIZE;
INITSAVEBUF
	WriteSaveHeader(buf, 'P','T','P','\0', *size - SAVE_HEADER_SIZE);
	for(int i = 0; i < NUM_PEDTYPES; i++)
		WriteSaveBuf(buf, *ms_apPedType[i]);
VALIDATESAVEBUF(*size)
}

void
CPedType::Load(uint8 *buf, uint32 size)
{
INITSAVEBUF
	// original: SkipSaveBuf(buf, SAVE_HEADER_SIZE);
	CheckSaveHeader(buf, 'P', 'T', 'P', '\0', size - SAVE_HEADER_SIZE);

	for(int i = 0; i < NUM_PEDTYPES; i++)
		ReadSaveBuf(ms_apPedType[i], buf);
VALIDATESAVEBUF(size)
}
