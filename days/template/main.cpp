// Advent of Code 2026 — Day NN
#include "aoc.hpp"

using namespace aoc;

static i64 part1(const std::vector<std::string>& lines) {
    (void)lines;
    return 0;
}

static i64 part2(const std::vector<std::string>& lines) {
    (void)lines;
    return 0;
}

int main(int argc, char** argv) {
    const auto lines = read_lines(input_path(argc, argv));
    run("Part 1", [&] { return part1(lines); });
    run("Part 2", [&] { return part2(lines); });
}
