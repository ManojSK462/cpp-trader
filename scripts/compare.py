"""
Comparison script: plots C++ vs Python latency distributions.
Reads benchmark_results.csv and python_benchmark_results.csv.
"""

import csv
import sys
from pathlib import Path

try:
    import matplotlib.pyplot as plt
    import numpy as np
except ImportError:
    print("Install matplotlib and numpy: pip install matplotlib numpy")
    sys.exit(1)


def load_latencies(filepath: str) -> list[int]:
    latencies = []
    with open(filepath) as f:
        reader = csv.DictReader(f)
        for row in reader:
            latencies.append(int(row["latency_ns"]))
    return latencies


def main():
    project_root = Path(__file__).parent.parent

    cpp_path = project_root / "benchmark_results.csv"
    py_path = project_root / "python_benchmark_results.csv"

    if not cpp_path.exists():
        print(f"Missing: {cpp_path}")
        print("Run the C++ benchmark first: ./orderbook --benchmark")
        sys.exit(1)

    if not py_path.exists():
        print(f"Missing: {py_path}")
        print("Run the Python benchmark first: python python/benchmark.py")
        sys.exit(1)

    cpp_latencies = load_latencies(str(cpp_path))
    py_latencies = load_latencies(str(py_path))

    cpp_arr = np.array(cpp_latencies)
    py_arr = np.array(py_latencies)

    # Cap display at p99 to avoid outlier distortion
    cpp_cap = np.percentile(cpp_arr, 99)
    py_cap = np.percentile(py_arr, 99)

    fig, axes = plt.subplots(1, 2, figsize=(14, 5))

    axes[0].hist(cpp_arr[cpp_arr <= cpp_cap], bins=100, alpha=0.8, color="#2563eb")
    axes[0].set_title("C++ Latency Distribution (up to p99)")
    axes[0].set_xlabel("Latency (ns)")
    axes[0].set_ylabel("Count")
    axes[0].axvline(np.median(cpp_arr), color="red", linestyle="--", label=f"median: {np.median(cpp_arr):.0f} ns")
    axes[0].legend()

    axes[1].hist(py_arr[py_arr <= py_cap], bins=100, alpha=0.8, color="#dc2626")
    axes[1].set_title("Python Latency Distribution (up to p99)")
    axes[1].set_xlabel("Latency (ns)")
    axes[1].set_ylabel("Count")
    axes[1].axvline(np.median(py_arr), color="blue", linestyle="--", label=f"median: {np.median(py_arr):.0f} ns")
    axes[1].legend()

    plt.tight_layout()
    output_path = project_root / "latency_comparison.png"
    plt.savefig(str(output_path), dpi=150)
    print(f"Chart saved to {output_path}")

    # Summary table
    speedup = np.mean(py_arr) / np.mean(cpp_arr)
    print(f"\n{'Metric':<20} {'C++ (ns)':<15} {'Python (ns)':<15} {'Speedup':<10}")
    print("-" * 60)
    print(f"{'Average':<20} {np.mean(cpp_arr):<15.0f} {np.mean(py_arr):<15.0f} {speedup:<10.1f}x")
    print(f"{'Median (p50)':<20} {np.median(cpp_arr):<15.0f} {np.median(py_arr):<15.0f} {np.median(py_arr)/np.median(cpp_arr):<10.1f}x")
    print(f"{'p95':<20} {np.percentile(cpp_arr, 95):<15.0f} {np.percentile(py_arr, 95):<15.0f} {np.percentile(py_arr, 95)/np.percentile(cpp_arr, 95):<10.1f}x")
    print(f"{'p99':<20} {np.percentile(cpp_arr, 99):<15.0f} {np.percentile(py_arr, 99):<15.0f} {np.percentile(py_arr, 99)/np.percentile(cpp_arr, 99):<10.1f}x")


if __name__ == "__main__":
    main()
