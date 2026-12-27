#include "common.h"

#include "main.h"
#include "FileMgr.h"
#include "Weather.h"
#include "Collision.h"
#include "SurfaceTable.h"
#include "SurfaceTableRead.h"

static void
SkipToEndOfLine(char *&line)
{
	while(*line != '\n' && *line != '\r')
		line++;
}

void
SkipToNextSurface(char *&line)
{
	while(*line == ' ' || *line == '\t' || *line == '\n' || *line == '\r' || *line == ';'){
		if(*line == ';'){
			SkipToEndOfLine(line);
		}else
			line++;
	}
}

static bool
IsAtSeparator(const char *line)
{
	return *line == ' ' || *line == '\t' || *line == ',' || *line == '\n';
}

void
SkipField(char *&line)
{
	while(!IsAtSeparator(line))
		line++;
}
