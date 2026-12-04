// Advent of Code 2026 — Day 03: Foggy Forest
//
// Part 1: count axis-aligned squares (any size >= 1) whose four corners are
// all trees '#'. Only the corners matter; edges and interior can be anything.
#include "aoc.hpp"
#include <algorithm>

using namespace aoc;
using Grid = std::vector<std::string>;

static i64 part1(const Grid& g)
{
    const int rows = static_cast<int>(g.size());
    const int cols = rows ? static_cast<int>(g[0].size()) : 0;

    // Lambda to check if a given cell is a tree, with bounds checking.
    // Tree means the cell contains a '#' character while empty means it contains a '.' character. The grid is rectangular.
    auto tree = [&](int r, int c)
    {
        return c < static_cast<int>(g[r].size()) && g[r][c] == '#';
    };

    i64 count = 0;
    // Treat each tree as a top-left corner and try every side length that
    // still fits in the grid; check the other three corners.
    for(int r = 0; r < rows; ++r)
    {
        for(int c = 0; c < cols; ++c)
        {
            if(!tree(r, c)) continue;
            const int max_side = std::min(rows - 1 - r, cols - 1 - c);
            for(int k = 1; k <= max_side; ++k)
            {
                if(tree(r, c + k) && tree(r + k, c) && tree(r + k, c + k))
                {
                    ++count;
                }
            }
        }
    }
    return count;
}

// Part 2: squares may be rotated, as long as all four corners are trees.
//
// A square is fixed by one corner A and one edge vector v = (dx, dy); the
// other corners are A + v, A + v + v', A + v', where v' = (-dy, dx) is v
// turned 90 degrees. Walking a square's edges in one direction gives four
// vectors, each a 90-degree turn of the previous one, and exactly one of them
// has dx >= 1 and dy >= 0. Using only those vectors counts every square once.
// (dy == 0 gives back exactly the grid-aligned squares from Part 1.)
static i64 part2(const Grid& g)
{
    const int rows = static_cast<int>(g.size());
    const int cols = rows ? static_cast<int>(g[0].size()) : 0;

    auto tree = [&](int r, int c)
    {
        return c < static_cast<int>(g[r].size()) && g[r][c] == '#';
    };

    i64 count = 0;
    for(int r = 0; r < rows; ++r)
    {
        for(int c = 0; c < cols; ++c)
        {
            if(!tree(r, c)) continue;
            // Corners, as (row, col):
            //   A = (r,           c          )
            //   B = (r + dy,      c + dx     )
            //   C = (r + dy + dx, c + dx - dy)
            //   D = (r + dx,      c - dy     )
            // Bounds: c - dy >= 0, c + dx < cols, r + dx + dy < rows.
            for(int dy = 0; dy <= c && r + 1 + dy < rows; ++dy)
            {
                for(int dx = 1; c + dx < cols && r + dx + dy < rows; ++dx)
                {
                    if(tree(r + dy, c + dx) &&
                       tree(r + dy + dx, c + dx - dy) &&
                       tree(r + dx, c - dy))
                    {
                        ++count;
                    }
                }
            }
        }
    }
    return count;
}

int main(int argc, char** argv)
{
    const Grid grid = read_lines(input_path(argc, argv));
    run("Part 1", [&] { return part1(grid); });
    run("Part 2", [&] { return part2(grid); });
}