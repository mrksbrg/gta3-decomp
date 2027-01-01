#include "common.h"
#include "crossplatform.h"

#ifndef _WIN32
char *trim(char *s) {
    char *ptr;
    if (!s)
        return NULL;   // handle NULL string
    if (!*s)
        return s;      // handle empty string
    for (ptr = s + strlen(s) - 1; (ptr >= s) && isspace(*ptr); --ptr);
    ptr[1] = '\0';
    return s;
}
#endif

#ifndef _WIN32
static void
WarnIfTooLong(char const* path, size_t l, char* out, size_t rl)
{
    if (rl > l + 2) {
        printf("\n\ncasepath: Corrected path length is longer then original+2:\n\tOriginal: %s (%zu chars)\n\tCorrected: %s (%zu chars)\n\n", path, l, out, rl);
    }
}

// A name of the old path, and the new path it is added to
struct NameToAppend
{
    char* out;
    char* c;
};

static void
AppendRealName(const NameToAppend &name, size_t &rl, dirent* e)
{
    strcpy(name.out + rl, e->d_name);
    int reportedLen = (int)strlen(e->d_name);
    rl += reportedLen;
    assert(reportedLen == strlen(name.c) && "casepath: This is not good at all");
}

static void
AppendName(const NameToAppend &name, size_t &rl)
{
    strcpy(name.out + rl, name.c);
    rl += strlen(name.c);
}

static DIR*
OpenStartFolder(char* p, char* out, size_t &rl)
{
    DIR* d;
    if (p[0] == '/' || p[0] == '\\')
    {
        d = opendir("/");
    }
    else
    {
        d = opendir(".");
        out[0] = '.';
        out[1] = 0;
        rl = 1;
    }
    return d;
}

// The corrected path as far as it goes, its last folder, and whether the rest can be corrected
struct PathSoFar
{
    DIR* d;
    char* out;
    bool cantProceed;
};

static void
AddName(char* c, char const* path, size_t &rl, PathSoFar &soFar)
{
    soFar.out[rl] = '/';
    rl += 1;
    soFar.out[rl] = 0;

    if (soFar.cantProceed)
    {
        AppendName({ soFar.out, c }, rl);
        return;
    }

    struct dirent* e;
    while (e = readdir(soFar.d))
    {
        if (strcasecmp(c, e->d_name) != 0)
            continue;

        AppendRealName({ soFar.out, c }, rl, e);

        closedir(soFar.d);
        soFar.d = opendir(soFar.out);

        // Either it wasn't a folder, or permission error, I/O error etc.
        if (!soFar.d) {
            soFar.cantProceed = true;
        }

        break;
    }

    if (!e)
    {
        printf("casepath couldn't find dir/file \"%s\", full path was %s\n", c, path);
        // No match, add original name and continue converting further slashes.
        AppendName({ soFar.out, c }, rl);
        soFar.cantProceed = true;
    }
}

static void
AddTrailingSlash(bool mayBeTrailingSlash, size_t &rl, const PathSoFar &soFar)
{
    if (mayBeTrailingSlash) {
        soFar.out[rl] = '/';  rl += 1;
        soFar.out[rl] = '\0';
    }
}

static void
CloseFolder(DIR* d)
{
    if (d) closedir(d);
}

// Case-insensitivity on linux (from https://github.com/OneSadCookie/fcaseopen)
// Returned string should freed manually (if exists)
char* casepath(char const* path, bool checkPathFirst)
{
    if (checkPathFirst && access(path, F_OK) != -1) {
        // File path is correct
        return nil;
    }

    size_t l = strlen(path);
    char* p = (char*)alloca(l + 1);
    char* out = (char*)malloc(l + 3); // for extra ./
    strcpy(p, path);

    // my addon: linux doesn't handle filenames with spaces at the end nicely
    p = trim(p);

    size_t rl = 0;

    DIR* d;
    char* c;

    #if defined(__SWITCH__) || defined(PSP2)
    if( (c = strstr(p, ":/")) != NULL) // scheme used by some environments, eg. switch, vita
    {
        size_t deviceNameOffset = c - p + 3;
        char* deviceNamePath = (char*)alloca(deviceNameOffset + 1);
        strlcpy(deviceNamePath, p, deviceNameOffset);
        deviceNamePath[deviceNameOffset] = 0;
        d = opendir(deviceNamePath);
        p = c + 1;
    }
    else
    #endif
    d = OpenStartFolder(p, out, rl);

    PathSoFar soFar = { d, out, false }; // just convert slashes in what's left in string, don't correct case of letters(because we can't)
    bool mayBeTrailingSlash = false;

    while (c = strsep(&p, "/\\"))
    {
        // May be trailing slash(allow), slash at the start(avoid), or multiple slashes(avoid)
        if (*c == '\0')
        {
            mayBeTrailingSlash = true;
            continue;
        } else {
            mayBeTrailingSlash = false;
        }

        AddName(c, path, rl, soFar);
    }

    CloseFolder(soFar.d);
    AddTrailingSlash(mayBeTrailingSlash, rl, soFar);

    WarnIfTooLong(path, l, soFar.out, rl);
    return soFar.out;
}
#endif

