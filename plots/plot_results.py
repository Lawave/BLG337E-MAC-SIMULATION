import csv
import matplotlib.pyplot as plt
from pathlib import Path

PROJECT_DIR = Path(__file__).resolve().parent.parent
CSV_PATH = PROJECT_DIR / "results" / "results.csv"

with open(CSV_PATH, "r") as file:
    reader = csv.DictReader(file)
    results = list(reader)


traffic_levels = ["Low", "Medium", "High"]

aloha_results = [result for result in results if result["protocol"] == "ALOHA"]
tdma_results = [result for result in results if result["protocol"] == "TDMA"]

aloha_throughput = [float(result["throughput_mbps"]) for result in aloha_results]
tdma_throughput = [float(result["throughput_mbps"])for result in tdma_results]

def plot_comparison(column, ylabel, title, filename):

    aloha_values = [float(result[column]) if result[column] != "N/A" else float("nan")for result in aloha_results]

    tdma_values = [float(result[column]) if result[column] != "N/A" else float("nan") for result in tdma_results]

    plt.figure(figsize=(8, 5))

    plt.plot(
        traffic_levels,
        aloha_values,
        marker="o",
        label="Slotted ALOHA"
    )

    plt.plot(
        traffic_levels,
        tdma_values,
        marker="s",
        label="Priority-Based TDMA"
    )

    plt.xlabel("Traffic Level")
    plt.ylabel(ylabel)
    plt.title(title)
    if column == "max_crane_delay_ms":
        plt.yscale("log")

        plt.axhline(
            y=15,
            color="red",
            linestyle="--",
            label="15 ms Deadline"
        )



    plt.legend()
    plt.grid(True)
    if column in ["max_crane_delay_ms", "crane_late"]:
        plt.text(
            1, 0.5,
            "ALOHA: N/A",
            transform=plt.gca().get_xaxis_transform(),
            ha="center",
            color="black",
            fontsize=9
        )
    plt.tight_layout()

    plt.savefig(
        PROJECT_DIR / "plots" / filename,
        dpi=300
    )

    plt.close()

plot_comparison(
    "throughput_mbps",
    "Throughput (Mbps)",
    "Throughput Comparison",
    "throughput.png"
)

plot_comparison(
    "loss_pct",
    "Packet Loss (%)",
    "Packet Loss Comparison",
    "packet_loss.png"
)

plot_comparison(
    "collision_slots",
    "Collision Slots",
    "Collision Comparison",
    "collisions.png"
)

plot_comparison(
    "avg_delay_ms",
    "Average Delay (ms)",
    "Average Delay Comparison",
    "average_delay.png"
)

plot_comparison(
    "max_crane_delay_ms",
    "Maximum Crane Delay (ms)",
    "Maximum Crane Delay Comparison",
    "crane_delay.png"
)

plot_comparison(
    "crane_late",
    "Late Crane Deliveries",
    "Late Crane Deliveries Comparison",
    "crane_late.png"
)