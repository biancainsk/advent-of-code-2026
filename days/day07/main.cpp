// Advent of Code 2026 — Day 07
//
// Part 1: each line pins down one named location:
//     A is at 10606,13707          absolute coordinates
//     B is +17,-161 from A         offset from another location
//     D is between E and B         midpoint of two locations
// Lines can refer to locations defined further down, and some lines are
// distractors that SHOVEL never depends on. Find SHOVEL's coordinates.
//
// Store every rule by name, then resolve SHOVEL on demand: work out each
// location it depends on and cache the results. Locations
// SHOVEL doesn't need are never evaluated, so distractors are ignored
// automatically.
//
// Part 2: find X, which only follows from the rules when they're all solved
// together as a linear system (see the Part 2 section below).
#include "aoc.hpp"

#include <algorithm>
#include <map>
#include <numeric>
#include <optional>
#include <unordered_map>
#include <unordered_set>

using namespace aoc;

// Midpoints can land on half units, so coordinates are kept as exact
// fractions: value = num / 2^shift. No floating-point rounding.
struct Coord
{
    i64 x = 0, y = 0;
    int shift = 0;  // denominator is 2^shift

    static Coord at(i64 x, i64 y)
    {
        return {x, y, 0};
    }

    // Bring both to the same denominator.
    static void align(Coord& a, Coord& b)
    {
        while(a.shift < b.shift)
        {
            a.x *= 2;
            a.y *= 2;
            ++a.shift;
        }
        while(b.shift < a.shift)
        {
            b.x *= 2;
            b.y *= 2;
            ++b.shift;
        }
    }

    void reduce()
    {
        while(shift > 0 && x % 2 == 0 && y % 2 == 0)
        {
            x /= 2;
            y /= 2;
            --shift;
        }
    }

    friend Coord operator+(Coord a, Coord b)
    {
        align(a, b);
        Coord r{a.x + b.x, a.y + b.y, a.shift};
        r.reduce();
        return r;
    }

    static Coord midpoint(Coord a, Coord b)
    {
        align(a, b);
        Coord r{a.x + b.x, a.y + b.y, a.shift + 1};  // (a + b) / 2
        r.reduce();
        return r;
    }

    std::string str() const
    {
        if(shift == 0) return std::to_string(x) + "," + std::to_string(y);
        const double d = static_cast<double>(i64{1} << shift);
        return std::to_string(static_cast<double>(x) / d) + "," +
               std::to_string(static_cast<double>(y) / d);
    }
};

struct Rule
{
    enum Kind { Absolute, Offset, Between } kind;
    Coord value;            // Absolute: the point; Offset: the (dx, dy)
    std::string ref1, ref2; // Offset: ref1; Between: ref1 and ref2
};

using Rules = std::unordered_map<std::string, Rule>;

static Rules parse(const std::vector<std::string>& lines)
{
    Rules rules;
    for(const auto& line : lines)
    {
        if(line.empty()) continue;
        std::istringstream in(line);
        std::string name, is, word;
        in >> name >> is >> word;
        if(word == "at")                             // "A is at x,y"
        {
            std::string xy;
            in >> xy;
            auto v = ints(xy);                       // only the coordinates, not the name
            rules[name] = {Rule::Absolute, Coord::at(v[0], v[1]), "", ""};
        }
        else if(word == "between")                   // "D is between E and B"
        {
            std::string a, and_, b;
            in >> a >> and_ >> b;
            rules[name] = {Rule::Between, {}, a, b};
        }
        else                                         // "B is +17,-161 from A"
        {
            auto v = ints(word);                     // ints() reads "-161"; '+' is skipped
            std::string from, ref;
            in >> from >> ref;
            rules[name] = {Rule::Offset, Coord::at(v[0], v[1]), ref, ""};
        }
    }
    return rules;
}

// Resolves locations with an explicit stack instead of recursion, so even a
// chain of hundreds of thousands of dependencies can't overflow the call stack.
class Resolver
{
public:
    explicit Resolver(const Rules& rules) : rules_(rules) {}

    Coord get(const std::string& target)
    {
        std::vector<std::string> stack{target};
        while(!stack.empty())
        {
            const std::string name = stack.back();
            if(done_.count(name))
            {
                stack.pop_back();
                continue;
            }

            auto rule = rules_.find(name);
            if(rule == rules_.end()) throw std::runtime_error("no rule for " + name);
            const Rule& r = rule->second;

            // Push any dependency that isn't known yet; come back to `name` later.
            bool waiting = false;
            for(const std::string* ref : {&r.ref1, &r.ref2})
            {
                if(ref->empty() || done_.count(*ref)) continue;
                if(on_stack_.count(*ref))
                {
                    throw std::runtime_error("circular definition involving " + *ref);
                }
                stack.push_back(*ref);
                waiting = true;
            }
            if(waiting)
            {
                on_stack_.insert(name);
                continue;
            }

            switch(r.kind)
            {
            case Rule::Absolute: done_[name] = r.value; break;
            case Rule::Offset:   done_[name] = done_.at(r.ref1) + r.value; break;
            case Rule::Between:
                done_[name] = Coord::midpoint(done_.at(r.ref1), done_.at(r.ref2));
                break;
            }
            on_stack_.erase(name);
            stack.pop_back();
        }
        return done_.at(target);
    }

private:
    const Rules& rules_;
    std::unordered_map<std::string, Coord> done_;
    std::unordered_set<std::string> on_stack_;  // waiting on dependencies (cycle check)
};

static std::string part1(const Rules& rules)
{
    return Resolver(rules).get("SHOVEL").str();
}

// ---------------------------------------------------------------------------
// Part 2: where is X?
//
// X exists ("X is -135,-271 from DKV"), but the step-by-step resolver can't
// reach it, because many names are defined several times and some are only
// ever *referenced*. The trick is to treat every line as a linear equation:
//     A is at x,y            A           = (x, y)
//     A is +dx,+dy from B    A - B       = (dx, dy)
//     A is between B and C   2A - B - C  = (0, 0)
// and solve them all together. Unknowns can cancel out: e.g. DKV is the
// midpoint of two locations that can't be found individually, yet their
// midpoint can. Gaussian elimination finds every location the equations pin
// down, X included.
//
// x and y obey identical equations, so each row carries a 2D right-hand side.
// Arithmetic is exact (fractions); the numbers involved stay small.
// ---------------------------------------------------------------------------

struct Rational
{
    i64 num = 0, den = 1;

    Rational(i64 n = 0, i64 d = 1) : num(n), den(d)
    {
        normalize();
    }

    void normalize()
    {
        if(den < 0)
        {
            num = -num;
            den = -den;
        }
        const i64 g = std::gcd(num < 0 ? -num : num, den);
        if(g > 1)
        {
            num /= g;
            den /= g;
        }
    }

    bool zero() const
    {
        return num == 0;
    }

    friend Rational operator+(Rational a, Rational b)
    {
        return {a.num * b.den + b.num * a.den, a.den * b.den};
    }

    friend Rational operator-(Rational a, Rational b)
    {
        return {a.num * b.den - b.num * a.den, a.den * b.den};
    }

    friend Rational operator*(Rational a, Rational b)
    {
        return {a.num * b.num, a.den * b.den};
    }

    friend Rational operator/(Rational a, Rational b)
    {
        return {a.num * b.den, a.den * b.num};
    }

    std::string str() const
    {
        return den == 1 ? std::to_string(num) : std::to_string(num) + "/" + std::to_string(den);
    }
};

// One equation: sum(coef[v] * var[v]) = rhs, with rhs = (x, y).
struct Row
{
    std::map<int, Rational> coef;  // only non-zero coefficients
    Rational rx, ry;

    // this -= f * other
    void subtract(const Row& other, Rational f)
    {
        for(const auto& [v, c] : other.coef)
        {
            Rational next = coef[v] - f * c;
            if(next.zero())
            {
                coef.erase(v);
            }
            else
            {
                coef[v] = next;
            }
        }
        rx = rx - f * other.rx;
        ry = ry - f * other.ry;
    }
};

class LinearSystem
{
public:
    int var(const std::string& name)
    {
        auto [it, inserted] = ids_.try_emplace(name, static_cast<int>(ids_.size()));
        return it->second;
    }

    // Add one equation and immediately reduce it against everything so far
    // (Gauss-Jordan elimination, one row at a time).
    void add(Row row)
    {
        for(bool again = true; again;)  // remove every existing pivot variable
        {
            again = false;
            for(const auto& [v, c] : row.coef)
            {
                if(auto p = pivot_.find(v); p != pivot_.end())
                {
                    row.subtract(rows_[p->second], c);
                    again = true;
                    break;
                }
            }
        }
        if(row.coef.empty())  // equation followed from earlier ones
        {
            if(!row.rx.zero() || !row.ry.zero())
            {
                throw std::runtime_error("the location rules contradict each other");
            }
            return;
        }
        // New pivot: scale its coefficient to 1 and clear it from older rows.
        const auto [v, c] = *row.coef.begin();
        const Rational inv = Rational(1) / c;
        for(auto& [_, cc] : row.coef) cc = cc * inv;
        row.rx = row.rx * inv;
        row.ry = row.ry * inv;
        for(auto& other : rows_)
        {
            if(auto it = other.coef.find(v); it != other.coef.end())
            {
                other.subtract(row, it->second);
            }
        }
        pivot_[v] = rows_.size();
        rows_.push_back(std::move(row));
    }

    // A location is pinned down once its row has no other unknowns left.
    std::optional<std::pair<Rational, Rational>> value(const std::string& name) const
    {
        auto id = ids_.find(name);
        if(id == ids_.end()) return std::nullopt;
        auto p = pivot_.find(id->second);
        if(p == pivot_.end() || rows_[p->second].coef.size() != 1) return std::nullopt;
        return std::pair{rows_[p->second].rx, rows_[p->second].ry};
    }

private:
    std::unordered_map<std::string, int> ids_;
    std::unordered_map<int, std::size_t> pivot_;  // variable -> row where it is the pivot
    std::vector<Row> rows_;
};

static LinearSystem build_system(const std::vector<std::string>& lines)
{
    LinearSystem sys;
    for(const auto& line : lines)
    {
        if(line.empty()) continue;
        std::istringstream in(line);
        std::string name, is, word;
        in >> name >> is >> word;
        Row row;
        auto bump = [&](const std::string& n, i64 k)
        {
            Rational& c = row.coef[sys.var(n)];
            c = c + Rational(k);
            if(c.zero()) row.coef.erase(sys.var(n));
        };
        if(word == "at")                          // A = (x, y)
        {
            std::string xy;
            in >> xy;
            auto v = ints(xy);
            bump(name, 1);
            row.rx = v[0];
            row.ry = v[1];
        }
        else if(word == "between")                // 2A - B - C = 0
        {
            std::string b, and_, c;
            in >> b >> and_ >> c;
            bump(name, 2);
            bump(b, -1);
            bump(c, -1);
        }
        else                                      // A - B = (dx, dy)
        {
            auto v = ints(word);
            std::string from, ref;
            in >> from >> ref;
            bump(name, 1);
            bump(ref, -1);
            row.rx = v[0];
            row.ry = v[1];
        }
        sys.add(std::move(row));
    }
    return sys;
}

static std::string part2(const std::vector<std::string>& lines)
{
    try
    {
        const auto x = build_system(lines).value("X");
        if(!x) return "n/a (X is not determined by the rules)";
        return x->first.str() + "," + x->second.str();
    }
    catch(const std::exception& e)
    {
        return std::string("n/a (") + e.what() + ")";
    }
}

int main(int argc, char** argv)
{
    const auto lines = read_lines(input_path(argc, argv));
    const Rules rules = parse(lines);
    run("Part 1", [&] { return part1(rules); });
    run("Part 2", [&] { return part2(lines); });
}
