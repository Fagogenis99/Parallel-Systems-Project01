#!/usr/bin/env python3

import subprocess
from pathlib import Path
import csv

# Path to compiled C program (adjust name if needed)
EXE = Path(__file__).resolve().parent.parent / "ex2"

# Where to store the results of the experiments
RESULT_DIR = Path(__file__).resolve().parent.parent / "results_ex2"
RESULT_DIR.mkdir(exist_ok=True)

# Threads to test
THREADS = [1, 2, 4, 8, 16]

# Iterations per thread to test
REPS = [1000, 10000, 100000, 1000000, 10000000]

# Methods
METHODS = ["mutex", "rwlock", "atomic"]

# Repetitions: how many times we run each (threads, reps, method) combination
RUNS = 3

# File that will contain all raw outputs
MASTER_LOG = RESULT_DIR / "ex2_all_runs.txt"


def main():
    print("Starting ex2 experiments...")

    # summary_raw[(threads, reps, method)] = list of (init_time, exec_time)
    summary_raw = {}

    with MASTER_LOG.open("w") as master:
        master.write("# ex2 shared variable (counter) experiments\n\n")

        for th in THREADS:
            for r in REPS:
                for m in METHODS:
                    for run in range(1, RUNS + 1):
                        print(f"Running threads={th}, iterations={r}, method={m}, run={run}...")

                        # Run ./ex2 <threads> <reps> <method>
                        result = subprocess.run(
                            [str(EXE), str(th), str(r), m],
                            capture_output=True,
                            text=True
                        )

                        # Append full program output to master log (NOT to terminal)
                        master.write(f"=== threads={th}, iterations={r}, method={m}, run={run} ===\n")
                        master.write(result.stdout)
                        if result.stderr:
                            master.write("\n--- STDERR ---\n")
                            master.write(result.stderr)
                        master.write("\n\n")

                        # Extract CSV line from program output (line starting with "CSV")
                        csv_line = None
                        for line in result.stdout.splitlines():
                            if line.startswith("CSV"):
                                csv_line = line.strip()
                                break

                        if csv_line is None:
                            print(f"[WARN] No CSV line found for threads={th}, iterations={r}, method={m}, run={run}")
                            continue

                        # CSV format: CSV,threads,iterations,method,init_time,exec_time,OK/FAIL
                        # Be robust to spaces: strip each field
                        parts = [p.strip() for p in csv_line.split(",")]
                        if len(parts) != 7:
                            print(f"[WARN] Unexpected CSV format: {csv_line}")
                            continue

                        _, th_str, r_str, m_str, init_str, exec_str, ok_str = parts

                        if ok_str != "OK":
                            print(f"[WARN] Verification failed for threads={th_str}, iterations={r_str}, method={m_str}, run={run}")
                            continue

                        key = (int(th_str), int(r_str), m_str)
                        init_time = float(init_str)
                        exec_time = float(exec_str)

                        summary_raw.setdefault(key, []).append((init_time, exec_time))

    # ---- Aggregate: for each (threads, reps, method) compute avg_exec ----
    # pivot[(threads, reps)] = {"mutex": avg_exec, "rwlock": avg_exec, "atomic": avg_exec}
    pivot = {}

    for (th, r, m), values in summary_raw.items():
        runs = len(values)
        avg_exec = sum(v[1] for v in values) / runs
        key = (th, r)
        if key not in pivot:
            pivot[key] = {}
        pivot[key][m] = avg_exec

    # ---- Write summary CSV: one row per (threads, reps), columns for each method ----
    summary_csv = RESULT_DIR / "ex2_summary.csv"
    with summary_csv.open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow([
            "threads", "iterations",
            "avg_exec_mutex", "avg_exec_rwlock", "avg_exec_atomic"
        ])

        for (th, r) in sorted(pivot.keys()):
            row = pivot[(th, r)]
            t_mutex  = row.get("mutex", 0.0)
            t_rwlock = row.get("rwlock", 0.0)
            t_atomic = row.get("atomic", 0.0)
            writer.writerow([th, r, t_mutex, t_rwlock, t_atomic])

    # ---- Write pretty text table (for report) ----
    table_file = RESULT_DIR / "ex2_summary_table.txt"
    with table_file.open("w") as tf:
        header = (
            f"{'threads':>8} {'iterations':>10} "
            f"{'mutex':>14} {'rwlock':>14} {'atomic':>14}\n"
        )
        tf.write(header)
        tf.write("-" * len(header) + "\n")
        for (th, r) in sorted(pivot.keys()):
            row = pivot[(th, r)]
            t_mutex  = row.get("mutex", 0.0)
            t_rwlock = row.get("rwlock", 0.0)
            t_atomic = row.get("atomic", 0.0)
            line = f"{th:8d} {r:10d} {t_mutex:14.6f} {t_rwlock:14.6f} {t_atomic:14.6f}\n"
            tf.write(line)

    # ---- Also print the table to the terminal (only the table, not all runs) ----
    print("\nSummary (avg execution time per threads & iterations, per method):")
    with table_file.open("r") as tf:
        print(tf.read())

    print("All experiments completed!")
    print(f"Master log file:      {MASTER_LOG}")
    print(f"Summary CSV file:     {summary_csv}")
    print(f"Summary table file:   {table_file}")


if __name__ == "__main__":
    main()
