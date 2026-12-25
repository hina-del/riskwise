import json, subprocess
print("paths,procs,seconds,speedup,efficiency")
for paths in (1_000_000, 10_000_000, 40_000_000):
    t1 = None
    for n in (1, 2, 4, 8):
        cmd = f"mpirun --oversubscribe -np {n} ./engine {paths} 1000000 10 0.95 42 0.6 0.1 0.2 0.4 0.05 0.07"
        t = json.loads(subprocess.check_output(cmd.split()))["seconds"]
        t1 = t1 or t
        print(f"{paths},{n},{t:.4f},{t1/t:.2f},{t1/t/n:.2f}")
