#include "common.h"

#include "General.h"
#include "FileMgr.h"
#include "PedType.h"
#include "SaveBuf.h"

static bool
IsReturnOrComma(char *buf, ssize_t bp)
{
	return buf[bp] == '\r' || buf[bp] == ',';
}

static bool
IsBeforeLineEnd(char *line, int lp)
{
	return line[lp] != '\n' && line[lp] != '\0';
}

static void
SkipWord(char *line, int &lp)
{
	while(line[lp] != ' ' && IsBeforeLineEnd(line, lp))
		lp++;
	// skip white space
	while(line[lp] == ' ')
		lp++;
}

static bool
IsSeparator(char *buf, ssize_t bp)
{
	return IsReturnOrComma(buf, bp) || buf[bp] == '\t';
}

static int
ReadLine(char *buf, ssize_t buflen, ssize_t &bp, char *line)
{
	int linelen;
	for(linelen = 0; buf[bp] != '\n' && bp < buflen; bp++){
		if(IsSeparator(buf, bp))
			line[linelen++] = ' ';
		else
			line[linelen++] = buf[bp];
	}
	bp++;
	line[linelen] = '\0';
	return linelen;
}

// The rest of a line, from the first flag on, and room for one word of it
struct RestOfLine
{
	char *line;
	char *word;
	int start;
	int len;
};

static void
AddPedFlags(const RestOfLine &rest, uint32 &flags)
{
	int lp = rest.start;
	while(sscanf(&rest.line[lp], "%s", rest.word) == 1 && lp <= rest.len){
		flags |= CPedType::FindPedFlag(rest.word);
		SkipWord(rest.line, lp);
	}
}

void
CPedType::LoadPedData(void)
{
	char *buf;
	char line[256];
	char word[32];
	ssize_t bp, buflen;
	int lp, linelen;
	int type;
	uint32 flags;
	float f1, f2, f3, f4, f5;

	type = NUM_PEDTYPES;
	buf = new char[16 * 1024];

	CFileMgr::SetDir("DATA");
	buflen = CFileMgr::LoadFile("PED.DAT", (uint8*)buf, 16 * 1024, "r");
	CFileMgr::SetDir("");

	for(bp = 0; bp < buflen; ){
		// read file line by line
		linelen = ReadLine(buf, buflen, bp, line);

		// skip white space
		for(lp = 0; line[lp] <= ' '; lp++);

		if(lp >= linelen ||		// FIX: game uses == here, but this is safer if we have empty lines
		   line[lp] == '#')
			continue;

		// Game uses just "line" here since sscanf already trims whitespace, but this is safer
		sscanf(&line[lp], "%s", word);

		if(strcmp(word, "Threat") == 0){
			flags = 0;
			lp += 7;
			AddPedFlags({ line, word, lp, linelen }, flags);
			ms_apPedType[type]->m_threats = flags;
		}else if(strcmp(word, "Avoid") == 0){
			flags = 0;
			lp += 6;
			AddPedFlags({ line, word, lp, linelen }, flags);
			ms_apPedType[type]->m_avoid = flags;
		}else{
			sscanf(line, "%s %f %f %f %f %f", word, &f1, &f2, &f3, &f4, &f5);
			type = FindPedType(word);
			ms_apPedType[type]->m_flag = FindPedFlag(word);
			// unknown values
			ms_apPedType[type]->unknown1 = f1 / 50.0f;
			ms_apPedType[type]->unknown2 = f2 / 50.0f;
			ms_apPedType[type]->unknown3 = f3 / 50.0f;
			ms_apPedType[type]->unknown4 = f4;
			ms_apPedType[type]->unknown5 = f5;

		}
	}

	delete[] buf;
}
