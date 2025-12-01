#!/usr/bin/env python3

import subprocess
from pathlib import Path
import csv
import re

EXE_NAME = "ex5"
# Η διαδρομή ψάχνει 2 φακέλους πάνω (src/scripts -> src -> root)
EXE = Path(__file__).resolve().parent.parent / EXE_NAME
RESULT_DIR = Path(__file__).resolve().parent.parent / "results_ex5"
RESULT_DIR.mkdir(exist_ok=True)
MASTER_LOG = RESULT_DIR / "ex5_all_runs.txt"

# Παράμετροι Πειράματος
THREADS = [2, 4]
ITERATIONS = [1000, 1000000] 
RUNS = 3
# =================================================

def parse_time(line):
    # Ψάχνουμε δεκαδικό αριθμό (π.χ. 0.123456)
    match = re.search(r"([0-9]+\.[0-9]+)", line)
    if match:
        return float(match.group(1))
    return None

def main():
    if not EXE.exists():
        print(f"Error: Το εκτελέσιμο '{EXE}' δεν βρέθηκε.")
        print(f"Παρακαλώ κάνε compile: gcc -pthread -O3 askisi1_5.c -o {EXE_NAME}")
        return

    print(f"Starting Ex 1.5 experiments (Robust Version)...")

    summary_data = {}

    with MASTER_LOG.open("w") as master:
        master.write("# Ex 1.5 Barrier Log\n\n")

        for th in THREADS:
            for it in ITERATIONS:
                key = (th, it)
                print(f"Running: Threads={th}, Iterations={it} ... ", end="", flush=True)
                
                sum_p, sum_c, sum_s = 0.0, 0.0, 0.0
                valid_runs = 0

                for run in range(1, RUNS + 1):
                    # Εκτέλεση του C προγράμματος
                    proc = subprocess.run([str(EXE), str(th), str(it)], capture_output=True, text=True)

                    # Καταγραφή στο log
                    master.write(f"=== Th={th}, It={it}, Run={run} ===\n")
                    master.write(proc.stdout) 
                    if proc.stderr:
                        master.write("\nSTDERR: " + proc.stderr)
                    master.write("\n\n")

                    # Parsing Variables
                    t_p, t_c, t_s = None, None, None
                    
                    # --- ROBUST PARSING (Ανθεκτική Ανάγνωση) ---
                    for line in proc.stdout.splitlines():
                        line_lower = line.lower()
                        
                        # Ψάχνουμε λέξεις κλειδιά ανεξαρτήτως [tags] ή κεφαλαίων/μικρών
                        if "pthread" in line_lower and "time" in line_lower:
                            t_p = parse_time(line)
                        elif "cond" in line_lower and "time" in line_lower:
                            t_c = parse_time(line)
                        elif "sense" in line_lower and "time" in line_lower:
                            t_s = parse_time(line)
                    
                    # Έλεγχος αν βρέθηκαν και οι 3 χρόνοι
                    if t_p is not None and t_c is not None and t_s is not None:
                        sum_p += t_p
                        sum_c += t_c
                        sum_s += t_s
                        valid_runs += 1
                        print(".", end="", flush=True)
                    else:
                        print("x", end="", flush=True)
                        # Αν αποτύχει, τύπωσε τι πήγε στραβά για να το δούμε στην οθόνη
                        print(f"\n[DEBUG FAIL] Output was:\n{proc.stdout}\n[End Debug]")

                if valid_runs > 0:
                    avg_p = sum_p / valid_runs
                    avg_c = sum_c / valid_runs
                    avg_s = sum_s / valid_runs
                    summary_data[key] = (avg_p, avg_c, avg_s)
                    print(" Done.")
                else:
                    print(" FAILED ALL RUNS.")

    # CSV & Table generation
    if not summary_data:
        print("\nNo valid data collected. Check compilation or C code output.")
        return

    print("\n" + "="*70)
    print(f"{'BARRIER PERFORMANCE SUMMARY (Time in Seconds)':^70}")
    print("="*70)
    
    header = f"{'Threads':<8} | {'Iters':<10} | {'Pthread':>12} | {'Cond Var':>12} | {'Sense Rev':>12}"
    print(header)
    print("-" * len(header))

    # Ταξινόμηση και εκτύπωση πίνακα
    for key in sorted(summary_data.keys(), key=lambda x: (x[0], x[1])):
        th, it = key
        p, c, s = summary_data[key]
        print(f"{th:8d} | {it:10d} | {p:12.6f} | {c:12.6f} | {s:12.6f}")
    
    print("-" * len(header))

if __name__ == "__main__":
    main()