// 版权所有 (c) 2022 卢家波，采用 MIT 许可证。
// Copyright (c) 2022 Jiabo Lu, licensed under the MIT License.

#include "GLUE.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

void GLUE::estimate(const std::filesystem::path& setupFile,
                    const std::filesystem::path& outputDir,
                    std::uint64_t seed)
{
    const Settings settings = setup(setupFile);
    std::mt19937_64 random(seed);
    const auto simulations = run(settings, random);
    const auto quantiles = analysis(settings, simulations);
    save(outputDir, settings, simulations, quantiles);
}

GLUE::Settings GLUE::setup(const std::filesystem::path& setupFile)
{
    std::ifstream input(setupFile);
    if (!input)
    {
        throw std::runtime_error("无法打开设置文件 / Could not open the setup file");
    }

    Settings settings{};
    std::string label;
    int suppliedParameterCount;
    double confidencePercent;
    if (!(input >> label >> settings.simulationCount >> label >> suppliedParameterCount
                >> label >> settings.threshold >> label >> confidencePercent))
    {
        throw std::runtime_error("设置文件的前四项格式无效 / Invalid first four settings");
    }
    if (settings.simulationCount <= 0 || suppliedParameterCount != parameterCount)
    {
        throw std::runtime_error("模拟次数须大于零，参数数目须为 2 / Use a positive simulation count and two parameters");
    }
    if (!std::isfinite(settings.threshold) || settings.threshold < 0.0 || settings.threshold >= 1.0)
    {
        throw std::runtime_error("NSE 阈值须在 [0, 1) 内 / The NSE threshold must be in [0, 1)");
    }
    if (!std::isfinite(confidencePercent) || confidencePercent <= 0.0 || confidencePercent > 100.0)
    {
        throw std::runtime_error("区间水平须在 (0, 100] 内 / The interval level must be in (0, 100]");
    }
    settings.confidenceLevel = confidencePercent / 100.0;

    // 仅按位置解析标签，因此原中文设置文件与英文标签均可使用。
    // Labels are read by position, so both the original Chinese setup and English labels work.
    input >> label >> label >> label;
    for (std::size_t i = 0; i < parameterCount; ++i)
    {
        double& lower = settings.lower[i];
        double& upper = settings.upper[i];
        if (!(input >> settings.parameterNames[i] >> lower >> upper)
            || !std::isfinite(lower) || !std::isfinite(upper) || lower >= upper
            || !std::isfinite(upper - lower))
        {
            throw std::runtime_error("参数范围须有限且严格递增 / Provide finite, strictly increasing parameter bounds");
        }
    }

    input >> label;
    for (double& value : settings.observed)
    {
        if (!(input >> value) || !std::isfinite(value))
        {
            throw std::runtime_error("须提供 11 个有限观测值 / Provide exactly 11 finite observations");
        }
    }
    if ((input >> label) || !input.eof() || input.bad())
    {
        throw std::runtime_error("观测值后存在额外内容或读取错误 / Unexpected content or read error after the observations");
    }

    return settings;
}

std::vector<GLUE::Simulation> GLUE::run(const Settings& settings, std::mt19937_64& random)
{
    const auto& observed = settings.observed;
    const double observedMean = std::accumulate(observed.begin(), observed.end(), 0.0) / observed.size();
    double totalSumOfSquares = 0.0;
    for (const double value : observed)
    {
        const double difference = value - observedMean;
        totalSumOfSquares += difference * difference;
    }
    if (!std::isfinite(totalSumOfSquares) || totalSumOfSquares <= 0.0)
    {
        throw std::runtime_error("NSE 要求观测值的离差平方和为有限正值 / NSE needs a positive, finite observed sum of squares");
    }

    // 每个参数在各自的取值范围内独立均匀抽样。
    // Draw each parameter independently and uniformly from its own bounds.
    std::uniform_real_distribution<double> slope(settings.lower[0], settings.upper[0]);
    std::uniform_real_distribution<double> intercept(settings.lower[1], settings.upper[1]);
    std::vector<Simulation> simulations;
    simulations.reserve(settings.simulationCount);
    for (int i = 0; i < settings.simulationCount; ++i)
    {
        const Parameters parameters{slope(random), intercept(random)};
        const ModelValues values = callModel(parameters);
        double residualSumOfSquares = 0.0;
        for (std::size_t j = 0; j < observationCount; ++j)
        {
            const double residual = values[j] - observed[j];
            residualSumOfSquares += residual * residual;
        }
        const double nse = 1.0 - residualSumOfSquares / totalSumOfSquares;
        if (!std::isfinite(nse))
        {
            throw std::runtime_error("模型值或 NSE 超出数值范围 / The model values or NSE are outside the numerical range");
        }
        simulations.push_back({parameters, values, nse});
    }
    return simulations;
}

GLUE::ModelValues GLUE::callModel(const Parameters& parameters)
{
    ModelValues values{};
    for (std::size_t i = 0; i < values.size(); ++i)
    {
        const int x = firstX + static_cast<int>(i);
        values[i] = parameters[0] * x + parameters[1];
    }
    return values;
}

std::array<GLUE::Quantiles, GLUE::observationCount> GLUE::analysis(
    const Settings& settings, const std::vector<Simulation>& simulations)
{
    std::vector<const Simulation*> accepted;
    double scoreSum = 0.0;
    for (const auto& simulation : simulations)
    {
        if (simulation.nse > settings.threshold)
        {
            accepted.push_back(&simulation);
            scoreSum += simulation.nse;
        }
    }
    if (accepted.empty())
    {
        throw std::runtime_error("没有参数组通过 NSE 阈值 / No parameter sets passed the NSE threshold");
    }

    const double tail = (1.0 - settings.confidenceLevel) / 2.0;
    const Quantiles probabilities{tail, 0.5, 1.0 - tail};
    const double belowOne = std::nextafter(1.0, 0.0);
    std::array<Quantiles, observationCount> result{};
    std::vector<std::pair<double, double>> weightedValues;
    weightedValues.reserve(accepted.size());
    std::vector<double> cdf(accepted.size());
    for (std::size_t i = 0; i < observationCount; ++i)
    {
        // 每个横坐标独立排序，始终将同一次模拟的权重与预测值配对。
        // Sort each x independently, keeping each weight paired with its own prediction.
        weightedValues.clear();
        for (const Simulation* simulation : accepted)
        {
            weightedValues.emplace_back(simulation->values[i], simulation->nse / scoreSum);
        }
        std::sort(weightedValues.begin(), weightedValues.end());

        // 经验分布在每个排序点处包含该点的概率质量。
        // The empirical CDF includes the current prediction's weight at each sorted point.
        // 仅在最后一个点将累计概率置为 1，以便 100% 分位数返回最大预测值。
        // Reserve cumulative probability 1 for the last point so the 100% quantile is the maximum.
        double cumulativeWeight = 0.0;
        for (std::size_t j = 0; j < weightedValues.size(); ++j)
        {
            cumulativeWeight += weightedValues[j].second;
            cdf[j] = std::min(cumulativeWeight, belowOne);
        }
        cdf.back() = 1.0;

        // 选择累计概率首次达到目标概率的预测值。
        // Select the first prediction whose cumulative probability reaches the target.
        for (std::size_t j = 0; j < probabilities.size(); ++j)
        {
            const auto position = std::lower_bound(cdf.begin(), cdf.end(), probabilities[j]);
            result[i][j] = weightedValues[position - cdf.begin()].first;
        }
    }
    return result;
}

void GLUE::save(const std::filesystem::path& outputDir, const Settings& settings,
                const std::vector<Simulation>& simulations,
                const std::array<Quantiles, observationCount>& quantiles)
{
    std::filesystem::create_directories(outputDir);
    std::ofstream output(outputDir / "output.txt");
    std::ofstream prediction(outputDir / "prediction_quantiles.tsv");
    if (!output || !prediction)
    {
        throw std::runtime_error("无法打开输出文件 / Could not open the output files");
    }

    const int precision = std::numeric_limits<double>::max_digits10;
    output << std::setprecision(precision);
    for (const auto& name : settings.parameterNames)
    {
        output << name << '\t';
    }
    output << "NSE";
    for (std::size_t i = 0; i < observationCount; ++i)
    {
        output << "\ty_" << firstX + static_cast<int>(i);
    }
    output << '\n';
    for (const auto& simulation : simulations)
    {
        output << simulation.parameters[0] << '\t' << simulation.parameters[1] << '\t' << simulation.nse;
        for (const double value : simulation.values)
        {
            output << '\t' << value;
        }
        output << '\n';
    }

    prediction << std::setprecision(precision);
    prediction << "x\tobserved\tlower\tmedian\tupper\n";
    for (std::size_t i = 0; i < observationCount; ++i)
    {
        const auto& limits = quantiles[i];
        prediction << firstX + static_cast<int>(i) << '\t' << settings.observed[i]
                   << '\t' << limits[0] << '\t' << limits[1] << '\t' << limits[2] << '\n';
    }

    output.close();
    prediction.close();
    if (!output || !prediction)
    {
        throw std::runtime_error("写入输出文件失败 / Could not finish writing the output files");
    }
}
