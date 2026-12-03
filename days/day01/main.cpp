// Advent of Code 2026 — Day 01: Dusty Shed
//
// Part 1: count how often each container ID appears, take the three most
// frequent IDs and multiply them together.
// Part 2: same, but with the three least frequent IDs.
#include "aoc.hpp"

#include <algorithm>
#include <unordered_map>
#include <utility>

using namespace aoc;

static std::vector<i64> parse(const std::vector<std::string>& lines)
{
    std::vector<i64> ids;
    ids.reserve(lines.size());
    for(const auto& line : lines)
    {
        if(line.empty()) continue;
        ids.push_back(std::stoll(line));
    }
    return ids;
}

static i64 part1(const std::vector<i64>& ids)
{
    std::unordered_map<i64, i64> count;
    for(i64 id : ids) ++count[id]; // operator[] default-constructs the value to 0 if the key doesn't exist yet,
                                   // and if the key does exist, it returns a reference to the value, which we can increment.

    // (id, count) pairs sorted by count descending.
    // Ties aren't specified by the puzzle; break them by smaller ID first
    // so the result is at least deterministic.
    std::vector<std::pair<i64, i64>> freq(count.begin(), count.end());
    std::sort(freq.begin(), freq.end(), [](const auto& a, const auto& b)
    {
        if(a.second != b.second)
        {
            return a.second > b.second;
        }
        return a.first < b.first;
    });

    if(freq.size() < 3) throw std::runtime_error("need at least 3 distinct IDs");
    return freq[0].first * freq[1].first * freq[2].first;
}

static i64 part2(const std::vector<i64>& ids)
{
    std::unordered_map<i64, i64> count;
    for(i64 id : ids) ++count[id];

    // (id, count) pairs sorted by count ascending.
    std::vector<std::pair<i64, i64>> freq(count.begin(), count.end());
    std::sort(freq.begin(), freq.end(), [](const auto& a, const auto& b)
    {
        if(a.second != b.second)
        {
            return a.second < b.second;
        }
        return a.first < b.first;
    });

    if(freq.size() < 3) throw std::runtime_error("need at least 3 distinct IDs");
    return freq[0].first * freq[1].first * freq[2].first;
}

int main(int argc, char** argv)
{
    const std::vector<i64> ids = parse(read_lines(input_path(argc, argv)));
    run("Part 1", [&] { return part1(ids); });
    run("Part 2", [&] { return part2(ids); });
}