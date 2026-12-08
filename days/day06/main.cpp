// Advent of Code 2026 — Day 06
//
// Part 1: lights form a square grid, each wired to its up/down/left/right
// neighbours. The input lists (two-way) connections as "id-n1,n2,...".
// Find the ID of the light in the exact centre of the grid.
//
// We don't need to rebuild the grid's coordinates. In a grid, interior lights
// have 4 neighbours and edge or corner lights have fewer. A breadth-first
// search started from all edge lights at once gives each light its distance
// to the nearest edge, min(row, col, n-1-row, n-1-col), and the light
// furthest from every edge is the centre.
#include "aoc.hpp"
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <complex>

using namespace aoc;

struct Graph
{
    std::vector<std::string> names;        // index -> light ID
    std::vector<std::vector<int>> adj;     // undirected adjacency lists
    std::unordered_map<std::string, int> index;

    int id(const std::string& name)
    {
        auto [it, inserted] = index.try_emplace(name, static_cast<int>(names.size()));
        if(inserted)
        {
            names.push_back(name);
            adj.emplace_back();
        }
        return it->second;
    }

    void connect(int a, int b)
    {
        // Each wire may be listed from one side or both; keep it once.
        for(int x : adj[a]) if(x == b) return;
        adj[a].push_back(b);
        adj[b].push_back(a);
    }
};

static Graph parse(const std::vector<std::string>& lines)
{
    Graph g;
    for(const auto& line : lines)
    {
        if(line.empty()) continue;
        auto dash = line.find('-');
        int self = g.id(std::string(line.substr(0, dash)));
        if(dash == std::string::npos) continue;
        for(auto nb : split(std::string_view(line).substr(dash + 1), ","))
        {
            if(!nb.empty())
            {
                g.connect(self, g.id(std::string(nb)));
            }
        }
    }
    return g;
}

static std::string part1(Graph g)
{
    const int n = static_cast<int>(g.names.size());
    std::vector<int> dist(n, -1);
    std::vector<int> queue;

    // Every light with fewer than 4 neighbours is on the outer edge: distance 0.
    for(int v = 0; v < n; ++v)
    {
        if(g.adj[v].size() < 4)
        {
            dist[v] = 0;
            queue.push_back(v);
        }
    }

    for(std::size_t head = 0; head < queue.size(); ++head)
    {
        for(int nb : g.adj[queue[head]])
        {
            if(dist[nb] < 0)
            {
                dist[nb] = dist[queue[head]] + 1;
                queue.push_back(nb);
            }
        }
    }

    // BFS visits lights in order of distance, so the last one is the deepest.
    // In an odd-sized square grid that deepest light is unique: the centre.
    return g.names[queue.back()];
}

// ---------------------------------------------------------------------------
// Part 2
// ---------------------------------------------------------------------------

// Plain BFS distances from one light.
static std::vector<int> bfs(const Graph& g, int src)
{
    std::vector<int> dist(g.names.size(), -1);
    std::vector<int> queue{src};
    dist[src] = 0;
    for(std::size_t head = 0; head < queue.size(); ++head)
    {
        for(int nb : g.adj[queue[head]])
        {
            if(dist[nb] < 0)
            {
                dist[nb] = dist[queue[head]] + 1;
                queue.push_back(nb);
            }
        }
    }
    return dist;
}

// Unfold the graph into grid coordinates (row, col), up to rotation/flip.
//
// Take a corner A (2 neighbours) as (0, 0) and another corner B on the same
// side as (0, n-1). In a grid, BFS distance is Manhattan distance, so
//     dA = r + c        and        dB = r + (n-1-c)
// which gives c = (dA - dB + n - 1) / 2 and r = dA - c for every light.
static std::vector<std::complex<double>> unfold(const Graph& g)
{
    const int count = static_cast<int>(g.names.size());
    int a = -1;
    for(int v = 0; v < count && a < 0; ++v)
    {
        if(g.adj[v].size() == 2)
        {
            a = v;
        }
    }
    if(a < 0) throw std::runtime_error("no corner found");

    const auto dA = bfs(g, a);
    // The corners next to A along an edge are at distance n-1; the opposite
    // corner is at 2(n-1). Pick an adjacent one.
    int far = 0, b = -1;
    for(int v = 0; v < count; ++v) far = std::max(far, dA[v]);
    const int n = far / 2 + 1;
    for(int v = 0; v < count && b < 0; ++v)
    {
        if(g.adj[v].size() == 2 && dA[v] == n - 1) b = v;
    }
    if(b < 0) throw std::runtime_error("no second corner found");
    const auto dB = bfs(g, b);

    // Points are stored as complex numbers x + iy, with x = col and y = row.
    std::vector<std::complex<double>> pos(count);
    for(int v = 0; v < count; ++v)
    {
        const int c = (dA[v] - dB[v] + n - 1) / 2;
        const int r = dA[v] - c;
        pos[v] = {static_cast<double>(c), static_cast<double>(r)};
    }
    return pos;
}

// The anchor lights and where they must end up (the real puzzle values).
struct Anchor
{
    std::string id;
    std::complex<double> target;
};
static const std::vector<Anchor> kAnchors = {
    {"1", {47, 30}}, {"2", {29, 59}}, {"3", {56, 35}},
};
static const std::string kQueryId = "2026";

// Placing the grid means rotating it, maybe flipping it, scaling it and
// shifting it. With points as complex numbers, that is
//     f(z) = k * z + t        or, with a flip,       f(z) = k * conj(z) + t
// where k holds the rotation and scale. Two anchors determine k and t;
// the third one checks the answer (and picks between flipped/not flipped).
static std::string place(const Graph& g, const std::vector<Anchor>& anchors,
                         const std::string& query)
{
    const auto pos = unfold(g);
    auto at = [&](const std::string& id)
    {
        auto it = g.index.find(id);
        if(it == g.index.end()) throw std::runtime_error("unknown light " + id);
        return pos[it->second];
    };

    const auto& [id1, t1] = anchors[0];
    const auto& [id2, t2] = anchors[1];
    const auto& [id3, t3] = anchors[2];

    std::string answer;
    for(bool flip : {false, true})
    {
        auto z = [&](const std::string& id) { return flip ? std::conj(at(id)) : at(id); };
        const auto k = (t2 - t1) / (z(id2) - z(id1));
        const auto t = t1 - k * z(id1);
        if(std::abs(k * z(id3) + t - t3) > 1e-6) continue;  // third anchor misses

        const auto p = k * z(query) + t;
        const auto x = std::llround(p.real()), y = std::llround(p.imag());
        std::string result = std::to_string(x) + "," + std::to_string(y);
        if(!answer.empty() && answer != result)
        {
            throw std::runtime_error("anchors don't fix the orientation uniquely");
        }
        answer = result;
    }
    if(answer.empty()) throw std::runtime_error("no rotation/flip fits the anchors");
    return answer;
}

static std::string part2(const Graph& g)
{
    // The example input doesn't fit the real anchors; report that instead of crashing.
    try
    {
        return place(g, kAnchors, kQueryId);
    }
    catch(const std::exception& e)
    {
        return std::string("n/a (") + e.what() + ")";
    }
}

int main(int argc, char** argv)
{
    const Graph g = parse(read_lines(input_path(argc, argv)));
    run("Part 1", [&] { return part1(g); });
    run("Part 2", [&] { return part2(g); });
}
