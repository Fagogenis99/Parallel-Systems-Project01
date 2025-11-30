#!/usr/bin/env python3

import subprocess
from pathlib import Path
import csv
import re

# ================= CONFIGURATION =================
# Name of your compiled C executable
EXE_NAME = "ex4"

# Path to compiled C program (matches your structure: parent -> parent -> exe)
EXE = Path(__file__).resolve().parent.parent / EXE_NAME

# Where to store the results of the experiments
RESULT_DIR = Path(__file__).resolve().parent.parent / "results_ex4_final"
RESULT_DIR.mkdir(exist_ok=True)

# --- EXPERIMENT PARAMETERS (Max 5 Minutes) ---
ACCOUNTS = 1000
TRANSACTIONS = 20000    # Enough to see differences, fast enough to finish
THREADS = 4             # Fixed at 4 threads

# Scenarios: 10% (Write Heavy) and 90% (Read Heavy)
READ_PCTS = [10, 90]

# All lock types: 1=GlobalMx, 2=GlobalRW, 3=FineMx, 4=FineRW
LOCK_TYPES = [1, 2, 3, 4]
LOCK_NAMES = {1: "Global_Mutex", 2: "Global_RW", 3: "Fine_Mutex", 4: "Fine_RW"}

# Repetitions: how many times we run each case to get an average
RUNS = 2

# File that will contain all raw outputs
MASTER_LOG = RESULT_DIR / "ex4_all_runs.txt"
# =================================================

def parse_time(line):
    """Extracts the floating point number from a line."""
    match = re.search(r"([0-9]+\.[0-9]+)", line)
    if match:
        return float(match.group(1))
    return None

def main():
    if not EXE.exists():
        print(f"Error: Executable '{EXE}' not found.")
        print(f"Please compile: gcc -pthread -O3 askisi1_4.c -o {EXE_NAME}")
        return

    print(f"Starting Ex 1.4 experiments (Bank Sim - 5 min max)...")

    # Dictionary to store results: results_raw[(read_pct, lock_type)] = [time1, time2, ...]
    results_raw = {}

    with MASTER_LOG.open("w") as master:
        master.write("# Ex 1.4 Bank Simulation Experiments Log\n\n")

        # Nested loops to cover all cases
        for rp in READ_PCTS:
            for lt in LOCK_TYPES:
                key = (rp, lt)
                results_raw[key] = []
                
                print(f"Scenario: {rp}% Reads, Lock: {LOCK_NAMES[lt]}...")

                for run in range(1, RUNS + 1):
                    # Command: ./run_ex4_exper <Acc> <Trans> <Read%> <LockType> <Threads>
                    cmd = [str(EXE), str(ACCOUNTS), str(TRANSACTIONS), str(rp), str(lt), str(THREADS)]
                    
                    proc = subprocess.run(
                        cmd,
                        capture_output=True,
                        text=True
                    )

                    master.write(f"=== Read={rp}, Lock={lt}, Run={run} ===\n")
                    master.write(proc.stdout)
                    if proc.stderr:
                        master.write("\n--- STDERR ---\n")
                        master.write(proc.stderr)
                    master.write("\n\n")

                    exec_time = None
                    verified = False

                    # --- PARSING LOGIC ---
                    for line in proc.stdout.splitlines():
                        line_lower = line.lower()
                        
                        # Check for Execution Time
                        if "execution" in line_lower and "time" in line_lower:
                            val = parse_time(line)
                            if val is not None: exec_time = val
                        
                        # Check Verification
                        if "verification" in line_lower and "success" in line_lower:
                            verified = True
                    
                    # Store result only if verified
                    if verified and exec_time is not None:
                        results_raw[key].append(exec_time)
                    else:
                        print(f"[WARN] Run failed or verification error for Read={rp}, Lock={lt}")

    # ---- Aggregate Results ----
    # summary[(rp, lt)] = avg_time
    summary = {}
    for key, times in results_raw.items():
        if not times:
            summary[key] = 0.0
            continue
        summary[key] = sum(times) / len(times)

    # ---- Write CSV ----
    summary_csv = RESULT_DIR / "ex4_summary.csv"
    with summary_csv.open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["Read_Pct", "Lock_Type_ID", "Lock_Name", "Avg_Time_Sec"])
        
        # Sort keys for cleaner CSV output
        sorted_keys = sorted(summary.keys(), key=lambda x: (x[0], x[1]))
        
        for (rp, lt) in sorted_keys:
            avg = summary[(rp, lt)]
            writer.writerow([rp, lt, LOCK_NAMES[lt], f"{avg:.6f}"])

    # ---- Print Table ----
    print("\nSummary Table (Avg Time in Seconds):")
    
    # Create Table Header
    header_row = f"{'Lock Type':<15} |"
    for rp in READ_PCTS:
        header_row += f" {rp}% Reads |"
    
    sep = "-" * len(header_row)
    
    print(header_row)
    print(sep)

    # Print Table Rows
    for lt in LOCK_TYPES:
        row = f"{LOCK_NAMES[lt]:<15} |"
        for rp in READ_PCTS:
            val = summary.get((rp, lt), 0.0)
            row += f" {val:9.4f} |"
        print(row)
    
    print("-" * len(header_row))
    print(f"Results saved in: {RESULT_DIR}")

if __name__ == "__main__":
    main()