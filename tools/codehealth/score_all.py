#!/usr/bin/env python3
"""Score Code Health of every tracked C/C++ file under src/ with the local cs-mcp.

Usage: python score_all.py --cs-mcp <path to cs-mcp.exe> --out <results dir>
Writes scores.csv (file, loc, score) and summary.md. cs-mcp is driven over stdio (MCP)."""
import argparse, csv, json, os, queue, re, statistics, subprocess, sys, threading, time

class Client:
    def __init__(self, exe):
        self.p = subprocess.Popen([exe], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                                  encoding="utf-8", errors="replace", bufsize=1)
        self.q = queue.Queue(); self.n = 0
        threading.Thread(target=self._rd, daemon=True).start()
        self._send({"jsonrpc": "2.0", "id": 0, "method": "initialize", "params": {
            "protocolVersion": "2024-11-05", "capabilities": {}, "clientInfo": {"name": "score_all", "version": "1"}}})
        self._wait(0)
        self._send({"jsonrpc": "2.0", "method": "notifications/initialized"})
    def _rd(self):
        for l in self.p.stdout:
            if l.startswith("{"):
                try: self.q.put(json.loads(l))
                except Exception: pass
    def _send(self, m): self.p.stdin.write(json.dumps(m) + "\n"); self.p.stdin.flush()
    def _wait(self, i, t=300):
        while True:
            d = self.q.get(timeout=t)
            if d.get("id") == i: return d
    def call(self, name, args):
        self.n += 1
        self._send({"jsonrpc": "2.0", "id": self.n, "method": "tools/call", "params": {"name": name, "arguments": args}})
        return self._wait(self.n)
    def text(self, name, args):
        r = self.call(name, args)
        return "".join(c.get("text", "") for c in r.get("result", {}).get("content", []))
    def close(self):
        try: self.p.stdin.close(); self.p.wait(10)
        except Exception: self.p.kill()

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cs-mcp", required=True)
    ap.add_argument("--repo", default=".")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    repo = os.path.abspath(a.repo)
    files = subprocess.check_output(["git", "-C", repo, "ls-files", "src"], text=True).split()
    files = [f for f in files if re.search(r"\.(cpp|c|h)$", f)]
    os.makedirs(a.out, exist_ok=True)
    c = Client(a.cs_mcp)
    rows = []; t0 = time.time()
    for i, f in enumerate(files):
        path = os.path.join(repo, f)
        loc = sum(1 for _ in open(path, "rb"))
        txt = c.text("code_health_score", {"file_path": path})
        m = re.search(r"Code Health score:\s*([0-9.]+)", txt)
        if not m and "Could not determine Code Health score" not in txt:
            raise RuntimeError("no readable score for %s: %s" % (f, txt.strip()[-300:]))
        rows.append((f.replace("\\", "/"), loc, float(m.group(1)) if m else None, "" if m else txt.strip()[:80]))
        if i % 50 == 0: print(i, len(files), f"{time.time()-t0:.0f}s", flush=True)
    c.close()
    with open(os.path.join(a.out, "scores.csv"), "w", newline="") as fh:
        w = csv.writer(fh); w.writerow(["file", "loc", "score", "note"]); w.writerows(rows)
    ok = [r for r in rows if r[2] is not None]
    print(len(ok), "scored of", len(rows))

if __name__ == "__main__":
    main()
