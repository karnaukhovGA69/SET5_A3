import argparse
import csv
from pathlib import Path

import matplotlib.pyplot as plt


def setup_russian_font():
    plt.rcParams["axes.unicode_minus"] = False

    preferred = ["DejaVu Sans", "Arial", "Helvetica", "Times New Roman"]
    for f in preferred:
        try:
            plt.rcParams["font.family"] = f
            return
        except Exception:
            pass


def read_csv(csv_path: Path):
    rows = []
    with csv_path.open("r", newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        required = {"frac", "mean_exact", "mean_est", "std_est"}
        if not required.issubset(set(reader.fieldnames or [])):
            raise ValueError(
                f"CSV должен содержать колонки: {sorted(required)}. "
                f"Найдено: {reader.fieldnames}"
            )
        for r in reader:
            rows.append({
                "frac": float(r["frac"]),
                "mean_exact": float(r["mean_exact"]),
                "mean_est": float(r["mean_est"]),
                "std_est": float(r["std_est"]),
            })
    rows.sort(key=lambda x: x["frac"])
    return rows


setup_russian_font()

parser = argparse.ArgumentParser(description="Построение графиков по результатам HyperLogLog")
parser.add_argument("--csv", type=str, default="hll_results.csv",
                    help="CSV файл (по умолчанию: hll_results.csv рядом со скриптом).")
parser.add_argument("--out", type=str, default="hll_plots.png",
                    help="PNG файл (по умолчанию: hll_plots.png рядом со скриптом).")
parser.add_argument("--N", type=int, default=0,
                    help="Если N>0, ось X будет t = frac*N (размер префикса). Иначе доля потока.")
args = parser.parse_args()

script_dir = Path(__file__).resolve().parent

csv_path = Path(args.csv)
if not csv_path.is_absolute():
    csv_path = script_dir / csv_path

out_path = Path(args.out)
if not out_path.is_absolute():
    out_path = script_dir / out_path

data = read_csv(csv_path)

fracs = [r["frac"] for r in data]
exact = [r["mean_exact"] for r in data]
est = [r["mean_est"] for r in data]
sigma = [r["std_est"] for r in data]

if args.N and args.N > 0:
    x = [f * args.N for f in fracs]
    x_label = "Размер префикса потока (t)"
else:
    x = fracs
    x_label = "Доля потока (t)"

plt.figure(figsize=(16, 6))

ax1 = plt.subplot(1, 2, 1)
ax1.plot(x, exact, linestyle="--", linewidth=2, label="Точное значение (F0)")
ax1.plot(x, est, linewidth=2, label="Оценка HLL (E(Nt))")
ax1.set_title("Оценка vs точное число уникальных элементов")
ax1.set_xlabel(x_label)
ax1.set_ylabel("Число уникальных элементов")
ax1.grid(True, linestyle=":", linewidth=0.8)
ax1.legend()

ax2 = plt.subplot(1, 2, 2)
ax2.plot(x, est, linewidth=2, label="Средняя оценка E(Nt)")
lower = [e - s for e, s in zip(est, sigma)]
upper = [e + s for e, s in zip(est, sigma)]
ax2.fill_between(x, lower, upper, alpha=0.25, label="Неопределённость (±σ)")
ax2.plot(x, exact, linestyle="--", linewidth=1.8, label="Точное значение (F0)")
ax2.set_title("Неопределённость оценки")
ax2.set_xlabel(x_label)
ax2.set_ylabel("Оценка мощности множества")
ax2.grid(True, linestyle=":", linewidth=0.8)
ax2.legend()

plt.tight_layout()
plt.savefig(out_path, dpi=200)
print(f"Сохранено: {out_path}")


