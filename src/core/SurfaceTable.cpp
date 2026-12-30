#include "common.h"

#include "main.h"
#include "FileMgr.h"
#include "Weather.h"
#include "Collision.h"
#include "SurfaceTable.h"
#include "SurfaceTableRead.h"
#include "ValueTable.h"

float CSurfaceTable::ms_aAdhesiveLimitTable[NUMADHESIVEGROUPS][NUMADHESIVEGROUPS];

static bool
IsFieldSeparator(char c)
{
	return c == ' ' || c == '\t' || c == ',';
}

static void
ReadLimit(float &adhesiveLimit, char *&line)
{
	while(IsFieldSeparator(*line))
		line++;
	adhesiveLimit = 0.0f;
	if(*line != '-')
		sscanf(line, "%f", &adhesiveLimit);
}

void
CSurfaceTable::Initialise(Const char *filename)
{
	int lineno, fieldno;
	char *line;
	char surfname[256];
	float adhesiveLimit;

	CFileMgr::SetDir("");
	CFileMgr::LoadFile(filename, work_buff, sizeof(work_buff), "r");

	line = (char*)work_buff;
	for(lineno = 0; lineno < NUMADHESIVEGROUPS; lineno++){
		// skip white space and comments
		SkipToNextSurface(line);

		sscanf(line, "%s", surfname);
		// skip what we just read
		while(!IsFieldSeparator(*line))
			line++;

		for(fieldno = 0; fieldno <= lineno; fieldno++){
			// skip white space
			ReadLimit(adhesiveLimit, line);
			// skip what we just read
			SkipField(line);

			ms_aAdhesiveLimitTable[lineno][fieldno] = adhesiveLimit;
			ms_aAdhesiveLimitTable[fieldno][lineno] = adhesiveLimit;
		}
	}
}

static const ValueRow<uint8, int> AdhesionGroups[] = {
	{ SURFACE_DEFAULT, ADHESIVE_ROAD },
	{ SURFACE_TARMAC, ADHESIVE_ROAD },
	{ SURFACE_GRASS, ADHESIVE_LOOSE },
	{ SURFACE_GRAVEL, ADHESIVE_LOOSE },
	{ SURFACE_MUD_DRY, ADHESIVE_HARD },
	{ SURFACE_PAVEMENT, ADHESIVE_ROAD },
	{ SURFACE_CAR, ADHESIVE_HARD },
	{ SURFACE_GLASS, ADHESIVE_HARD },
	{ SURFACE_TRANSPARENT_CLOTH, ADHESIVE_HARD },
	{ SURFACE_GARAGE_DOOR, ADHESIVE_HARD },
	{ SURFACE_CAR_PANEL, ADHESIVE_HARD },
	{ SURFACE_THICK_METAL_PLATE, ADHESIVE_HARD },
	{ SURFACE_SCAFFOLD_POLE, ADHESIVE_HARD },
	{ SURFACE_LAMP_POST, ADHESIVE_HARD },
	{ SURFACE_FIRE_HYDRANT, ADHESIVE_HARD },
	{ SURFACE_GIRDER, ADHESIVE_HARD },
	{ SURFACE_METAL_CHAIN_FENCE, ADHESIVE_HARD },
	{ SURFACE_PED, ADHESIVE_RUBBER },
	{ SURFACE_SAND, ADHESIVE_LOOSE },
	{ SURFACE_WATER, ADHESIVE_WET },
	{ SURFACE_WOOD_CRATES, ADHESIVE_ROAD },
	{ SURFACE_WOOD_BENCH, ADHESIVE_ROAD },
	{ SURFACE_WOOD_SOLID, ADHESIVE_ROAD },
	{ SURFACE_RUBBER, ADHESIVE_RUBBER },
	{ SURFACE_PLASTIC, ADHESIVE_HARD },
	{ SURFACE_HEDGE, ADHESIVE_LOOSE },
	{ SURFACE_STEEP_CLIFF, ADHESIVE_LOOSE },
	{ SURFACE_CONTAINER, ADHESIVE_HARD },
	{ SURFACE_NEWS_VENDOR, ADHESIVE_HARD },
	{ SURFACE_WHEELBASE, ADHESIVE_RUBBER },
	{ SURFACE_CARDBOARDBOX, ADHESIVE_LOOSE },
	{ SURFACE_TRANSPARENT_STONE, ADHESIVE_HARD },
	{ SURFACE_METAL_GATE, ADHESIVE_HARD },
};

int
CSurfaceTable::GetAdhesionGroup(uint8 surfaceType)
{
	return FindValue<uint8, int>(AdhesionGroups, surfaceType, ADHESIVE_ROAD);
}

float
CSurfaceTable::GetAdhesiveLimit(CColPoint &colpoint)
{
	return ms_aAdhesiveLimitTable[GetAdhesionGroup(colpoint.surfaceB)][GetAdhesionGroup(colpoint.surfaceA)];
}
