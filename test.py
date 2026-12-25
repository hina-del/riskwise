import json, subprocess
ARGS = "200000 1000000 10 0.95 42 0.6 0.1 0.2 0.4 0.05 0.07".split()

def run(cmd):
    p = subprocess.run(cmd, capture_output=True, text=True)
    return p.returncode, json.loads(p.stdout) if p.returncode == 0 else None

_, base = run(["./serial"] + ARGS)
for n in (1, 2, 3, 4, 8):
    _, r = run(["mpirun", "--oversubscribe", "-np", str(n), "./engine"] + ARGS)
    assert all(r[k] == base[k] for k in ("mean", "var", "es", "hist")), f"mismatch with {n} processes"
    print("PASS same result as serial,", n, "processes")
code, _ = run(["./serial", "1000", "1000000", "10", "0.95", "1", "0.5", "0.1", "0.2"])
assert code != 0; print("PASS bad weights rejected")
_, r = run(["./serial", "1000", "1000000", "252", "0.95", "1", "1", "0", "0"])
assert r["mean"] == 0; print("PASS zero risk gives zero loss")
