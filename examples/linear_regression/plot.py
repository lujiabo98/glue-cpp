"""绘制线性回归案例的 GLUE 诊断图。 / Plot GLUE diagnostics for the linear regression example."""

import argparse
import csv
import math
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(
        description="从 GLUE 输出生成三张 PNG 图。 / Generate three PNG plots from GLUE output."
    )
    parser.add_argument(
        "output_dir", type=Path,
        help="包含 output.txt 与 prediction_quantiles.tsv 的目录。 / Directory containing both GLUE output files.",
    )
    parser.add_argument(
        "--threshold", type=float, default=0.5,
        help="与案例输入一致的 NSE 阈值。 / NSE threshold from the example setup (default: %(default)s).",
    )
    args = parser.parse_args()
    if not math.isfinite(args.threshold):
        parser.error("NSE 阈值必须为有限数。 / The NSE threshold must be finite.")

    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        from matplotlib import font_manager
    except ImportError:
        parser.error("请先运行 python -m pip install matplotlib。 / Run python -m pip install matplotlib first.")

    try:
        with (args.output_dir / "output.txt").open(encoding="utf-8-sig", newline="") as stream:
            runs = [
                (float(row["k"]), float(row["b"]), float(row["NSE"]))
                for row in csv.DictReader(stream, delimiter="\t")
            ]
        with (args.output_dir / "prediction_quantiles.tsv").open(encoding="utf-8-sig", newline="") as stream:
            predictions = [
                tuple(float(row[name]) for name in ("x", "observed", "lower", "median", "upper"))
                for row in csv.DictReader(stream, delimiter="\t")
            ]
    except (OSError, KeyError, TypeError, ValueError) as error:
        parser.error(f"无法读取 GLUE 输出。 / Could not read GLUE output. {error}")

    accepted = [run for run in runs if run[2] > args.threshold]
    if not accepted:
        parser.error("没有通过 NSE 阈值的模拟。 / No runs exceed the NSE threshold.")
    if not predictions:
        parser.error("预测分位数文件没有数据行。 / The prediction quantile file has no data rows.")

    installed_fonts = {font.name for font in font_manager.fontManager.ttflist}
    chinese_font = next(
        (name for name in ("Noto Sans CJK SC", "Microsoft YaHei", "PingFang SC", "SimHei") if name in installed_fonts),
        None,
    )
    if chinese_font:
        plt.rcParams.update({"font.family": chinese_font, "axes.unicode_minus": False})

    def label(chinese, english):
        return f"{chinese} / {english}" if chinese_font else english

    best_run = max(accepted, key=lambda run: run[2])
    slopes, intercepts, scores = zip(*accepted)
    for index, (name, values) in enumerate(zip(("k", "b"), (slopes, intercepts))):
        figure, axes = plt.subplots(constrained_layout=True)
        axes.scatter(values, scores, s=9, alpha=0.45, label=label("通过阈值的模拟", "Behavioral runs"))
        axes.scatter(
            best_run[index], best_run[2], marker="*", s=95, color="tab:red",
            label=label("最高 NSE", "Highest NSE"),
        )
        axes.set(xlabel=name, ylabel="NSE")
        axes.legend()
        figure.savefig(args.output_dir / f"ScatterPlot{index}.png", dpi=150)
        plt.close(figure)

    x, observed, lower, median, upper = zip(*predictions)
    figure, axes = plt.subplots(constrained_layout=True)
    axes.fill_between(x, lower, upper, alpha=0.25, label=label("GLUE 预测区间", "GLUE prediction limits"))
    axes.plot(x, median, label=label("加权中位数", "Weighted median"))
    axes.scatter(x, observed, s=24, color="tab:red", label=label("合成观测值", "Synthetic observations"))
    axes.set(xlabel="x", ylabel="y")
    axes.legend()
    figure.savefig(args.output_dir / "bound.png", dpi=150)
    plt.close(figure)


if __name__ == "__main__":
    main()
