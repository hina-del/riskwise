import json, math, random, subprocess
from flask import Flask, render_template, request
app = Flask(__name__)
START = "Stocks, 0.6, 10, 20\nBonds, 0.3, 5, 7\nGold, 0.1, 6, 15"

def sample_paths(value, days, assets, count=5):
    """A few example futures, only for the price chart (not used in VaR)."""
    out, dt = [], 1 / 252
    for _ in range(count):
        parts = [value * w for w, m, s in assets]
        line = [value]
        for _ in range(days):
            parts = [p * math.exp((m - s*s/2)*dt + s*math.sqrt(dt)*random.gauss(0, 1))
                     for p, (w, m, s) in zip(parts, assets)]
            line.append(sum(parts))
        out.append(line)
    return out

@app.route("/", methods=["GET", "POST"])
def home():
    f = {"assets": START, "value": "1000000", "days": "10", "conf": "0.95",
         "paths": "10000000", "seed": "42", "procs": "4"}
    result = error = None
    if request.method == "POST":
        f.update(request.form)
        try:
            rows = [r.split(",") for r in f["assets"].strip().splitlines()]
            assets = [(float(r[1]), float(r[2]) / 100, float(r[3]) / 100) for r in rows]
            procs, days = int(f["procs"]), int(f["days"])
            if not (1 <= procs <= 8 and 1 <= days <= 2520):
                raise ValueError
            cmd = ["mpirun", "--oversubscribe", "-np", str(procs), "./engine",
                   f["paths"], f["value"], f["days"], f["conf"], f["seed"]]
            cmd += [str(x) for a in assets for x in a]
            run = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
            if run.returncode:
                raise ValueError
            result = json.loads(run.stdout)
            result["prices"] = sample_paths(float(f["value"]), days, assets)
        except (ValueError, IndexError, subprocess.TimeoutExpired):
            error = "Check the inputs: weights must add to 1, numbers must be positive, processes 1 to 8."
    return render_template("index.html", f=f, r=result, error=error)

if __name__ == "__main__":
    app.run(debug=False)
