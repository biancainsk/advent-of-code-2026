// Advent of Code 2026 — Day 02
//
// Part 1: waypoints repeat the colour pattern "roygbv" forever. The robot
// starts on a red waypoint (index 0). Each instruction letter moves it to the
// next waypoint of that colour strictly ahead; sum the distances travelled.
#include "aoc.hpp"
#include <cctype>
#include <array>

using namespace aoc;

static constexpr std::string_view kPattern = "roygbv";
static constexpr int kPeriod = static_cast<int>(kPattern.size());

// Position of a colour within one period of the pattern.
static int colour_index(char c)
{
    auto pos = kPattern.find(c);
    if(pos == std::string_view::npos)
    {
        throw std::runtime_error(std::string("unknown colour: ") + c);
    }
    return static_cast<int>(pos);
}

// The program may be wrapped over several lines; join all the letters.
static std::string parse(const std::string& text)
{
    std::string program;
    for(char c : text)
    {
        if(!std::isspace(static_cast<unsigned char>(c)))
        {
            program += c;
        }
    }
    return program;
}

static i64 part1(const std::string& program)
{
    int phase = 0;  // current position modulo the period (start on red)
    i64 total = 0;
    for(char c : program)
    {
        int target = colour_index(c);
        // Steps to the next waypoint of colour `target` strictly ahead:
        // 1..6, where 6 means "same colour as where we're standing".
        int step = ((target - phase - 1) % kPeriod + kPeriod) % kPeriod + 1;
        total += step;
        phase = target;
    }
    return total;
}

// Part 2: the instructions may be reordered. Each move takes the
// remaining colour that travels furthest from where the robot stands.
// From phase p the colour at distance d (1..6) is (p + d) % 6, so we try
// d = 6, 5, ..., 1 and take the first colour still available.
static i64 part2(const std::string& program)
{
    std::array<i64, kPeriod> left{};  // instructions remaining per colour
    for(char c : program)
    {
        ++left[colour_index(c)];
    }

    int phase = 0;
    i64 total = 0;
    for(std::size_t moves = 0; moves < program.size(); ++moves)
    {
        for(int d = kPeriod; d >= 1; --d)
        {
            int c = (phase + d) % kPeriod;
            if(left[c] > 0)
            {
                --left[c];
                total += d;
                phase = c;
                break;
            }
        }
    }
    return total;
}

int main(int argc, char** argv)
{
    const std::string program = parse(read_file(input_path(argc, argv)));
    run("Part 1", [&] { return part1(program); });
    run("Part 2", [&] { return part2(program); });
}