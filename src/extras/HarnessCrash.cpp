#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// ---------------------------------------------------------------------------
// Crash report: an unattended run that crashes should say where, in
// harness_crash.txt (working directory) and at the end of the trace.
// ---------------------------------------------------------------------------

#ifdef _WIN32

static void
WriteStack(FILE *f)
{
	if(gOpNow)
		fprintf(f, "# in the opcode %d (%s)\n", gOpNowCommand, gOpNow);
	static bool symInit;
	HANDLE proc = GetCurrentProcess();
	if(!symInit){
		SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME);
		SymInitialize(proc, nil, TRUE);
		symInit = true;
	}
	void *frames[48];
	USHORT n = CaptureStackBackTrace(0, 48, frames, nil);
	char symBuf[sizeof(SYMBOL_INFO) + 256];
	SYMBOL_INFO *sym = (SYMBOL_INFO*)symBuf;
	for(USHORT i = 0; i < n; i++){
		DWORD64 addr = (DWORD64)frames[i];
		memset(symBuf, 0, sizeof(symBuf));
		sym->SizeOfStruct = sizeof(SYMBOL_INFO);
		sym->MaxNameLen = 255;
		DWORD64 disp = 0;
		DWORD lineDisp = 0;
		IMAGEHLP_LINE64 line;
		memset(&line, 0, sizeof(line));
		line.SizeOfStruct = sizeof(line);
		const char *name = SymFromAddr(proc, addr, &disp, sym) ? sym->Name : "?";
		if(SymGetLineFromAddr64(proc, addr, &lineDisp, &line))
			fprintf(f, "#   %s  %s:%lu\n", name, line.FileName, (unsigned long)line.LineNumber);
		else
			fprintf(f, "#   %s  0x%llx\n", name, (unsigned long long)addr);
	}
}

static void
WriteCrashReport(FILE *f, EXCEPTION_POINTERS *info)
{
	fprintf(f, "# crash: exception 0x%08lX at frame %d\n",
		(unsigned long)info->ExceptionRecord->ExceptionCode, gFrame);
	WriteStack(f);
}

LONG WINAPI
HarnessCrashFilter(EXCEPTION_POINTERS *info)
{
	FILE *f = fopen("harness_crash.txt", "w");
	if(f){
		WriteCrashReport(f, info);
		fclose(f);
	}
	if(gTrace){
		WriteCrashReport(gTrace, info);
		fclose(gTrace);
		gTrace = nil;
	}
	return EXCEPTION_EXECUTE_HANDLER; // terminate without the Windows error dialog
}

#endif

// Diagnostic hook: game code can call this to log where a suspicious value came from.
// A failed assertion opens a window and waits for a click; after Ignore the game goes on. In a run
// nobody may be there, and nobody's click may decide: it goes to the trace, and the run ends.

static int WINAPI
NoMessageBox(HWND, LPCSTR text, LPCSTR title, UINT)
{
	char line[600];
	int32 n = 0;
	for(const char *c = text ? text : ""; *c && n < (int32)sizeof(line) - 1; c++)
		line[n++] = *c == '\n' || *c == '\r' ? ' ' : *c;
	line[n] = '\0';
	FILE *f = fopen("harness_crash.txt", "w");
	FILE *files[] = { gTrace, f };
	for(int32 i = 0; i < 2; i++)
		if(files[i]){
			fprintf(files[i], "# crash: %s at frame %d: %s\n", title ? title : "a message", gFrame, line);
			WriteStack(files[i]);
			fclose(files[i]);
		}
	TerminateProcess(GetCurrentProcess(), 3);
	return 0;
}

void
HookMessageBox(void)
{
	DWORD old;
	if(VirtualProtect(&__imp_MessageBoxA, sizeof(void*), PAGE_READWRITE, &old)){
		__imp_MessageBoxA = (void*)NoMessageBox;
		VirtualProtect(&__imp_MessageBoxA, sizeof(void*), old, &old);
	}
}

} // namespace harness

void
CHarness::ReportStack(const char *why)
{
	FILE *f = fopen("harness_stack.txt", "a");
	if(f == nil)
		return;
	fprintf(f, "# frame %d: %s\n", gFrame, why);
#ifdef _WIN32
	WriteStack(f);
#endif
	fclose(f);
}

#endif
