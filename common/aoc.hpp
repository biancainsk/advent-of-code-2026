#pragma once
// Small shared helpers for Advent of Code solutions.

#include <cctype>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace aoc
{

using i64 = std::int64_t;
using u64 = std::uint64_t;

// Input path: first CLI argument, otherwise inputs/dayNN.txt.
inline std::string input_path(int argc, char** argv)
{
    if (argc > 1) return argv[1];
#ifdef AOC_DEFAULT_INPUT
    return AOC_DEFAULT_INPUT;
#else
    throw std::runtime_error("no input path given");
#endif
}

inline std::string read_file(const std::string& path)
{
    std::ifstream in(path);
    if(!in) throw std::runtime_error("cannot open " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// All lines, trailing '\r' stripped. Keeps empty lines (blocks are often blank-line separated).
inline std::vector<std::string> read_lines(const std::string& path)
{
    std::ifstream in(path);
    if(!in) throw std::runtime_error("cannot open " + path);
    std::vector<std::string> lines;
    for(std::string line; std::getline(in, line);)
    {
        if(!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        lines.push_back(std::move(line));
    }
    while(!lines.empty() && lines.back().empty()) lines.pop_back();
    return lines;
}

inline std::vector<std::string_view> split(std::string_view s, std::string_view delim)
{
    std::vector<std::string_view> out;
    std::size_t start = 0;
    while(true)
    {
        auto pos = s.find(delim, start);
        out.push_back(s.substr(start, pos - start));
        if(pos == std::string_view::npos)
        {
            break;
        }
        start = pos + delim.size();
    }
    return out;
}

// Extract every (optionally negative) integer from a string: "x=-3, y=12" -> {-3, 12}.
inline std::vector<i64> ints(std::string_view s)
{
    std::vector<i64> out;
    for(std::size_t i = 0; i < s.size();)
    {
        bool neg = s[i] == '-' && i + 1 < s.size() && std::isdigit(static_cast<unsigned char>(s[i + 1]));
        if(neg || std::isdigit(static_cast<unsigned char>(s[i])))
        {
            i64 v{};
            auto [p, ec] = std::from_chars(s.data() + i, s.data() + s.size(), v);
            out.push_back(v);
            i = static_cast<std::size_t>(p - s.data());
        }
        else
        {
            ++i;
        }
    }
    return out;
}

// Prints a labelled answer with how long it took.
template <class F>
void run(std::string_view label, F&& solve)
{
    auto t0 = std::chrono::steady_clock::now();
    auto result = solve();
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(
                  std::chrono::steady_clock::now() - t0).count();
    std::cout << label << ": " << result << "  (" << us / 1000.0 << " ms)\n";
}

}  // namespace aoc
