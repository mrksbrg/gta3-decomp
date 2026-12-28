"""Writes down where every thread of a running program is, for games that hang: they are rare and never hang twice at
the same place of a test, so this happens before the tool ends the game. Windows only, with Windows' own dbghelp.dll.

    python tools/refactoring/stacks.py PID

Each thread is looked at twice, a second apart: the same place twice is a wait, two places are a loop.
"""
import ctypes
import os
import sys
import time

LOOKS, APART, DEEPEST = 2, 1.0, 40
AMD64, CONTEXT_FULL = 0x8664, 0x10000B
AT_FLAGS, AT_RSP, AT_RBP, AT_RIP, CONTEXT_SIZE = 0x30, 0x98, 0xA0, 0xF8, 1232  # of CONTEXT in winnt.h


class Address(ctypes.Structure):
    _fields_ = [("offset", ctypes.c_uint64), ("segment", ctypes.c_uint16), ("mode", ctypes.c_uint32)]


class Frame(ctypes.Structure):  # STACKFRAME64
    _fields_ = [("pc", Address), ("back", Address), ("frame", Address), ("stack", Address), ("bstore", Address),
                ("table", ctypes.c_void_p), ("params", ctypes.c_uint64 * 4), ("far", ctypes.c_int), ("virtual", ctypes.c_int),
                ("reserved", ctypes.c_uint64 * 3), ("kdhelp", ctypes.c_uint64 * 32)]


class Symbol(ctypes.Structure):  # SYMBOL_INFOW
    _fields_ = [("size", ctypes.c_uint32), ("type", ctypes.c_uint32), ("reserved", ctypes.c_uint64 * 2), ("index", ctypes.c_uint32),
                ("length", ctypes.c_uint32), ("base", ctypes.c_uint64), ("flags", ctypes.c_uint32), ("value", ctypes.c_uint64),
                ("address", ctypes.c_uint64), ("register", ctypes.c_uint32), ("scope", ctypes.c_uint32), ("tag", ctypes.c_uint32),
                ("name_length", ctypes.c_uint32), ("most", ctypes.c_uint32), ("name", ctypes.c_wchar * 512)]


class Line(ctypes.Structure):  # IMAGEHLP_LINEW64
    _fields_ = [("size", ctypes.c_uint32), ("key", ctypes.c_void_p), ("number", ctypes.c_uint32), ("file", ctypes.c_wchar_p), ("address", ctypes.c_uint64)]


class Thread(ctypes.Structure):  # THREADENTRY32
    _fields_ = [("size", ctypes.c_uint32), ("usage", ctypes.c_uint32), ("id", ctypes.c_uint32), ("owner", ctypes.c_uint32),
                ("base", ctypes.c_int32), ("delta", ctypes.c_int32), ("flags", ctypes.c_uint32)]


def threads_of(kernel, pid):
    snapshot = ctypes.c_void_p(kernel.CreateToolhelp32Snapshot(4, 0))
    t, out = Thread(size=ctypes.sizeof(Thread)), []
    more = kernel.Thread32First(snapshot, ctypes.byref(t))
    while more:
        if t.owner == pid:
            out.append(t.id)
        more = kernel.Thread32Next(snapshot, ctypes.byref(t))
    kernel.CloseHandle(snapshot)
    return out


def name_of(help_, process, address):
    s, shift = Symbol(size=88, most=511), ctypes.c_uint64()
    if not help_.SymFromAddrW(process, ctypes.c_uint64(address), ctypes.byref(shift), ctypes.byref(s)):
        return "%x" % address
    line, column = Line(size=ctypes.sizeof(Line)), ctypes.c_uint32()
    if help_.SymGetLineFromAddrW64(process, ctypes.c_uint64(address), ctypes.byref(column), ctypes.byref(line)):
        return "%s  %s:%d" % (s.name, os.path.basename(line.file), line.number)
    return "%s+%x" % (s.name, shift.value)


def walk(kernel, help_, process, thread):
    """The names on the stack of a thread, the innermost first"""
    room = ctypes.create_string_buffer(CONTEXT_SIZE + 16)
    context = (ctypes.addressof(room) + 15) & ~15  # GetThreadContext wants it aligned
    ctypes.c_uint32.from_address(context + AT_FLAGS).value = CONTEXT_FULL
    if not kernel.GetThreadContext(thread, ctypes.c_void_p(context)):
        return ["no context"]
    frame, out = Frame(), []
    for part, at in ((frame.pc, AT_RIP), (frame.frame, AT_RBP), (frame.stack, AT_RSP)):
        part.offset, part.mode = ctypes.c_uint64.from_address(context + at).value, 3
    while len(out) < DEEPEST and help_.StackWalk64(AMD64, process, thread, ctypes.byref(frame), ctypes.c_void_p(context), None,
                                                   help_.SymFunctionTableAccess64, help_.SymGetModuleBase64, None) and frame.pc.offset:
        out.append(name_of(help_, process, frame.pc.offset))
    return out


def stacks(pid):
    """[{thread id: [names]}] for each look"""
    kernel, help_ = ctypes.WinDLL("kernel32", use_last_error=True), ctypes.WinDLL("dbghelp", use_last_error=True)
    for f in (kernel.OpenProcess, kernel.OpenThread, kernel.CreateToolhelp32Snapshot):
        f.restype = ctypes.c_void_p
    process = ctypes.c_void_p(kernel.OpenProcess(0x410, False, pid))  # query and read, nothing else
    if not process:
        return []
    help_.SymSetOptions(0x12)  # names without decoration, lines
    help_.SymInitializeW(process, None, True)
    looks = []
    try:
        for look in range(LOOKS):
            if look:
                time.sleep(APART)
            looks.append({})
            for t in threads_of(kernel, pid):
                thread = ctypes.c_void_p(kernel.OpenThread(0x4A, False, t))  # suspend, context, query
                if not thread:
                    continue
                kernel.SuspendThread(thread)
                try:
                    looks[-1][t] = walk(kernel, help_, process, thread)
                finally:
                    kernel.ResumeThread(thread)
                    kernel.CloseHandle(thread)
    finally:
        help_.SymCleanup(process)
        kernel.CloseHandle(process)
    return looks


def report(pid):
    out = []
    for number, look in enumerate(stacks(pid), 1):
        for thread, names in look.items():
            out += ["look %d, thread %d" % (number, thread)] + ["  " + n for n in names]
    return "\n".join(out) + "\n"


def write(pid, path, head=""):
    """Never raises: a tool that notes a hang must not be stopped by the note"""
    if sys.platform != "win32":
        return
    try:
        text = report(pid)
    except Exception as e:
        text = "no stacks: %r\n" % e
    try:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as f:
            f.write(head + text)
    except OSError:
        pass


if __name__ == "__main__":
    print(report(int(sys.argv[1])))
