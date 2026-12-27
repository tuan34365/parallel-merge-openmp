#!/usr/bin/env python3
"""scripts/plot.py  (Người 3)

Vẽ mọi biểu đồ cho báo cáo từ results/summary/*.csv (và results/raw/*.csv cho boxplot),
ghi vào results/figures/<problem>_<loai-bieu-do>_<dist>.png (mục 7.4). Không có số nào nhập tay.

Cách dùng:  python scripts/plot.py [--root results] [--dpi 200]

Các loại biểu đồ:
  <p>_time-size_<dist>     thời gian (median, thanh lỗi Q1–Q3) theo kích thước, trục log–log  (D1, M1, S1)
  <p>_speedup_<dist>       speedup theo số luồng (thanh lỗi: T_seq/Q3 tới T_seq/Q1), kèm đường
                           lý tưởng S = p; merge nearly_sorted kèm cận 2p/(p+1) của v1      (D2, M2, S2)
  <p>_efficiency_<dist>    efficiency theo số luồng                                         (D2, M2, S2)
  <p>_boxplot_<dist>       phân bố R lần đo theo số luồng (độ phân tán)                    (D2, M2, S2)
  <p>_bandwidth_<dist>     băng thông hiệu dụng GB/s theo số luồng                          (D2, M2)
  merge_loadbalance_<dist> số phần tử và thời gian từng luồng, v1 (naive) so với v2 (path)  (M2, p = L)
  sort_cutoff_random       thời gian ms_par theo cutoff                                     (S3)
Đường dọc nét đứt đánh dấu số lõi vật lý và số luồng logic L đọc từ env.json.
"""
import argparse
import json
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402
import pandas as pd  # noqa: E402

# Bảng màu phân loại cố định (đã kiểm tra tách biệt cho người mù màu); mỗi thuật toán
# luôn giữ một màu và một kiểu điểm trên mọi hình, kể cả khi in đen trắng.
C1, C2, C3, C4 = "#2a78d6", "#eb6834", "#1baf7a", "#eda100"
INK, INK2, GRID, AXIS = "#0b0b0b", "#52514e", "#e1e0d9", "#c3c2b7"
STYLE = {
    ("dot", "seq"): (C1, "o", "-", "seq (tuần tự)"),
    ("dot", "reduction"): (C2, "s", "-", "reduction"),
    ("dot", "partial"): (C3, "^", "--", "partial (không padding)"),
    ("dot", "partial_pad"): (C4, "D", "-.", "partial_pad (padding 64 B)"),
    ("merge", "seq"): (C1, "o", "-", "seq (tuần tự)"),
    ("merge", "naive"): (C2, "s", "--", "v1: chia theo A"),
    ("merge", "path"): (C3, "^", "-", "v2: Merge Path"),
    ("sort", "ms_seq"): (C1, "o", "-", "ms_seq (tuần tự)"),
    ("sort", "ms_par"): (C2, "s", "-", "ms_par (OpenMP task)"),
    ("sort", "std_sort"): (C3, "^", "--", "std::sort"),
}
SIZE_TAG = {"dot": "D1", "merge": "M1", "sort": "S1"}
THREAD_TAG = {"dot": "D2", "merge": "M2", "sort": "S2"}
# Tên phân phối giữ nguyên tiếng Anh như trong code và CSV (không dịch).
DIST_VI = {"random": "random", "nearly_sorted": "nearly_sorted", "dup_heavy": "dup_heavy"}

plt.rcParams.update({
    "figure.figsize": (6.4, 4.0), "figure.facecolor": "white", "axes.facecolor": "white",
    "axes.edgecolor": AXIS, "axes.labelcolor": INK, "axes.titlesize": 11, "axes.labelsize": 10,
    "axes.spines.top": False, "axes.spines.right": False, "axes.grid": True,
    "grid.color": GRID, "grid.linewidth": 0.6, "xtick.color": INK2, "ytick.color": INK2,
    "legend.frameon": False, "legend.fontsize": 9, "lines.linewidth": 2, "lines.markersize": 6,
    "font.family": "DejaVu Sans",
})


def fmt_n(v):
    v = float(v)
    e = int(np.floor(np.log10(v))) if v > 0 else 0
    mant = v / 10 ** e
    return f"{mant:g}e{e}" if v >= 1e4 else f"{int(v)}"


def style(problem, algo):
    return STYLE.get((problem, algo), (INK2, "x", ":", algo))


def save(fig, path, made):
    fig.tight_layout()
    fig.savefig(path, dpi=ARGS.dpi)
    plt.close(fig)
    made.append(path)


def mark_cores(ax, env):
    phys, logi = env.get("physical_cores"), env.get("logical_cores")
    marks = {}
    if phys:
        marks.setdefault(phys, []).append("lõi vật lý")
    if logi:
        marks.setdefault(logi, []).append("L")
    for k, (v, labs) in enumerate(sorted(marks.items())):
        ax.axvline(v, color=AXIS, lw=1, ls=":", zorder=0)
        ax.annotate(" = ".join(labs) + f" = {v}", (v, 1), xycoords=("data", "axes fraction"),
                    xytext=(3, -12 - 11 * k), textcoords="offset points", fontsize=8, color=INK2)


ALGO_ORDER = [a for (_, a) in STYLE]


def by_algo(g):
    """Duyệt các thuật toán theo thứ tự cố định (tuần tự trước) để chú giải luôn giống nhau."""
    algos = sorted(g["algo"].unique(), key=lambda a: ALGO_ORDER.index(a) if a in ALGO_ORDER else 99)
    for a in algos:
        yield a, g[g["algo"] == a]


def thread_axis(ax, threads):
    ax.set_xscale("log", base=2)
    ax.set_xticks(threads)
    ax.set_xticklabels([str(t) for t in threads])
    ax.set_xlabel("Số luồng p")


def cfg_text(df):
    n = df["n"].iloc[0]
    m = df["m"].iloc[0]
    return f"n = {fmt_n(n)}" + (f", m = {fmt_n(m)}" if df["problem"].iloc[0] == "merge" else "")


# ------------------------------------------------------------------ từng loại hình
def plot_time_size(s, problem, env, out, made):
    d = s[s["tag"] == SIZE_TAG[problem]]
    for dist, g in d.groupby("dist"):
        fig, ax = plt.subplots()
        for algo, h in by_algo(g):
            if problem == "sort" and algo == "ms_par":
                h = h[h["m"] == h["m"].mode().iloc[0]]  # một cutoff (mặc định 16384)
            h = h.sort_values("n")
            c, mk, ls, lab = style(problem, algo)
            yerr = [h["median_ms"] - h["q1_ms"], h["q3_ms"] - h["median_ms"]]
            ax.errorbar(h["n"], h["median_ms"], yerr=yerr, color=c, marker=mk, ls=ls, label=lab,
                        capsize=3, elinewidth=1)
        ax.set_xscale("log"); ax.set_yscale("log")
        ax.set_xlabel("Kích thước n" + (" (= m)" if problem == "merge" else ""))
        ax.set_ylabel("Thời gian median (ms), log")
        p = g["threads"].max()
        ax.set_title(f"{problem}: thời gian theo kích thước - {DIST_VI.get(dist, dist)}, p = {p}")
        ax.legend()
        save(fig, os.path.join(out, f"{problem}_time-size_{dist}.png"), made)


def plot_vs_threads(s, problem, env, out, made, col, ylabel, fname, title, ideal=None):
    d = s[s["tag"] == THREAD_TAG[problem]]
    for dist, g in d.groupby("dist"):
        threads = sorted(g["threads"].unique())
        if len(threads) < 2:
            continue
        fig, ax = plt.subplots()
        top = 0.0
        for algo, h in by_algo(g):
            h = h.sort_values("threads")
            if h[col].isna().all() or (len(h) == 1 and col in ("speedup", "efficiency")):
                continue  # bản tuần tự chỉ có p = 1: không vẽ đường speedup
            c, mk, ls, lab = style(problem, algo)
            if col == "speedup":
                # S = T_seq / T_par: Q1, Q3 của T_par cho hai đầu thanh lỗi của S
                lo, hi = h[col] * h["median_ms"] / h["q3_ms"], h[col] * h["median_ms"] / h["q1_ms"]
                ax.errorbar(h["threads"], h[col], yerr=[h[col] - lo, hi - h[col]], color=c, marker=mk, ls=ls,
                            label=lab, capsize=3, elinewidth=1)
                top = max(top, hi.max())
            else:
                ax.plot(h["threads"], h[col], color=c, marker=mk, ls=ls, label=lab)
        if ideal == "linear":
            ax.plot(threads, threads, color=INK2, lw=1, ls=(0, (4, 3)), label="lý tưởng S = p")
            if problem == "merge" and dist == "nearly_sorted":
                ax.plot(threads, [2 * t / (t + 1) for t in threads], color=C2, lw=1, ls=":",
                        label="cận của v1: 2p/(p+1)")
        elif ideal == "one":
            ax.axhline(1.0, color=INK2, lw=1, ls=(0, (4, 3)), label="lý tưởng E = 1")
        thread_axis(ax, threads)
        mark_cores(ax, env)
        ax.set_ylabel(ylabel)
        ax.set_ylim(bottom=0)
        if ideal == "linear":   # cắt trục theo số đo, nếu không đường S = p ép các đường đo xuống sát trục hoành
            ax.set_ylim(top=min(1.05 * max(threads), 1.5 * top))
        ax.set_title(f"{problem}: {title} - {DIST_VI.get(dist, dist)}, {cfg_text(g)}")
        ax.legend()
        save(fig, os.path.join(out, f"{problem}_{fname}_{dist}.png"), made)


def plot_boxplot(raw, problem, out, made):
    d = raw[(raw["tag"] == THREAD_TAG[problem]) & (raw["correct"] == 1)].copy()
    if d.empty:
        return
    d["value_ms"] = d["t_partition_ms"] + d["t_compute_ms"]
    for dist, g in d.groupby("dist"):
        algos = [a for a, h in by_algo(g) if h["threads"].nunique() > 1]
        if not algos:
            continue
        fig, axes = plt.subplots(1, len(algos), figsize=(max(6.4, 3.4 * len(algos)), 3.8), squeeze=False)
        for ax, algo in zip(axes[0], algos):
            h = g[g["algo"] == algo]
            threads = sorted(h["threads"].unique())
            data = [h[h["threads"] == t]["value_ms"].values for t in threads]
            c, _, _, lab = style(problem, algo)
            bp = ax.boxplot(data, patch_artist=True, widths=0.55,
                            medianprops={"color": INK, "lw": 1.5}, flierprops={"marker": "o", "ms": 4})
            ax.set_xticks(range(1, len(threads) + 1))
            ax.set_xticklabels([str(t) for t in threads])
            for b in bp["boxes"]:
                b.set_facecolor(c); b.set_alpha(0.55); b.set_edgecolor(c)
            ax.set_title(lab, fontsize=10)
            ax.set_xlabel("Số luồng p")
        axes[0][0].set_ylabel("Thời gian (ms)")
        fig.suptitle(f"{problem}: phân bố {d['run'].max()} lần đo - {DIST_VI.get(dist, dist)}, {cfg_text(g)}",
                     fontsize=11)
        save(fig, os.path.join(out, f"{problem}_boxplot_{dist}.png"), made)


def plot_loadbalance(lb, env, out, made):
    d = lb[lb["tag"] == "M2"]
    if d.empty:
        return
    L = env.get("logical_cores")
    for dist, g in d.groupby("dist"):
        avail = sorted(g["threads"].unique())
        p = L if L in avail else max([t for t in avail if not L or t <= L] or avail)
        g = g[g["threads"] == p]
        # median qua các lần đo, theo từng thread_id
        med = g.groupby(["algo", "thread_id"]).agg(elems=("elems", "median"),
                                                     time_ms=("time_ms", "median")).reset_index()
        algos = [a for a in ["naive", "path"] if a in med["algo"].values]
        fig, axes = plt.subplots(1, 2, figsize=(10, 3.8))
        width = 0.8 / max(len(algos), 1)
        for k, algo in enumerate(algos):
            h = med[med["algo"] == algo].sort_values("thread_id")
            c, _, _, lab = style("merge", algo)
            x = h["thread_id"].values + (k - (len(algos) - 1) / 2) * width
            axes[0].bar(x, h["elems"] / 1e6, width=width * 0.92, color=c, label=lab)
            axes[1].bar(x, h["time_ms"], width=width * 0.92, color=c, label=lab)
        for ax, yl in zip(axes, ["Số phần tử trộn (triệu)", "Thời gian trộn của luồng (ms)"]):
            ax.set_xlabel("Chỉ số luồng (thread_id)")
            ax.set_ylabel(yl)
            ax.grid(axis="x", visible=False)
            ax.set_xticks(range(int(p)))
        fig.legend(*axes[0].get_legend_handles_labels(), loc="upper right", ncol=len(algos))
        fig.suptitle(f"merge: cân bằng tải v1 và v2 - {DIST_VI.get(dist, dist)}, p = {p}, "
                     f"n = m = {fmt_n(g['n'].iloc[0])}", fontsize=11, x=0.02, ha="left")
        save(fig, os.path.join(out, f"merge_loadbalance_{dist}.png"), made)


def plot_cutoff(s, out, made):
    d = s[(s["tag"] == "S3") & (s["algo"] == "ms_par")].sort_values("m")
    if d.empty:
        return
    for dist, g in d.groupby("dist"):
        fig, ax = plt.subplots()
        labels = [str(int(c)) for c in g["m"]]
        yerr = [g["median_ms"] - g["q1_ms"], g["q3_ms"] - g["median_ms"]]
        ax.bar(labels, g["median_ms"], color=C2, width=0.55, yerr=yerr, capsize=4,
               error_kw={"elinewidth": 1, "ecolor": INK2})
        for i, v in enumerate(g["median_ms"]):
            ax.annotate(f"{v:.1f}", (i, v), xytext=(0, 4), textcoords="offset points",
                        ha="center", fontsize=8, color=INK)
        ax.set_xlabel("Cutoff (số phần tử chuyển sang sắp xếp tuần tự)")
        ax.set_ylabel("Thời gian median (ms)")
        ax.grid(axis="x", visible=False)
        ax.set_title(f"sort: ms_par theo cutoff - {DIST_VI.get(dist, dist)}, n = {fmt_n(g['n'].iloc[0])}, "
                     f"p = {g['threads'].iloc[0]}")
        save(fig, os.path.join(out, f"sort_cutoff_{dist}.png"), made)


def main():
    global ARGS
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", default="results")
    ap.add_argument("--dpi", type=int, default=200)
    ARGS = ap.parse_args()
    summ, raw_dir = os.path.join(ARGS.root, "summary"), os.path.join(ARGS.root, "raw")
    out = os.path.join(ARGS.root, "figures")
    os.makedirs(out, exist_ok=True)
    env = {}
    env_path = os.path.join(ARGS.root, "env.json")
    if os.path.exists(env_path):
        with open(env_path, encoding="utf-8") as f:
            env = json.load(f)

    made = []
    for problem in ["dot", "merge", "sort"]:
        sp = os.path.join(summ, f"{problem}_summary.csv")
        if not os.path.exists(sp):
            continue
        s = pd.read_csv(sp)
        plot_time_size(s, problem, env, out, made)
        plot_vs_threads(s, problem, env, out, made, "speedup", "Speedup S = T_seq / T_par", "speedup", "speedup", "linear")
        plot_vs_threads(s, problem, env, out, made, "efficiency", "Efficiency E = S / p", "efficiency", "efficiency", "one")
        if problem in ("dot", "merge"):
            plot_vs_threads(s, problem, env, out, made, "gbps", "Băng thông hiệu dụng (GB/s)", "bandwidth", "băng thông hiệu dụng")
        if problem == "sort":
            plot_cutoff(s, out, made)
        rp = os.path.join(raw_dir, f"{problem}.csv")
        if os.path.exists(rp):
            plot_boxplot(pd.read_csv(rp), problem, out, made)
    lbp = os.path.join(raw_dir, "loadbalance.csv")
    if os.path.exists(lbp):
        plot_loadbalance(pd.read_csv(lbp), env, out, made)
    print(f"plot: da ve {len(made)} hinh vao {out}")
    for p in made:
        print("  " + os.path.basename(p))


if __name__ == "__main__":
    main()
