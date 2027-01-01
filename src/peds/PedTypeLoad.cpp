#include "common.h"

#include "General.h"
#include "FileMgr.h"
#include "PedType.h"
#include "SaveBuf.h"

static bool
IsReturnOrComma(char c)
{
	return c == '\r' || c == ',';
}

static bool
IsBeforeLineEnd(char c)
{
	return c != '\n' && c != '\0';
}

static void
SkipWord(char *line, int &lp)
{
	while(line[lp] != ' ' && IsBeforeLineEnd(line[lp]))
		lp++;
	// skip white space
	while(line[lp] == ' ')
		lp++;
}

static bool
IsSeparator(char c)
{
	return IsReturnOrComma(c) || c == '\t';
}

// The text of a file, and how far it has been read
struct TextOfFile
{
	char *buf;
	ssize_t len;
	ssize_t bp;
};

static int
ReadLine(TextOfFile &text, char *line)
{
	int linelen;
	for(linelen = 0; text.buf[text.bp] != '\n' && text.bp < text.len; text.bp++){
		if(IsSeparator(text.buf[text.bp]))
			line[linelen++] = ' ';
		else
			line[linelen++] = text.buf[text.bp];
	}
	text.bp++;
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
	int lp, linelen;
	int type;
	uint32 flags;
	float f1, f2, f3, f4, f5;

	type = NUM_PEDTYPES;
	buf = new char[16 * 1024];

	CFileMgr::SetDir("DATA");
	TextOfFile text = { buf, CFileMgr::LoadFile("PED.DAT", (uint8*)buf, 16 * 1024, "r"), 0 };
	CFileMgr::SetDir("");

	while(text.bp < text.len){
		// read file line by line
		linelen = ReadLine(text, line);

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
