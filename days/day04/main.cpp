// Advent of Code 2026 — Day 04: Perilous Pier
//
// Part 1: for each barcode, find the shortest instruction (colour sequence)
// that, repeated and cut to the barcode's length, matches every known colour.
// '?' matches anything. Sum those shortest lengths.
//
// An instruction of length p prints colour instr[i % p] at position i. So a
// length p works exactly when every group of positions with the same i % p
// holds at most one distinct known colour; the instruction then takes that
// colour (or anything, if the whole group is '?'). Note p doesn't have to
// divide the barcode length: the last repetition is simply cut off.
#include "aoc.hpp"

using namespace aoc;

// True if repeating some length-p instruction can print `code`.
static bool period_fits(const std::string& code, std::size_t p)
{
    for(std::size_t start = 0; start < p; ++start)
    {
        char seen = '?';
        for(std::size_t i = start; i < code.size(); i += p)
        {
            const char c = code[i];
            if(c == '?') continue;
            if(seen == '?') seen = c;
            else if(seen != c) return false;
        }
    }
    return true;
}

static i64 shortest_instruction(const std::string& code)
{
    // p = code.size() always fits, so the loop always returns for non-empty codes.
    for(std::size_t p = 1; p <= code.size(); ++p)
    {   
        if(period_fits(code, p))
        {
            return static_cast<i64>(p);
        }
    }
    return 0;  // empty barcode
}

static i64 part1(const std::vector<std::string>& codes)
{
    i64 total = 0;
    for(const auto& code : codes)
    {
        total += shortest_instruction(code);
    }
    return total;
}

// Part 2: the whole file is one barcode; the newlines are noise. Join the
// lines and solve it the same way as a single Part 1 barcode.
static i64 part2(const std::vector<std::string>& codes)
{
    std::string barcode;
    for(const auto& line : codes)
    {
        barcode += line;
    }
    return shortest_instruction(barcode);
}

int main(int argc, char** argv)
{
    std::vector<std::string> codes = read_lines(input_path(argc, argv));
    run("Part 1", [&] { return part1(codes); });
    run("Part 2", [&] { return part2(codes); });
}