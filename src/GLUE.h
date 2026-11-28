#pragma once

// 版权所有 (c) 2022 卢家波，采用 MIT 许可证。
// Copyright (c) 2022 Jiabo Lu, licensed under the MIT License.

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

class GLUE
{
public:
    void estimate(const std::filesystem::path& setupFile,
                  const std::filesystem::path& outputDir,
                  std::uint64_t seed);

private:
    // 线性案例按斜率、截距的顺序读取两个参数，横坐标为 -5 到 5 的整数。
    // The linear example reads slope and intercept in that order and uses integer x from -5 to 5.
    static constexpr int firstX = -5;
    static constexpr std::size_t parameterCount = 2;
    static constexpr std::size_t observationCount = 11;
    using Parameters = std::array<double, parameterCount>;
    using ModelValues = std::array<double, observationCount>;
    using Quantiles = std::array<double, 3>;

    struct Settings
    {
        int simulationCount;
        double threshold;
        double confidenceLevel;
        std::array<std::string, parameterCount> parameterNames;
        Parameters lower;
        Parameters upper;
        ModelValues observed;
    };

    struct Simulation
    {
        Parameters parameters;
        ModelValues values;
        double nse;
    };

    static Settings setup(const std::filesystem::path& setupFile);
    static std::vector<Simulation> run(const Settings& settings, std::mt19937_64& random);
    static ModelValues callModel(const Parameters& parameters);
    static std::array<Quantiles, observationCount> analysis(
        const Settings& settings, const std::vector<Simulation>& simulations);
    static void save(const std::filesystem::path& outputDir, const Settings& settings,
                     const std::vector<Simulation>& simulations,
                     const std::array<Quantiles, observationCount>& quantiles);
};
