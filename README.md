# GLUE in C++｜GLUE 算法的 C++ 实现

[简体中文](#zh-cn) · [English](#en)

<a id="zh-cn"></a>

## 简体中文

普适似然不确定性估计（GLUE）通过蒙特卡洛采样、模型运行和似然加权，估计选定模型和评分规则下的预测不确定性。本仓库提供卢家波于 2022 年编写的 C++ 实现，并用合成数据演示线性模型 $y=kx+b$ 的参数筛选和预测分位数计算。[CSDN 原文｜【算法】06 GLUE算法C++实现](https://blog.csdn.net/weixin_43012724/article/details/124132552)。

### 构建和运行

需要 CMake 3.15 或更新版本，以及支持 C++17 的编译器。主程序仅使用 C++ 标准库。

```sh
git clone https://github.com/lujiabo98/glue-cpp.git
cd glue-cpp
cmake -S . -B build
cmake --build build --config Release
```

Windows（Visual Studio 生成器）

```powershell
.\build\Release\glue.exe examples/linear_regression/setup.txt results/linear-regression 42
```

Linux 或 macOS（默认的单配置生成器）

```sh
./build/glue examples/linear_regression/setup.txt results/linear-regression 42
```

程序接受 `glue [配置文件 [输出目录 [随机种子]]]`。前两项分别默认为当前目录的 `setup.txt` 和当前目录。示例使用种子 `42`，在同一构建及标准库环境中可重复。运行结束后可查看 `output.txt` 和 `prediction_quantiles.tsv`。[线性回归案例、输入输出和可选绘图](examples/linear_regression/README.md)。

### 方法和引用

程序在指定范围内独立均匀抽取参数组，用 Nash–Sutcliffe 效率系数（NSE）评分，保留 `NSE > 阈值` 的样本并按 NSE 归一化权重。它在每个预测点对模拟值及其对应权重一起排序，从加权经验分布读取中位数和等尾分位数。预测带随参数范围、阈值、评分规则和样本变化。

本发布版修正了 2022 年源码中跨预测点复用排序后权重的问题，并按累计权重首次达到目标概率读取分位数。绘图由独立的 Python 脚本完成。

- 实现引用：卢家波，2022，《GLUE 算法 C++ 实现》。[原文](https://blog.csdn.net/weixin_43012724/article/details/124132552)
- 方法来源：Beven 与 Binley（1992），分布式模型率定和不确定性预测。[论文](https://doi.org/10.1002/hyp.3360060305)
- GLUE 应用：Freer、Beven 与 Ambroise（1996），径流预测不确定性和数据价值。[论文](https://doi.org/10.1029/95WR03723)

源码沿用 MIT 许可。[许可证](LICENSE)

<a id="en"></a>

## English

Generalized Likelihood Uncertainty Estimation (GLUE) uses Monte Carlo sampling, model runs, and likelihood weights to estimate predictive uncertainty under a chosen model and scoring rule. This repository contains Jiabo Lu's 2022 C++ implementation. The included example uses synthetic data for the linear model $y=kx+b$ to demonstrate parameter screening and prediction quantiles. [Original CSDN article in Chinese](https://blog.csdn.net/weixin_43012724/article/details/124132552).

### Build and run

Use CMake 3.15 or later and a C++17 compiler. The executable uses only the C++ standard library.

```sh
git clone https://github.com/lujiabo98/glue-cpp.git
cd glue-cpp
cmake -S . -B build
cmake --build build --config Release
```

Windows (Visual Studio generator)

```powershell
.\build\Release\glue.exe examples/linear_regression/setup.txt results/linear-regression 42
```

Linux or macOS (default single-configuration generator)

```sh
./build/glue examples/linear_regression/setup.txt results/linear-regression 42
```

The command accepts `glue [setup-file [output-directory [random-seed]]]`. The first two arguments default to `setup.txt` in the working directory and the working directory itself. The example uses seed `42` and is repeatable with the same build and standard library. It writes `output.txt` and `prediction_quantiles.tsv`. [Linear regression example, input and output formats, and optional plots](examples/linear_regression/README.md#en).

### Method and references

The program samples parameters independently and uniformly within their bounds. It scores each run with Nash–Sutcliffe efficiency (NSE), retains samples with `NSE > threshold`, and normalizes the retained NSE scores to obtain weights. For each prediction point it sorts the predictions together with their corresponding weights and reads the median and equal-tailed quantiles from the weighted empirical distribution. The resulting interval depends on the parameter bounds, threshold, scoring rule, and sample.

This release corrects the reuse of reordered weights across prediction points in the 2022 source. It reads each quantile at the first prediction whose cumulative weight reaches the target probability. Plotting runs in a separate Python script.

- Implementation: Lu, J. (2022). *Generalized Likelihood Uncertainty Estimation in C++*. [Original article](https://blog.csdn.net/weixin_43012724/article/details/124132552)
- Beven, K., & Binley, A. (1992). The future of distributed models: Model calibration and uncertainty prediction. *Hydrological Processes*, 6, 279–298. [Paper](https://doi.org/10.1002/hyp.3360060305)
- Freer, J., Beven, K., & Ambroise, B. (1996). Bayesian estimation of uncertainty in runoff prediction and the value of data: An application of the GLUE approach. *Water Resources Research*, 32, 2161–2173. [Paper](https://doi.org/10.1029/95WR03723)

The source code retains the MIT license. [License](LICENSE)
