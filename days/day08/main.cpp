// Advent of Code 2026 — Day 08: Word Pass
//
// Part 1: start from a seed string. On step N (N = 1, 2, ...) take the N
// letters starting at position N (1-indexed) and append them reversed. Keep
// going until the string reaches the password, then read `length` letters
// from position `start`.
// Part 2: the same, with 100000000000000 added to the start position.
//
// Building the string works for small positions, but its length grows like
// N^2/2, so a start position of 10^12 would need terabytes. Instead we work
// out any single letter directly:
//
//   - Positions 1..|seed| are the seed.
//   - Step N appends a block of N letters at positions L(N-1)+1 .. L(N),
//     where L(N) = |seed| + N(N+1)/2.
//   - The k-th letter of that block (k = 0..N-1) is a copy of position
//     N + (N-1-k), the source letters read backwards.
//
// That source position is always earlier in the string, so we keep following
// copies back until we land in the seed. Each hop shrinks the position to
// about its square root, so even huge positions take only a few hops.
#include "aoc.hpp"

#include <cmath>

using namespace aoc;

struct Input
{
    std::string seed;
    u64 start = 0, length = 0;
};

static Input parse(const std::vector<std::string>& lines)
{
    Input in;
    for(const auto& line : lines)
    {
        auto colon = line.find(':');
        if(colon == std::string::npos) continue;
        const std::string key = line.substr(0, colon);
        std::string value = line.substr(colon + 1);
        value.erase(0, value.find_first_not_of(' '));
        if(key == "Seed") in.seed = value;
        else if(key == "Password start") in.start = std::stoull(value);
        else if(key == "Password length") in.length = std::stoull(value);
    }
    return in;
}

// Length of the string after n steps.
static u64 length_after(u64 seed_len, u64 n)
{
    return seed_len + n * (n + 1) / 2;
}

// The letter at 1-indexed position p of the (conceptually infinite) string.
static char letter_at(const std::string& seed, u64 p)
{
    const u64 s = seed.size();
    while(p > s)
    {
        // Smallest step n with length_after(n) >= p; start from the sqrt guess
        // and nudge it, since floating point can be off by one.
        u64 n = static_cast<u64>(std::sqrt(2.0L * static_cast<long double>(p - s)));
        while(n > 0 && length_after(s, n - 1) >= p) --n;
        while(length_after(s, n) < p) ++n;

        const u64 k = p - length_after(s, n - 1) - 1;  // index inside step n's block
        p = n + (n - 1 - k);                           // the letter it was copied from
    }
    return seed[p - 1];
}

static std::string password(const Input& in)
{
    std::string out;
    for(u64 i = 0; i < in.length; ++i) out += letter_at(in.seed, in.start + i);
    return out;
}

static std::string part1(const Input& in)
{
    return password(in);
}

// Part 2: same password, but the start moves 10^14 letters further along.
// letter_at() already jumps straight to any position, so nothing else changes.
static std::string part2(Input in)
{
    in.start += 100'000'000'000'000ULL;
    return password(in);
}

int main(int argc, char** argv)
{
    const Input in = parse(read_lines(input_path(argc, argv)));
    run("Part 1", [&] { return part1(in); });
    run("Part 2", [&] { return part2(in); });
}
