# 线性回归案例｜Linear regression example

[简体中文](#zh-cn) · [English](#en)

<a id="zh-cn"></a>

## 简体中文

本案例用 $y=2x-1$ 生成 $x=-5,-4,\ldots,5$ 上的 11 个合成参考值，并用 $y=kx+b$ 作为待评估模型。`setup.txt` 对斜率 $k$ 和截距 $b$ 均采用 $[-6,6]$ 的采样范围，共运行 10,000 次。保留 `NSE > 0.5` 的样本，输出 5%、50%、95% 分位数。5% 和 95% 分位数构成逐点 90% GLUE 预测区间，表示给定本案例设置的加权样本分布。

### 运行

在仓库根目录按[构建说明](../../README.md#zh-cn)编译，运行对应命令。

```powershell
.\build\Release\glue.exe examples/linear_regression/setup.txt results/linear-regression 42
```

```sh
./build/glue examples/linear_regression/setup.txt results/linear-regression 42
```

`setup.txt` 按固定顺序读取。前四行的数值依次是模拟次数、参数个数、NSE 阈值和预测区间百分数。接下来是三个表头词元、两行「参数名 下限 上限」（先斜率，后截距）、一个参考值表头词元，以及按 $x$ 升序排列的 11 个值。各表头词元内部无空格，合法阈值范围为 $[0,1)$，区间百分数范围为 $(0,100]$。

| 文件 | 内容 |
| --- | --- |
| `output.txt` | 制表符分隔，每次模拟一行，包含 `k`、`b`、`NSE` 和 11 个模拟值 `y_-5` 至 `y_5`。 |
| `prediction_quantiles.tsv` | 每个 $x$ 一行，包含 `x`、`observed`（合成参考值）、`lower`、`median`、`upper`。 |

### 可选绘图

在装有 Matplotlib 的 Python 3 环境中，从仓库根目录运行以下命令。脚本在结果目录生成 `ScatterPlot0.png`、`ScatterPlot1.png` 和 `bound.png`。修改了输入的 NSE 阈值时，使用 `--threshold` 把同一数值传给脚本。

```sh
python -m pip install matplotlib
python examples/linear_regression/plot.py results/linear-regression --threshold 0.5
```

阅读 [CSDN 原文](https://blog.csdn.net/weixin_43012724/article/details/124132552) 时，案例的实际参数范围见 `setup.txt` 的 `[-6,6]`。博客参数表给出过 `[-4,4]`。

<a id="en"></a>

## English

This example generates 11 synthetic reference values from $y=2x-1$ at $x=-5,-4,\ldots,5$. It evaluates the model $y=kx+b$ over 10,000 samples, with bounds of $[-6,6]$ for both slope $k$ and intercept $b$. It retains runs with `NSE > 0.5` and reports the 5th, 50th, and 95th percentiles. The 5th and 95th percentiles form a pointwise 90% GLUE prediction interval for the weighted ensemble under these settings.

### Run

Build from the repository root using the [build instructions](../../README.md#en), then run the command for your platform.

```powershell
.\build\Release\glue.exe examples/linear_regression/setup.txt results/linear-regression 42
```

```sh
./build/glue examples/linear_regression/setup.txt results/linear-regression 42
```

`setup.txt` uses a fixed field order. The first four values specify the number of simulations, number of parameters, NSE threshold, and prediction interval percentage. Then come three column heading tokens, two rows of `parameter_name lower_bound upper_bound` (slope first, intercept second), one reference-value heading token, and 11 values in ascending $x$ order. Heading tokens contain no spaces. The threshold must be in $[0,1)$ and the interval percentage in $(0,100]$.

| File | Contents |
| --- | --- |
| `output.txt` | Tab-separated records, one per run, with `k`, `b`, `NSE`, and the 11 predictions `y_-5` through `y_5`. |
| `prediction_quantiles.tsv` | One row per $x$ with `x`, `observed` (synthetic reference value), `lower`, `median`, and `upper`. |

### Optional plots

Run these commands from the repository root in a Python 3 environment with Matplotlib. The script writes `ScatterPlot0.png`, `ScatterPlot1.png`, and `bound.png` to the results directory. If you change the input NSE threshold, pass the same value with `--threshold`.

```sh
python -m pip install matplotlib
python examples/linear_regression/plot.py results/linear-regression --threshold 0.5
```

The example uses the bounds of `[-6,6]` from the original `setup.txt`. The parameter summary in the [CSDN article](https://blog.csdn.net/weixin_43012724/article/details/124132552) lists `[-4,4]`.
