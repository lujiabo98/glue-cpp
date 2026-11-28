// 版权所有 (c) 2022 卢家波，采用 MIT 许可证。
// Copyright (c) 2022 Jiabo Lu, licensed under the MIT License.

#include "GLUE.h"

#include <charconv>
#include <iostream>
#include <stdexcept>
#include <string_view>

int main(int argc, char* argv[])
{
    if (argc > 4)
    {
        std::cerr << "用法 / Usage: glue [setup-file [output-dir [seed]]]\n";
        return 1;
    }

    try
    {
        const std::filesystem::path setupFile = argc > 1 ? argv[1] : "setup.txt";
        const std::filesystem::path outputDir = argc > 2 ? argv[2] : ".";
        std::uint64_t seed;
        if (argc == 4)
        {
            const std::string_view argument(argv[3]);
            const auto end = argument.data() + argument.size();
            const auto parsed = std::from_chars(argument.data(), end, seed);
            if (parsed.ec != std::errc{} || parsed.ptr != end)
            {
                throw std::runtime_error("种子须为十进制无符号 64 位整数 / Use a decimal unsigned 64-bit seed");
            }
        }
        else
        {
            seed = std::random_device{}();
        }

        GLUE glue;
        glue.estimate(setupFile, outputDir, seed);
        std::cout << "随机种子 / Random seed: " << seed << '\n';
        std::cout << "GLUE 运行完成 / GLUE run complete\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "错误 / Error: " << error.what() << '\n';
        return 1;
    }
}
