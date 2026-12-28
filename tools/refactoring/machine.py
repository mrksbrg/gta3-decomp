"""What differs between the campaign's working copies: lane, paths, build command, replay.

A lane is one working copy with one session in it. A computer may have several (git
worktrees). Settings go in build/refactoring-machine.json of that copy (git-ignored), e.g.
{"lane": "lap1", "game_dir": "D:/gta3", "jobs": 6, "parallel_games": 2}. Without one, the
lane is "win" or "mac".
"""

import atexit
import ctypes
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
WINDOWS = sys.platform == "win32"
MAC = sys.platform == "darwin"
PLATFORM = "win" if WINDOWS else "mac" if MAC else "linux"
CS_MCP_VERSION = "1.5.28"  # every score of the campaign comes from this version

_file = os.path.join(REPO, "build", "refactoring-machine.json")
_cfg = json.load(open(_file)) if os.path.exists(_file) else {}


def setting(name, default):
    return _cfg.get(name, default)


LANE = setting("lane", PLATFORM)
GAME_DIR = setting("game_dir", "F:/gta3" if WINDOWS else os.path.expanduser("~/gta3"))
STATE = setting("state_dir", os.path.join(GAME_DIR, "harness_refactoring").replace("\\", "/"))
GAMES = setting("parallel_games", 4)  # four at once is what the mutation runs used
JOBS = setting("jobs", max(2, (os.cpu_count() or 4) - 4))
CAN_REPLAY = setting("can_replay", WINDOWS)  # the harness compiles on Windows/D3D9/OpenAL only
# One computer, the desktop with the lane win, replays for all lanes. Elsewhere every step that
# needs a replay is committed as pending, also a sensitive one (gate.py pending, combine).
REPLAYS_HERE = CAN_REPLAY and setting("replays_here", LANE.startswith("win"))

MSBUILD = setting("msbuild", r"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild"
                             r"\Current\Bin\amd64\MSBuild.exe")
WIN_PLATFORM = "win-amd64-librw_d3d9-oal"
MAC_CONFIG = setting("mac_config", "release_macosx-arm64-librw_gl3_glfw-oal")
EXE = os.path.join("bin", WIN_PLATFORM, "Release", "re3.exe")


# Where our processes, and those they start, put temporary files: a drive with room, not the
# system's. "" leaves it to the system. Only the environment of these processes changes.
TEMP = setting("temp_dir", "E:/gta3-temp" if REPLAYS_HERE and os.path.isdir("E:/") else "")
LEAST_SPACE = setting("least_space_gb", 5)  # with less on a drive that we write to, nothing starts


def alive(pid):
    """Does this process run? In doubt yes."""
    if not WINDOWS:
        try:
            os.kill(pid, 0)
        except ProcessLookupError:
            return False
        except OSError:
            pass
        return True
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.OpenProcess.restype = ctypes.c_void_p
    handle = kernel.OpenProcess(0x1000, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION
    if not handle:
        return ctypes.get_last_error() != 87  # ERROR_INVALID_PARAMETER: no such process
    code = ctypes.c_ulong()
    known = kernel.GetExitCodeProcess(ctypes.c_void_p(handle), ctypes.byref(code))
    kernel.CloseHandle(ctypes.c_void_p(handle))
    return not known or code.value == 259  # STILL_ACTIVE


def remove_tree(path):
    """Also git's read-only files; what is in use stays."""
    def again(function, name, _):
        try:
            os.chmod(name, 0o700)
            function(name)
        except OSError:
            pass
    shutil.rmtree(path, onerror=again)


def use_temp(base):
    """One folder for this process and all that it starts, removed when it ends. What a process
    left that was killed goes when the next one starts."""
    if not base or os.environ.get("REFACTORING_TEMP"):  # the process that started this one has done it
        return None
    try:
        os.makedirs(base, exist_ok=True)
        for name in os.listdir(base):
            m = re.match(r"run_(\d+)_", name)
            if m and not alive(int(m.group(1))):
                remove_tree(os.path.join(base, name))
        own = os.path.normpath(tempfile.mkdtemp(prefix="run_%d_" % os.getpid(), dir=base))
    except OSError as e:
        print("temporary files stay in the system's folder: %s" % e)
        return None
    os.environ.update(REFACTORING_TEMP=own, TEMP=own, TMP=own, TMPDIR=own)
    tempfile.tempdir = None  # asked again
    atexit.register(remove_tree, own)
    return own


use_temp(TEMP)


def cache(name):
    """The folder where a tool of this checkout keeps what it can make again: on the drive for temporary files."""
    return os.path.join(TEMP, "cache", os.path.basename(REPO), name) if TEMP else os.path.join(REPO, "build", name)


def need_space(least=None):
    """An error with a clear text if a drive that we write to is nearly full."""
    least = LEAST_SPACE if least is None else least
    for path in {os.path.splitdrive(os.path.abspath(p))[0] or p: p for p in (REPO, GAME_DIR, tempfile.gettempdir())}.values():
        if os.path.isdir(path):
            free = shutil.disk_usage(path).free / 2.0 ** 30
            if free < least:
                raise RuntimeError("only %.1f GB free on the drive of %s, and we stop below %g GB: free some space, then "
                                   "start again. Nothing is broken." % (free, path, least))


def cs_mcp():
    """The pinned cs-mcp executable; an error if this machine has another version."""
    exe = setting("cs_mcp", None)
    if not exe:
        npm = shutil.which("npm")
        root = subprocess.check_output([npm, "root", "-g"], universal_newlines=True).strip() if npm else ""
        found = glob.glob(os.path.join(root, "@codescene", "codehealth-mcp", ".cache", CS_MCP_VERSION, "cs-mcp*"))
        exe = found[0] if found else shutil.which("cs-mcp")
    if not exe:
        raise RuntimeError("cs-mcp not found: npm install -g @codescene/codehealth-mcp@" + CS_MCP_VERSION)
    out = subprocess.run([exe, "--version"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         universal_newlines=True).stdout
    if CS_MCP_VERSION not in out:
        raise RuntimeError("this machine has cs-mcp %s, the campaign is pinned to %s" % (out.strip(), CS_MCP_VERSION))
    return exe


SAID = []  # [(warning_key, line number)] of the last build


HARNESS = re.compile(r"src/extras/[Hh]arness\w*\.(cpp|h)$")  # the test driver


def mixed_harness(tree):
    """What is wrong if the test driver of this tree is put together from an old and a new one, or "". Since its split
    harness.cpp includes HarnessShared.h, and neither works without the other files."""
    folder = os.path.join(tree, "src", "extras")
    path = os.path.join(folder, "harness.cpp")
    if not os.path.exists(path):
        return ""
    with open(path, encoding="utf-8", errors="replace") as f:
        split = '#include "HarnessShared.h"' in f.read()
    others = [n for n in os.listdir(folder) if re.match(r"Harness\w*\.(cpp|h)$", n)]
    if split == bool(others) and (not split or "HarnessShared.h" in others):
        return ""
    return "src/extras holds a mix of the old and the new test driver: take all files [Hh]arness* of campaign/win-01, or of master, together"


def build(tree=REPO, configuration="Release", platform=WIN_PLATFORM, regenerate=False, rebuild=False):
    """Builds re3. Returns (ok, errors, warnings). regenerate: after adding a file."""
    mixed = mixed_harness(tree)
    if mixed:
        return False, [mixed], []
    if WINDOWS:
        if regenerate or not os.path.exists(os.path.join(tree, "build", "re3.sln")):
            subprocess.run([os.path.join(tree, "premake5.exe"), "vs2019", "--with-librw"], cwd=tree, check=True,
                           stdout=subprocess.DEVNULL)
        cmd = [MSBUILD, os.path.join("build", "re3.sln"), "-m:%d" % JOBS, "-nologo", "-v:m",
               "-p:Configuration=" + configuration, "-p:Platform=" + platform, "-p:PlatformToolset=v143",
               "-p:WindowsTargetPlatformVersion=10.0"] + (["-t:Rebuild"] if rebuild else [])
        cwd = tree
    else:
        premake = setting("premake", shutil.which("premake5") or "premake5")
        cwd = os.path.join(tree, "build")
        if regenerate or not os.path.exists(os.path.join(cwd, "Makefile")):
            subprocess.run([premake, "--with-librw", "gmake2"], cwd=tree, check=True, stdout=subprocess.DEVNULL)
        cmd = ["make", "-j%d" % JOBS, "config=" + MAC_CONFIG] + in_one_piece() + (["-B"] if rebuild else [])
    returncode, lines = said_by(cmd, cwd)
    errors = [l.strip() for l in lines if re.search(r"\berror\b[ :]", l)]
    if returncode and not errors:
        errors = lines[-10:]
    SAID[:] = sorted({(warning_key(l), int(re.search(r"\.(?:cpp|c|h)[:(](\d+)", l).group(1))) for l in lines if warning_key(l)})
    return returncode == 0, errors, sorted({w for w, _ in SAID})


def in_one_piece():
    """For make: the compilers, each started through whole.py. "whole_messages": false in the settings leaves them alone."""
    if not setting("whole_messages", True):
        return []
    here = os.path.join(os.path.dirname(os.path.abspath(__file__)), "whole.py")
    return ['%s="%s" "%s" %s' % (k, sys.executable, here, setting(k.lower(), v)) for k, v in (("CC", "clang"), ("CXX", "clang++"))]


def said_by(cmd, cwd):
    """(return code, [line]) of a program that starts others. They append to a file, so that none writes over another."""
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "said.txt")
        with open(path, "ab") as f:
            code = subprocess.run(cmd, cwd=cwd, stdout=f, stderr=subprocess.STDOUT).returncode
        with open(path, encoding=None if WINDOWS else "utf-8", errors="replace") as f:
            return code, f.read().splitlines()


def warning_key(line):
    """'src/x.cpp C4244 message' without line numbers, so that moved code is not new."""
    m = re.search(r"([\w./\\: -]+?\.(?:cpp|c|h))[:(]\d+[^:]*:(?:\d+:)?\s*warning\s*:?\s*(.*)", line)
    if not m:
        return None
    path = m.group(1).strip().replace("\\", "/")
    return "%s %s" % (path[path.rfind("/src/") + 1:] if "/src/" in path else path,
                      re.sub(r"\s*\[[^\]]*vcxproj\]$", "", m.group(2)).strip())
