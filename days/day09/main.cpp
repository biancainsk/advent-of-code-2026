// Advent of Code 2026 — Day 09
//
// Part 1: a board of circuit traces. Each trace connects in exactly two
// directions:   | up+down   - left+right   F down+right   7 down+left
//               L up+right  J up+left      # obstruction (connects nowhere)
// '.' is a damaged trace whose shape must be deduced from its neighbours.
// Off-board and '#' never connect. A '.' counts only if its shape is forced.
//
// Print time = sum over known traces of base(shape) * (1 + row + 1000 * col),
// with base | 2, - 3, F 5, 7 7, L 11, J 13.
//
// Deduction is constraint propagation. Every cell keeps the set of shapes it
// could still be (one shape for a known tile, all six for '.'). For two
// neighbouring cells the wire between them must agree: either both point at
// each other or neither does. A shape is dropped when the neighbour has no
// remaining shape that agrees with it. Repeat until nothing changes; a '.'
// left with exactly one shape is deduced.
//
// Part 2: fill in every '.' so all traces form one closed loop (see below).
#include "aoc.hpp"

#include <array>
#include <bit>
#include <deque>
#include <numeric>

using namespace aoc;

// Directions as bits.
enum : unsigned { Up = 1, Right = 2, Down = 4, Left = 8 };

struct Shape
{
    char ch;
    unsigned dirs;
    i64 base;
};

static constexpr std::array<Shape, 6> kShapes{{
    {'|', Up | Down, 2},    {'-', Left | Right, 3}, {'F', Down | Right, 5},
    {'7', Down | Left, 7},  {'L', Up | Right, 11},  {'J', Up | Left, 13},
}};
static constexpr unsigned kAllShapes = (1u << kShapes.size()) - 1;

static constexpr std::array<int, 4> kDr{-1, 0, 1, 0};  // Up, Right, Down, Left
static constexpr std::array<int, 4> kDc{0, 1, 0, -1};
static constexpr std::array<unsigned, 4> kDirBit{Up, Right, Down, Left};
static constexpr std::array<unsigned, 4> kOppBit{Down, Left, Up, Right};

struct Board
{
    int rows = 0, cols = 0;
    std::vector<unsigned> domain;  // bitmask over kShapes; 0 for '#'
    std::vector<bool> fixed;       // obstruction: connects nowhere

    int at(int r, int c) const
    {
        return r * cols + c;
    }
};

static Board parse(const std::vector<std::string>& lines)
{
    Board b;
    b.rows = static_cast<int>(lines.size());
    b.cols = b.rows ? static_cast<int>(lines[0].size()) : 0;
    b.domain.assign(static_cast<std::size_t>(b.rows * b.cols), 0);
    b.fixed.assign(b.domain.size(), false);
    for(int r = 0; r < b.rows; ++r)
    {
        for(int c = 0; c < b.cols; ++c)
        {
            const char ch = c < static_cast<int>(lines[r].size()) ? lines[r][c] : '#';
            unsigned& d = b.domain[b.at(r, c)];
            if(ch == '#')
            {
                b.fixed[b.at(r, c)] = true;
                continue;
            }
            if(ch == '.')
            {
                d = kAllShapes;
                continue;
            }
            for(std::size_t s = 0; s < kShapes.size(); ++s)
            {
                if(kShapes[s].ch == ch) d = 1u << s;
            }
        }
    }
    return b;
}

// Which "does it point this way?" answers are still possible for a cell in
// direction bit `dir`: bit 0 = "no" possible, bit 1 = "yes" possible.
static unsigned answers(const Board& b, int r, int c, unsigned dir)
{
    if(r < 0 || r >= b.rows || c < 0 || c >= b.cols) return 1;  // off-board: no
    const int i = b.at(r, c);
    if(b.fixed[i]) return 1;                                    // '#': no
    unsigned out = 0;
    for(std::size_t s = 0; s < kShapes.size(); ++s)
    {
        if(b.domain[i] >> s & 1) out |= (kShapes[s].dirs & dir) ? 2u : 1u;
    }
    return out;
}

static void deduce(Board& b)
{
    std::deque<int> work;
    for(int i = 0; i < b.rows * b.cols; ++i) work.push_back(i);
    std::vector<bool> queued(b.domain.size(), true);

    while(!work.empty())
    {
        const int i = work.front();
        work.pop_front();
        queued[i] = false;
        if(b.fixed[i]) continue;
        const int r = i / b.cols, c = i % b.cols;

        unsigned keep = 0;
        for(std::size_t s = 0; s < kShapes.size(); ++s)
        {
            if(!(b.domain[i] >> s & 1)) continue;
            bool ok = true;
            for(int d = 0; d < 4 && ok; ++d)
            {
                const bool points = kShapes[s].dirs & kDirBit[d];
                const unsigned nb = answers(b, r + kDr[d], c + kDc[d], kOppBit[d]);
                ok = nb & (points ? 2u : 1u);  // neighbour must be able to agree
            }
            if(ok) keep |= 1u << s;
        }
        if(keep == b.domain[i]) continue;
        if(keep == 0) throw std::runtime_error("board is inconsistent");
        b.domain[i] = keep;

        // This cell narrowed: its neighbours may now narrow too.
        for(int d = 0; d < 4; ++d)
        {
            const int nr = r + kDr[d], nc = c + kDc[d];
            if(nr < 0 || nr >= b.rows || nc < 0 || nc >= b.cols) continue;
            const int j = b.at(nr, nc);
            if(!queued[j])
            {
                queued[j] = true;
                work.push_back(j);
            }
        }
    }
}

static i64 print_time(const Board& b)
{
    i64 total = 0;
    for(int r = 0; r < b.rows; ++r)
    {
        for(int c = 0; c < b.cols; ++c)
        {
            const unsigned d = b.domain[b.at(r, c)];
            if(std::popcount(d) != 1) continue;  // '#' or still ambiguous
            const auto& shape = kShapes[static_cast<std::size_t>(std::countr_zero(d))];
            total += shape.base * (1 + r + 1000LL * c);
        }
    }
    return total;
}

[[maybe_unused]] static std::string render(const Board& b)
{
    std::string out;
    for(int r = 0; r < b.rows; ++r)
    {
        for(int c = 0; c < b.cols; ++c)
        {
            const int i = b.at(r, c);
            const unsigned d = b.domain[i];
            out += b.fixed[i] ? '#'
                 : std::popcount(d) == 1 ? kShapes[static_cast<std::size_t>(std::countr_zero(d))].ch
                 : '.';
        }
        out += '\n';
    }
    return out;
}

static i64 part1(Board b)
{
    // Same error handling as part2: report the problem instead of terminating.
    try
    {
        deduce(b);
        return print_time(b);
    }
    catch(const std::exception& e)
    {
        std::cerr << "Part 1: " << e.what() << '\n';
        return -1;
    }
}

// ---------------------------------------------------------------------------
// Part 2: repair every '.' so that all traces form ONE closed loop.
//
// Here it's easier to reason about the wires *between* cells than about cell
// shapes. Every pair of neighbouring cells shares one edge that is on, off or
// still unknown. The rules become:
//   * a trace cell has exactly 2 edges on; '#' and the board border have none
//   * the "on" edges form a single loop: an edge that would close a loop is
//     only allowed if that loop then contains every trace cell
// Propagating those two rules fixes most edges. When it stalls we guess an
// edge (on, then off) and propagate again, undoing the guess if it leads to
// a contradiction (backtracking).
// ---------------------------------------------------------------------------

class LoopSolver
{
public:
    explicit LoopSolver(const Board& b) : b_(b), R_(b.rows), C_(b.cols)
    {
        H_ = R_ * std::max(C_ - 1, 0);
        edge_.assign(static_cast<std::size_t>(H_ + std::max(R_ - 1, 0) * C_), Unknown);
        for(int i = 0; i < R_ * C_; ++i)
        {
            if(!b_.fixed[i]) ++traces_;
        }
    }

    // Returns the edge states of a valid single loop, or throws.
    std::vector<signed char> solve()
    {
        std::vector<signed char> e = edge_;
        // Start: '#' cells have no wires; known shapes have exactly theirs.
        for(int r = 0; r < R_; ++r)
        {
            for(int c = 0; c < C_; ++c)
            {
                const int i = b_.at(r, c);
                const bool single = std::popcount(b_.domain[i]) == 1;
                if(!b_.fixed[i] && !single) continue;
                const unsigned dirs = b_.fixed[i] ? 0u
                    : kShapes[static_cast<std::size_t>(std::countr_zero(b_.domain[i]))].dirs;
                for(int d = 0; d < 4; ++d)
                {
                    const int id = edge_id(r, c, d);
                    const bool want = dirs & kDirBit[d];
                    if(id < 0)
                    {
                        if(want) throw std::runtime_error("trace points off the board");
                        continue;
                    }
                    if(!set(e, id, want ? On : Off)) throw std::runtime_error("tiles contradict each other");
                }
            }
        }
        std::vector<signed char> first;
        const int found = search(e, first);
        if(found == 0) throw std::runtime_error("no single loop exists");
        unique_ = found == 1;
        return first;
    }

    // After solve(): false if a second, different loop also fits the board.
    bool unique() const
    {
        return unique_;
    }

    // Shape of cell (r, c) once every edge is decided.
    unsigned dirs(const std::vector<signed char>& e, int r, int c) const
    {
        unsigned out = 0;
        for(int d = 0; d < 4; ++d)
        {
            const int id = edge_id(r, c, d);
            if(id >= 0 && e[static_cast<std::size_t>(id)] == On) out |= kDirBit[d];
        }
        return out;
    }

private:
    static constexpr signed char Unknown = -1, Off = 0, On = 1;

    const Board& b_;
    int R_, C_, H_ = 0, traces_ = 0;
    bool unique_ = true;
    std::vector<signed char> edge_;

    // Edge on side d (Up, Right, Down, Left) of cell (r, c); -1 at the border.
    int edge_id(int r, int c, int d) const
    {
        switch(d)
        {
        case 0: return r > 0 ? H_ + (r - 1) * C_ + c : -1;           // up
        case 1: return c < C_ - 1 ? r * (C_ - 1) + c : -1;           // right
        case 2: return r < R_ - 1 ? H_ + r * C_ + c : -1;            // down
        default: return c > 0 ? r * (C_ - 1) + (c - 1) : -1;         // left
        }
    }

    // The two cells an edge joins.
    std::pair<int, int> ends(int id) const
    {
        if(id < H_)
        {
            const int r = id / (C_ - 1), c = id % (C_ - 1);
            return {b_.at(r, c), b_.at(r, c + 1)};
        }
        const int k = id - H_, r = k / C_, c = k % C_;
        return {b_.at(r, c), b_.at(r + 1, c)};
    }

    static bool set(std::vector<signed char>& e, int id, signed char v)
    {
        auto& x = e[static_cast<std::size_t>(id)];
        if(x == Unknown)
        {
            x = v;
            return true;
        }
        return x == v;
    }

    // Rule 1, applied to every cell until nothing changes.
    // Returns false on a contradiction; `changed` reports progress.
    bool degree_pass(std::vector<signed char>& e, bool& changed) const
    {
        for(int r = 0; r < R_; ++r)
        {
            for(int c = 0; c < C_; ++c)
            {
                const int need = b_.fixed[b_.at(r, c)] ? 0 : 2;
                int on = 0, unknown = 0;
                for(int d = 0; d < 4; ++d)
                {
                    const int id = edge_id(r, c, d);
                    if(id < 0) continue;
                    on += e[static_cast<std::size_t>(id)] == On;
                    unknown += e[static_cast<std::size_t>(id)] == Unknown;
                }
                if(on > need || on + unknown < need) return false;
                if(unknown == 0) continue;
                // All remaining wires are forced: off if we're full, on if we need them all.
                const signed char fill = on == need ? Off : (on + unknown == need ? On : Unknown);
                if(fill == Unknown) continue;
                for(int d = 0; d < 4; ++d)
                {
                    const int id = edge_id(r, c, d);
                    if(id >= 0 && e[static_cast<std::size_t>(id)] == Unknown)
                    {
                        e[static_cast<std::size_t>(id)] = fill;
                        changed = true;
                    }
                }
            }
        }
        return true;
    }

    // Rule 2: no loop may close early.
    bool loop_pass(std::vector<signed char>& e, bool& changed) const
    {
        const int n = R_ * C_;
        std::vector<int> parent(static_cast<std::size_t>(n)), size(static_cast<std::size_t>(n), 1);
        std::iota(parent.begin(), parent.end(), 0);
        auto find = [&](int x)
        {
            while(parent[x] != x) x = parent[x] = parent[parent[x]];
            return x;
        };
        int closed = 0;  // number of on-edges that close a cycle
        for(int id = 0; id < static_cast<int>(e.size()); ++id)
        {
            if(e[static_cast<std::size_t>(id)] != On) continue;
            auto [a, b] = ends(id);
            a = find(a);
            b = find(b);
            if(a == b)
            {
                ++closed;
                continue;
            }
            if(size[a] < size[b]) std::swap(a, b);
            parent[b] = a;
            size[a] += size[b];
        }
        if(closed > 0)
        {
            // A finished loop is fine only if it is the whole answer.
            if(closed > 1) return false;
            for(int i = 0; i < n; ++i)
            {
                if(!b_.fixed[i] && size[find(i)] != traces_) return false;
            }
            return true;
        }
        for(int id = 0; id < static_cast<int>(e.size()); ++id)
        {
            if(e[static_cast<std::size_t>(id)] != Unknown) continue;
            auto [a, b] = ends(id);
            const int ra = find(a);
            if(ra == find(b) && size[ra] != traces_)  // would close a too-small loop
            {
                e[static_cast<std::size_t>(id)] = Off;
                changed = true;
            }
        }
        return true;
    }

    bool propagate(std::vector<signed char>& e) const
    {
        for(bool changed = true; changed;)
        {
            changed = false;
            if(!degree_pass(e, changed)) return false;
            if(changed) continue;  // cheap rule first, until it stalls
            if(!loop_pass(e, changed)) return false;
        }
        return true;
    }

    // Counts solutions, stopping at 2 (enough to know the answer isn't unique).
    // The first solution found is stored in `first`.
    int search(std::vector<signed char>& e, std::vector<signed char>& first) const
    {
        if(!propagate(e)) return 0;

        // Guess at a loose end: a cell with one wire on, and the fewest options.
        int best = -1, best_unknown = 5;
        for(int r = 0; r < R_ && best_unknown > 2; ++r)
        {
            for(int c = 0; c < C_; ++c)
            {
                if(b_.fixed[b_.at(r, c)]) continue;
                int on = 0, unknown = 0, last = -1;
                for(int d = 0; d < 4; ++d)
                {
                    const int id = edge_id(r, c, d);
                    if(id < 0) continue;
                    on += e[static_cast<std::size_t>(id)] == On;
                    if(e[static_cast<std::size_t>(id)] == Unknown)
                    {
                        ++unknown;
                        last = id;
                    }
                }
                const int score = unknown + (on == 1 ? 0 : 2);  // prefer loose ends
                if(unknown > 0 && score < best_unknown)
                {
                    best_unknown = score;
                    best = last;
                }
            }
        }
        if(best < 0)  // every edge decided, and propagate() accepted it
        {
            if(first.empty()) first = e;
            return 1;
        }

        int found = 0;
        for(signed char guess : {On, Off})
        {
            std::vector<signed char> trial = e;
            trial[static_cast<std::size_t>(best)] = guess;
            found += search(trial, first);
            if(found >= 2) break;
        }
        return found;
    }
};

static i64 part2(const Board& b)
{
    try
    {
        LoopSolver solver(b);
        const auto e = solver.solve();
        Board solved = b;
        for(int r = 0; r < b.rows; ++r)
        {
            for(int c = 0; c < b.cols; ++c)
            {
                const int i = b.at(r, c);
                if(b.fixed[i]) continue;
                const unsigned d = solver.dirs(e, r, c);
                for(std::size_t s = 0; s < kShapes.size(); ++s)
                {
                    if(kShapes[s].dirs == d) solved.domain[i] = 1u << s;
                }
            }
        }
        if(std::getenv("AOC_SHOW")) std::cout << render(solved) << '\n';
        if(!solver.unique())
        {
            std::cerr << "Part 2: warning, more than one loop fits; this total is for one of them\n";
        }
        return print_time(solved);
    }
    catch(const std::exception& e)
    {
        std::cerr << "Part 2: " << e.what() << '\n';
        return -1;
    }
}

int main(int argc, char** argv)
{
    const Board board = parse(read_lines(input_path(argc, argv)));
    if(std::getenv("AOC_SHOW"))  // AOC_SHOW=1 ./build/day09  prints the deduced board
    {
        Board b = board;
        try
        {
            deduce(b);
        }
        catch(const std::exception&)
        {
            // part1 reports the error; show the board as far as deduce got.
        }
        std::cout << render(b) << '\n';
    }
    run("Part 1", [&] { return part1(board); });
    run("Part 2", [&] { return part2(board); });
}
