#!/usr/bin/env python3

import subprocess
from pathlib import Path
import csv

# Path to compiled C program (adjust name if needed)
EXE = Path(__file__).resolve().parent.parent / "ex1"

# Where to store the results of the experiments
RESULT_DIR = Path(__file__).resolve().parent.parent / "results_ex1"
RESULT_DIR.mkdir(exist_ok=True)

# Degrees n for testing
DEGREES = [1000, 10000, 100000]

# Threads to test
THREADS = [1, 2, 4, 8]

# Repetitions: how many times we run each (n, threads) combination
RUNS = 3

# File that will contain all raw outputs
MASTER_LOG = RESULT_DIR / "ex1_all_runs.txt"

def main():
    # summary[(n, th)] = list of (init_time, serial_time, parallel_time)
    summary = {}

    with MASTER_LOG.open("w") as master:
        master.write("# ex1 polynomial multiplication experiments\n\n")

        for n in DEGREES:
            for th in THREADS:
                for run in range(1, RUNS + 1):
                    print(f"Running n={n}, threads={th}, run={run}...")

                    # Run ./ex1 n th
                    result = subprocess.run(
                        [str(EXE), str(n), str(th)],
                        capture_output=True,
                        text=True
                    )

                    # Append full program output to master log
                    master.write(f"=== n={n}, threads={th}, run={run} ===\n")
                    master.write(result.stdout)
                    if result.stderr:
                        master.write("\n--- STDERR ---\n")
                        master.write(result.stderr)
                    master.write("\n\n")

                    # Extract CSV line from program output (line starting with "CSV,")
                    csv_line = None
                    for line in result.stdout.splitlines():
                        if line.startswith("CSV,"):
                            csv_line = line.strip()
                            break

                    if csv_line is None:
                        print(f"[WARN] No CSV line found for n={n}, threads={th}, run={run}")
                        continue

                    # CSV format: CSV,n,threads,init_time,serial_time,parallel_time,OK/FAIL
                    parts = csv_line.split(",")
                    if len(parts) != 7:
                        print(f"[WARN] Unexpected CSV format: {csv_line}")
                        continue

                    _, n_str, th_str, init_str, serial_str, parallel_str, ok_str = parts

                    if ok_str != "OK":
                        print(f"[WARN] Verification failed for n={n_str}, threads={th_str}, run={run}")
                        continue

                    key = (int(n_str), int(th_str))
                    init_time = float(init_str)
                    serial_time = float(serial_str)
                    parallel_time = float(parallel_str)

                    summary.setdefault(key, []).append(
                        (init_time, serial_time, parallel_time)
                    )

    # ---- Write summary CSV (for Excel/plots) ----
    summary_csv = RESULT_DIR / "ex1_summary.csv"
    with summary_csv.open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow([
            "n", "threads", "runs",
            "avg_init_time", "avg_serial_time", "avg_parallel_time", "speedup"
        ])

        for (n, th), values in sorted(summary.items()):
            runs = len(values)
            avg_init = sum(v[0] for v in values) / runs
            avg_serial = sum(v[1] for v in values) / runs
            avg_parallel = sum(v[2] for v in values) / runs
            speedup = avg_serial / avg_parallel if avg_parallel > 0 else 0.0

            writer.writerow([n, th, runs, avg_init, avg_serial, avg_parallel, speedup])

    # ---- Write pretty text table (for report) ----
    table_file = RESULT_DIR / "ex1_summary_table.txt"
    with table_file.open("w") as tf:
        header = f"{'n':>10} {'threads':>8} {'runs':>5} {'avg_serial':>12} {'avg_parallel':>13} {'speedup':>8}\n"
        tf.write(header)
        tf.write("-" * len(header) + "\n")
        for (n, th), values in sorted(summary.items()):
            runs = len(values)
            avg_serial = sum(v[1] for v in values) / runs
            avg_parallel = sum(v[2] for v in values) / runs
            speedup = avg_serial / avg_parallel if avg_parallel > 0 else 0.0
            line = f"{n:10d} {th:8d} {runs:5d} {avg_serial:12.6f} {avg_parallel:13.6f} {speedup:8.3f}\n"
            tf.write(line)

    # ---- Also print the table to the terminal ----
    print("\nSummary (averages over runs):")
    with table_file.open("r") as tf:
        print(tf.read())

    print("All experiments completed!")
    print(f"Master log file:      {MASTER_LOG}")
    print(f"Summary CSV file:     {summary_csv}")
    print(f"Summary table file:   {table_file}")

if __name__ == "__main__":
    main()
