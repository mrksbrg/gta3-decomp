"""What differs between the campaign's working copies: lane, paths, build command, replay.

A lane is one working copy with one session in it. A computer may have several (git
worktrees). Settings go in build/refactoring-machine.json of that copy (git-ignored), e.g.
{"lane": "lap1", "game_dir": "D:/gta3", "jobs": 6, "parallel_games": 2}. Without one, the
lane is "win" or "mac".
"""

import glob
import json
import os
import re
import shutil
import subprocess
import sys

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


def build(tree=REPO, configuration="Release", platform=WIN_PLATFORM, regenerate=False, rebuild=False):
    """Builds re3. Returns (ok, errors, warnings). regenerate: after adding a file."""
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
        cmd = ["make", "-j%d" % JOBS, "config=" + MAC_CONFIG] + (["-B"] if rebuild else [])
    p = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True,
                       errors="replace")
    lines = p.stdout.splitlines()
    errors = [l.strip() for l in lines if re.search(r"\berror\b[ :]", l)]
    if p.returncode and not errors:
        errors = lines[-10:]
    SAID[:] = sorted({(warning_key(l), int(re.search(r"\.(?:cpp|c|h)[:(](\d+)", l).group(1))) for l in lines if warning_key(l)})
    return p.returncode == 0, errors, sorted({w for w, _ in SAID})


def warning_key(line):
    """'src/x.cpp C4244 message' without line numbers, so that moved code is not new."""
    m = re.search(r"([\w./\\: -]+?\.(?:cpp|c|h))[:(]\d+[^:]*:(?:\d+:)?\s*warning\s*:?\s*(.*)", line)
    if not m:
        return None
    path = m.group(1).strip().replace("\\", "/")
    return "%s %s" % (path[path.rfind("/src/") + 1:] if "/src/" in path else path,
                      re.sub(r"\s*\[[^\]]*vcxproj\]$", "", m.group(2)).strip())
