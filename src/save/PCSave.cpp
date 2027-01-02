#define WITHWINDOWS
#include "common.h"
#include "crossplatform.h"

#include "FileMgr.h"
#include "Font.h"
#ifdef MORE_LANGUAGES
#include "Game.h"
#endif
#include "GenericGameStorage.h"
#include "Messages.h"
#include "PCSave.h"
#include "Text.h"

const char* _psGetUserFilesFolder();

C_PcSave PcSaveHelper;

void
C_PcSave::SetSaveDirectory(const char *path)
{
	sprintf(DefaultPCSaveFileName, "%s\\%s", path, "GTA3sf");
}

bool
C_PcSave::DeleteSlot(int32 slot)
{
#ifdef FIX_BUGS
	char FileName[MAX_PATH];
#else
	char FileName[200];
#endif

	PcSaveHelper.nErrorCode = SAVESTATUS_SUCCESSFUL;
	sprintf(FileName, "%s%i.b", DefaultPCSaveFileName, slot + 1);
	DeleteFile(FileName);
	SlotSaveDate[slot][0] = '\0';
	return true;
}

bool
C_PcSave::SaveSlot(int32 slot)
{
	MakeValidSaveName(slot);
	PcSaveHelper.nErrorCode = SAVESTATUS_SUCCESSFUL;
	_psGetUserFilesFolder();
	int file = CFileMgr::OpenFile(ValidSaveName, "wb");
	if (file != 0) {
#ifdef MISSION_REPLAY
		if (!IsQuickSave)
#endif
			DoGameSpecificStuffBeforeSave();
		if (!GenericSave(file))
			return false;
		if (!!CFileMgr::CloseFile(file))
			nErrorCode = SAVESTATUS_ERR_SAVE_CLOSE;
		return true;

		return false;
	}
	PcSaveHelper.nErrorCode = SAVESTATUS_ERR_SAVE_CREATE;
	return false;
}

bool
C_PcSave::PcClassSaveRoutine(int32 file, uint8 *data, uint32 size)
{
	CFileMgr::Write(file, (const char*)&size, sizeof(size));
	if (CFileMgr::GetErrorReadWrite(file)) {
		nErrorCode = SAVESTATUS_ERR_SAVE_WRITE;
		strncpy(SaveFileNameJustSaved, ValidSaveName, sizeof(ValidSaveName) - 1);
		return false;
	}

	CFileMgr::Write(file, (const char*)data, align4bytes(size));
	CheckSum += (uint8) size;
	CheckSum += (uint8) (size >> 8);
	CheckSum += (uint8) (size >> 16);
	CheckSum += (uint8) (size >> 24);
	for (int i = 0; i < align4bytes(size); i++) {
		CheckSum += *data++;
	}
	if (CFileMgr::GetErrorReadWrite(file)) {
		nErrorCode = SAVESTATUS_ERR_SAVE_WRITE;
		strncpy(SaveFileNameJustSaved, ValidSaveName, sizeof(ValidSaveName) - 1);
		return false;
	}

	return true;
}

static void
ClearSlotInfo(void)
{
	for (int i = 0; i < SLOT_COUNT; i++) {
		Slots[i + 1] = SLOT_EMPTY;
		SlotFileName[i][0] = '\0';
		SlotSaveDate[i][0] = '\0';
	}
}

static void
WriteSaveDate(char *date, const SYSTEMTIME &st, const char *const &month)
{
#ifdef MORE_LANGUAGES
	if (CGame::japaneseGame)
		sprintf(date, "%02d %02d %04d %02d:%02d:%02d", st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute, st.wSecond);
	else
#endif // MORE_LANGUAGES
		sprintf(date, "%02d %s %04d %02d:%02d:%02d", st.wDay, UnicodeToAsciiForSaveLoad(TheText.Get(month)), st.wYear, st.wHour, st.wMinute, st.wSecond);
}

static void
FindMonthOfSecondHalf(const SYSTEMTIME &st, const char *&month)
{
	switch (st.wMonth)
	{
	case 7: month = "JUL"; break;
	case 8: month = "AUG"; break;
	case 9: month = "SEP"; break;
	case 10: month = "OCT"; break;
	case 11: month = "NOV"; break;
	case 12: month = "DEC"; break;
	default: assert(0);
	}
}

static void
SetSlotSaveDate(int i, const SYSTEMTIME &saveDateTime)
{
	SYSTEMTIME st;
	memcpy(&st, &saveDateTime, sizeof(SYSTEMTIME));
	const char *month;
	switch (st.wMonth)
	{
	case 1: month = "JAN"; break;
	case 2: month = "FEB"; break;
	case 3: month = "MAR"; break;
	case 4: month = "APR"; break;
	case 5: month = "MAY"; break;
	case 6: month = "JUN"; break;
	default: FindMonthOfSecondHalf(st, month); break;
	}
	char date[70];
	WriteSaveDate(date, st, month);
	AsciiToUnicode(date, SlotSaveDate[i]);
}

static void
MarkSlotCorrupted(int i)
{
	CMessages::InsertNumberInString(TheText.Get("FEC_SLC"), i + 1, -1, -1, -1, -1, -1, SlotFileName[i]);
	Slots[i + 1] = SLOT_CORRUPTED;
}

static void
ShowSaveDate(int i, char *savename, const SYSTEMTIME &saveDateTime)
{
	if (CheckDataNotCorrupt(i, savename)) {
#ifdef FIX_INCOMPATIBLE_SAVES
		if (!FixSave(i, GetSaveType(savename))) {
			MarkSlotCorrupted(i);
			return;
		}
#endif
		SetSlotSaveDate(i, saveDateTime);

	} else {
		MarkSlotCorrupted(i);
	}
}

void
C_PcSave::PopulateSlotInfo()
{
	ClearSlotInfo();
	for (int i = 0; i < SLOT_COUNT; i++) {
#ifdef FIX_BUGS
		char savename[MAX_PATH];
#else
		char savename[52];
#endif
		struct {
			int size;
			wchar FileName[24];
			SYSTEMTIME SaveDateTime;
		} header;
		sprintf(savename, "%s%i%s", DefaultPCSaveFileName, i + 1, ".b");
		int file = CFileMgr::OpenFile(savename, "rb");
		if (file != 0) {
			CFileMgr::Read(file, (char*)&header, sizeof(header));
			if (strncmp((char*)&header, TopLineEmptyFile, sizeof(TopLineEmptyFile)-1) != 0) {
				Slots[i + 1] = SLOT_OK;
				memcpy(SlotFileName[i], &header.FileName, sizeof(header.FileName));
				
				SlotFileName[i][24] = '\0';
			}
			CFileMgr::CloseFile(file);
		}
		if(!(Slots[i + 1] == SLOT_OK))
			continue;

		ShowSaveDate(i, savename, header.SaveDateTime);
	}
}
