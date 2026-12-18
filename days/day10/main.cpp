// Advent of Code 2026 — Day 10
//
// Part 1: the input is several regions separated by blank lines. In each
// region, '.' is path, '#' is crystal (impassable), '@' is a robot on a path
// and 'S' is a shelter. One instruction moves one robot one step
// up/down/left/right; robots never enter crystals and two robots never share
// a tile. Find the fewest instructions that put every robot in its own
// shelter, then multiply the per-region minimums.
// Part 2: same, but every instruction is broadcast to all robots in a region
// at once (each moves if it can), and all must be in shelters at the same time.
//
// Robots can get in each other's way in narrow corridors, so routing each
// robot independently isn't always enough. We search over whole-region states
// (where every robot is) with A*:
//   - a state is the sorted list of robot positions (robots are
//     interchangeable, since any robot may use any shelter);
//   - each move shifts one robot one step, cost 1;
//   - the heuristic is the cheapest way to assign robots to distinct shelters
//     using plain shortest-path distances, ignoring the other robots.
// That heuristic never overestimates and changes by at most 1 per move, so A*
// returns the true minimum. When robots don't interfere it is exact, and A*
// walks straight to the goal.
#include "aoc.hpp"

#include <algorithm>
#include <bit>
#include <climits>
#include <queue>
#include <tuple>
#include <unordered_map>

using namespace aoc;

struct Region
{
    int rows = 0, cols = 0;
    std::vector<std::string> grid;
    std::vector<int> robots, shelters;  // cell indices r * cols + c
};

static std::vector<Region> parse(const std::vector<std::string>& lines)
{
    std::vector<Region> regions;
    std::vector<std::string> block;
    auto flush = [&]
    {
        if(block.empty()) return;
        Region reg;
        reg.grid = block;
        reg.rows = static_cast<int>(block.size());
        for(const auto& row : block) reg.cols = std::max(reg.cols, static_cast<int>(row.size()));
        for(auto& row : reg.grid) row.resize(static_cast<std::size_t>(reg.cols), '#');  // pad ragged rows
        for(int r = 0; r < reg.rows; ++r)
        {
            for(int c = 0; c < reg.cols; ++c)
            {
                const char ch = reg.grid[r][c];
                if(ch == '@') reg.robots.push_back(r * reg.cols + c);
                if(ch == 'S') reg.shelters.push_back(r * reg.cols + c);
            }
        }
        regions.push_back(std::move(reg));
        block.clear();
    };
    for(const auto& line : lines)
    {
        if(line.empty()) flush();
        else block.push_back(line);
    }
    flush();
    return regions;
}

// Shortest distances from `src` to every cell, ignoring robots.
static std::vector<int> bfs(const Region& reg, int src)
{
    std::vector<int> dist(static_cast<std::size_t>(reg.rows * reg.cols), INT_MAX);
    std::vector<int> queue{src};
    dist[src] = 0;
    for(std::size_t head = 0; head < queue.size(); ++head)
    {
        const int cell = queue[head], r = cell / reg.cols, c = cell % reg.cols;
        const int nbr[4][2] = {{r - 1, c}, {r + 1, c}, {r, c - 1}, {r, c + 1}};
        for(auto [nr, nc] : nbr)
        {
            if(nr < 0 || nr >= reg.rows || nc < 0 || nc >= reg.cols || reg.grid[nr][nc] == '#') continue;
            const int next = nr * reg.cols + nc;
            if(dist[next] == INT_MAX)
            {
                dist[next] = dist[cell] + 1;
                queue.push_back(next);
            }
        }
    }
    return dist;
}

class RegionSolver
{
public:
    explicit RegionSolver(const Region& reg) : reg_(reg)
    {
        if(reg.robots.size() != reg.shelters.size())
        {
            throw std::runtime_error("region has different numbers of robots and shelters");
        }
        if(reg.robots.size() > 12) throw std::runtime_error("too many robots for the assignment heuristic");
        for(int s : reg.shelters) to_shelter_.push_back(bfs(reg, s));
    }

    i64 solve() const
    {
        using State = std::vector<int>;
        State start = reg_.robots;
        std::sort(start.begin(), start.end());

        const int h0 = heuristic(start);
        if(h0 == INT_MAX) throw std::runtime_error("some robot can't reach enough shelters");

        // A*: priority queue of (f = g + h, -g, state). Among equally promising
        // states, the one with more moves already made (larger g) comes first:
        // it's closer to a goal, so ties don't fan out across equivalent paths.
        using Item = std::tuple<int, int, State>;
        std::priority_queue<Item, std::vector<Item>, std::greater<>> open;
        std::unordered_map<std::string, int> best_g;  // key: positions as bytes
        open.emplace(h0, 0, start);  // -g == 0
        best_g[key(start)] = 0;

        while(!open.empty())
        {
            auto [f, neg_g, state] = open.top();
            open.pop();
            const int g = -neg_g;
            if(f - g == 0) return g;  // h == 0: every robot in its own shelter
            if(best_g[key(state)] < g) continue;  // stale entry

            for(std::size_t i = 0; i < state.size(); ++i)
            {
                const int cell = state[i], r = cell / reg_.cols, c = cell % reg_.cols;
                const int nbr[4][2] = {{r - 1, c}, {r + 1, c}, {r, c - 1}, {r, c + 1}};
                for(auto [nr, nc] : nbr)
                {
                    if(nr < 0 || nr >= reg_.rows || nc < 0 || nc >= reg_.cols) continue;
                    if(reg_.grid[nr][nc] == '#') continue;
                    const int target = nr * reg_.cols + nc;
                    if(std::find(state.begin(), state.end(), target) != state.end()) continue;  // occupied

                    State next = state;
                    next[i] = target;
                    std::sort(next.begin(), next.end());
                    const int h = heuristic(next);
                    if(h == INT_MAX) continue;
                    auto [it, inserted] = best_g.try_emplace(key(next), g + 1);
                    if(!inserted)
                    {
                        if(it->second <= g + 1) continue;
                        it->second = g + 1;
                    }
                    open.emplace(g + 1 + h, -(g + 1), std::move(next));
                }
            }
        }
        throw std::runtime_error("robots can't all reach shelters");
    }

private:
    const Region& reg_;
    std::vector<std::vector<int>> to_shelter_;  // [shelter][cell] distance

    static std::string key(const std::vector<int>& s)
    {
        return std::string(reinterpret_cast<const char*>(s.data()), s.size() * sizeof(int));
    }

    // Cheapest assignment of robots to distinct shelters (bitmask DP over shelters).
    int heuristic(const std::vector<int>& robots) const
    {
        const std::size_t k = robots.size();
        std::vector<int> dp(std::size_t{1} << k, INT_MAX);
        dp[0] = 0;
        for(std::size_t mask = 0; mask < dp.size(); ++mask)
        {
            if(dp[mask] == INT_MAX) continue;
            const std::size_t robot = static_cast<std::size_t>(std::popcount(mask));  // next robot to place
            if(robot == k) continue;
            for(std::size_t s = 0; s < k; ++s)
            {
                if(mask >> s & 1) continue;
                const int d = to_shelter_[s][static_cast<std::size_t>(robots[robot])];
                if(d == INT_MAX) continue;
                dp[mask | (std::size_t{1} << s)] = std::min(dp[mask | (std::size_t{1} << s)], dp[mask] + d);
            }
        }
        return dp.back();
    }
};

static i64 part1(const std::vector<Region>& regions)
{
    // Report an unsolvable region instead of terminating (same as day 9).
    try
    {
        i64 product = 1;
        for(const auto& reg : regions)
        {
            const i64 moves = RegionSolver(reg).solve();
            if(std::getenv("AOC_SHOW")) std::cout << "  region: " << moves << " moves\n";
            product *= moves;
        }
        return product;
    }
    catch(const std::exception& e)
    {
        std::cerr << "Part 1: " << e.what() << '\n';
        return -1;
    }
}

// ---------------------------------------------------------------------------
// Part 2: broadcast mode. Every instruction goes to all robots at once; each
// robot moves that way if it can and otherwise stays put. Robots in a shelter
// still obey, so all of them have to be in shelters *at the same moment*.
//
// The robots now move together, so a state is again "where every robot is"
// and each instruction (U/D/L/R) is one edge. A* with the estimate
// "the furthest any single robot is from its nearest shelter" works: one
// instruction moves each robot at most one step, so it never overestimates.
//
// Two robots in a line moving the same way: the front one moves first, so
// the one behind can follow into the tile it just left.
// ---------------------------------------------------------------------------

class BroadcastSolver
{
public:
    explicit BroadcastSolver(const Region& reg) : reg_(reg)
    {
        if(reg.robots.size() != reg.shelters.size())
        {
            throw std::runtime_error("region has different numbers of robots and shelters");
        }
        // Distance from each cell to its nearest shelter: BFS from all shelters at once.
        nearest_.assign(static_cast<std::size_t>(reg.rows * reg.cols), INT_MAX);
        std::vector<int> queue = reg.shelters;
        for(int s : reg.shelters) nearest_[s] = 0;
        for(std::size_t head = 0; head < queue.size(); ++head)
        {
            const int cell = queue[head];
            for(int d = 0; d < 4; ++d)
            {
                const int next = neighbour(cell, d);
                if(next >= 0 && nearest_[next] == INT_MAX)
                {
                    nearest_[next] = nearest_[cell] + 1;
                    queue.push_back(next);
                }
            }
        }
    }

    i64 solve() const
    {
        using State = std::vector<int>;
        State start = reg_.robots;
        std::sort(start.begin(), start.end());
        if(heuristic(start) == INT_MAX) throw std::runtime_error("a robot can't reach any shelter");

        using Item = std::tuple<int, int, State>;  // (f, -g, state), deeper first on ties
        std::priority_queue<Item, std::vector<Item>, std::greater<>> open;
        std::unordered_map<std::string, int> best_g;
        open.emplace(heuristic(start), 0, start);
        best_g[key(start)] = 0;

        while(!open.empty())
        {
            auto [f, neg_g, state] = open.top();
            open.pop();
            const int g = -neg_g;
            if(all_sheltered(state)) return g;
            if(best_g[key(state)] < g) continue;

            for(int d = 0; d < 4; ++d)
            {
                State next = step(state, d);
                if(next == state) continue;  // nobody could move
                const int h = heuristic(next);
                if(h == INT_MAX) continue;
                auto [it, inserted] = best_g.try_emplace(key(next), g + 1);
                if(!inserted)
                {
                    if(it->second <= g + 1) continue;
                    it->second = g + 1;
                }
                open.emplace(g + 1 + h, -(g + 1), std::move(next));
            }
        }
        throw std::runtime_error("no instruction sequence shelters every robot");
    }

private:
    const Region& reg_;
    std::vector<int> nearest_;  // distance to the nearest shelter, per cell

    static std::string key(const std::vector<int>& s)
    {
        return std::string(reinterpret_cast<const char*>(s.data()), s.size() * sizeof(int));
    }

    // Neighbouring open cell in direction d (0 up, 1 down, 2 left, 3 right), or -1.
    int neighbour(int cell, int d) const
    {
        static constexpr int dr[4] = {-1, 1, 0, 0}, dc[4] = {0, 0, -1, 1};
        const int r = cell / reg_.cols + dr[d], c = cell % reg_.cols + dc[d];
        if(r < 0 || r >= reg_.rows || c < 0 || c >= reg_.cols || reg_.grid[r][c] == '#') return -1;
        return r * reg_.cols + c;
    }

    std::vector<int> step(std::vector<int> robots, int d) const
    {
        // Front-most robot first: for up/left that's the smallest index, for
        // down/right the largest (cells are numbered row by row).
        const bool reverse = d == 1 || d == 3;
        if(reverse) std::sort(robots.rbegin(), robots.rend());
        else std::sort(robots.begin(), robots.end());
        for(auto& cell : robots)
        {
            const int target = neighbour(cell, d);
            if(target >= 0 && std::find(robots.begin(), robots.end(), target) == robots.end())
            {
                cell = target;
            }
        }
        std::sort(robots.begin(), robots.end());
        return robots;
    }

    int heuristic(const std::vector<int>& robots) const
    {
        int worst = 0;
        for(int cell : robots) worst = std::max(worst, nearest_[cell]);
        return worst;
    }

    // Robots never share a tile and there are as many shelters as robots, so
    // "every robot on a shelter" means each one has its own.
    bool all_sheltered(const std::vector<int>& robots) const
    {
        for(int cell : robots)
        {
            if(nearest_[cell] != 0) return false;
        }
        return true;
    }
};

static i64 part2(const std::vector<Region>& regions)
{
    try
    {
        i64 product = 1;
        for(const auto& reg : regions)
        {
            const i64 moves = BroadcastSolver(reg).solve();
            if(std::getenv("AOC_SHOW")) std::cout << "  region (broadcast): " << moves << " instructions\n";
            product *= moves;
        }
        return product;
    }
    catch(const std::exception& e)
    {
        std::cerr << "Part 2: " << e.what() << '\n';
        return -1;
    }
}

int main(int argc, char** argv)
{
    const auto regions = parse(read_lines(input_path(argc, argv)));
    run("Part 1", [&] { return part1(regions); });
    run("Part 2", [&] { return part2(regions); });
}
