import subprocess  # execure C
import statistics  # median
import re  # extract execution time from the output
import matplotlib

configurations = [(100, 1000), (100, 2000), (20, 4000)]

thread_counts = [1, 2, 4, 8]

repetitions = 5


def run_test(n, k, t):
    output = subprocess.check_output(
        ["./tsort", str(n), str(k), str(t)],
        text=True,  # text=True returns the captured output as a Python string instead of bytes
    )

    match = re.search(r"Time: ([0-9.]+) s", output)  # regex

    if match is None:
        raise RuntimeError("Execution time not found")

    return float(
        match.group(1)
    )  # group(0) an entire match, while group(1) is first capturing group


results = {}

for n, k in configurations:
    results[(n, k)] = {}

    for t in thread_counts:
        times = []

        for _ in range(repetitions):
            elapsed = run_test(n, k, t)
            times.append(elapsed)

        median_time = statistics.median(times)
        # e.g {
        #     (100, 500): {1: 0.100, 2: 0.055, 4: 0.032, 8: 0.024},
        #     (200, 1000): {1: 0.800, 2: 0.420, 4: 0.230, 8: 0.150},
        # }
        results[(n, k)][t] = median_time

        print(f"n={n}, k={k}, t={t}: " f"{median_time:.6f} s")
