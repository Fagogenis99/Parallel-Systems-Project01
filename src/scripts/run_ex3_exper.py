#!/usr/bin/env python3

import subprocess
from pathlib import Path
import csv
import re

# ================= CONFIGURATION =================
# Name of your compiled C executable
EXE_NAME = "ex3"

# Path to compiled C program (matches your structure: parent -> parent -> exe)
EXE = Path(__file__).resolve().parent.parent / EXE_NAME

# Where to store the results of the experiments
RESULT_DIR = Path(__file__).resolve().parent.parent / "results_ex3"
RESULT_DIR.mkdir(exist_ok=True)

# Array sizes (N) to test
# We go from small to very large to see the cache effect
ARRAY_SIZES = [100000, 1000000, 10000000, 50000000, 100000000]

# Repetitions: how many times we run each size to get an average
RUNS = 3

# File that will contain all raw outputs
MASTER_LOG = RESULT_DIR / "ex3_all_runs.txt"
# =================================================

def parse_time(line):
    """Extracts the floating point number from a line."""
    # Looks for a number like 0.123456
    match = re.search(r"([0-9]+\.[0-9]+)", line)
    if match:
        return float(match.group(1))
    return None

def main():
    if not EXE.exists():
        print(f"Error: Executable '{EXE}' not found.")
        return

    print(f"Starting Ex 1.3 experiments (False Sharing vs Padding)...")

    results_raw = {}

    with MASTER_LOG.open("w") as master:
        master.write("# Ex 1.3 False Sharing Experiments Log\n\n")

        for N in ARRAY_SIZES:
            results_raw[N] = []
            
            for run in range(1, RUNS + 1):
                print(f"Running N={N}, run={run}...")

                proc = subprocess.run(
                    [str(EXE), str(N)],
                    capture_output=True,
                    text=True
                )

                master.write(f"=== Array Size N={N}, run={run} ===\n")
                master.write(proc.stdout)
                if proc.stderr:
                    master.write("\n--- STDERR ---\n")
                    master.write(proc.stderr)
                master.write("\n\n")

                t_serial = 0.0
                t_bad = 0.0
                t_good = 0.0
                
                # --- ΔΙΟΡΘΩΜΕΝΗ ΛΟΓΙΚΗ PARSING ---
                for line in proc.stdout.splitlines():
                    line_lower = line.lower()
                    
                    # 1. Serial
                    if "serial" in line_lower and "time" in line_lower:
                        val = parse_time(line)
                        if val is not None: t_serial = val
                    
                    # 2. Optimized (Good)
                    # Ψάχνουμε τη λέξη "optimized"
                    elif "optimized" in line_lower and "time" in line_lower:
                        val = parse_time(line)
                        if val is not None: t_good = val
                    
                    # 3. Bad (False Sharing)
                    # Ψάχνουμε "parallel" και "time", ΑΛΛΑ ΟΧΙ "optimized"
                    # γιατί η γραμμή του optimized περιέχει και τη λέξη parallel.
                    elif "parallel" in line_lower and "time" in line_lower and "optimized" not in line_lower:
                        val = parse_time(line)
                        if val is not None: t_bad = val
                
                # Έλεγχος αν βρέθηκαν όλα
                if t_bad == 0.0 and t_good == 0.0:
                     print(f"[WARN] Could not parse times for N={N}. Check output format.")

                results_raw[N].append((t_serial, t_bad, t_good))

    # ---- Aggregate & Save ----
    summary = {}
    for N, runs in results_raw.items():
        if not runs: continue
        avg_s = sum(r[0] for r in runs) / len(runs)
        avg_b = sum(r[1] for r in runs) / len(runs)
        avg_g = sum(r[2] for r in runs) / len(runs)
        summary[N] = (avg_s, avg_b, avg_g)

    # Save CSV
    summary_csv = RESULT_DIR / "ex3_summary.csv"
    with summary_csv.open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["Array_Size_N", "Serial", "Bad_Parallel", "Good_Parallel", "Speedup_Bad", "Speedup_Good"])
        for N in sorted(summary.keys()):
            s, b, g = summary[N]
            sp_bad = s / b if b > 1e-9 else 0
            sp_good = s / g if g > 1e-9 else 0
            writer.writerow([N, f"{s:.6f}", f"{b:.6f}", f"{g:.6f}", f"{sp_bad:.2f}", f"{sp_good:.2f}"])

    # Print Table
    print("\nSummary Table:")
    print(f"{'N (Size)':>12} | {'Serial':>10} | {'Bad (False)':>12} | {'Good (Pad)':>12} | {'Speedup Good':>12}")
    print("-" * 75)
    for N in sorted(summary.keys()):
        s, b, g = summary[N]
        sp_good = s / g if g > 1e-9 else 0
        print(f"{N:12d} | {s:10.5f} | {b:12.5f} | {g:12.5f} | {sp_good:11.2f}x")

if __name__ == "__main__":
    main()