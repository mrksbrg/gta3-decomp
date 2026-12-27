#include "common.h"

#include "main.h"
#include "FileMgr.h"
#include "Weather.h"
#include "Collision.h"
#include "SurfaceTable.h"
#include "SurfaceTableRead.h"

void
SkipToNextSurface(char *&line)
{
	while(*line == ' ' || *line == '\t' || *line == '\n' || *line == '\r' || *line == ';'){
		if(*line == ';'){
			while(*line != '\n' && *line != '\r')
				line++;
		}else
			line++;
	}
}

void
SkipField(char *&line)
{
	while(!(*line == ' ' || *line == '\t' || *line == ',' || *line == '\n'))
		line++;
}
