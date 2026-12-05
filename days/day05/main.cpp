// Advent of Code 2026 — Day 05
//
// Part 1: a calculator display starts at 0. Using at most three button
// presses, find every distinct value the display can show (0 included) and
// sum them.
//
// Buttons:   [A]      append the digits of A (a display of 0 becomes A)
//            [*A]     multiply by A
//            [/A]     divide by A, rounding down
//            [A->B]   replace every "A" in the digits with "B"
//            [oct]    show the octal digits of the value
//            [bksp]   drop the last digit (a single digit becomes 0)
//
// Appending and multiplying make numbers grow fast, so values are kept as
// decimal strings with no fixed size limit, instead of a 64-bit integer that
// could silently overflow.
#include "aoc.hpp"
#include <set>

using namespace aoc;

// ---------------------------------------------------------------------------
// Unbounded non-negative integers as decimal strings ("0", "123", ...).
// ---------------------------------------------------------------------------
namespace dec
{

// Strip leading zeros; an empty string becomes "0".
std::string normalize(std::string s)
{
    auto first = s.find_first_not_of('0');
    return first == std::string::npos ? "0" : s.substr(first);
}

std::string mul(const std::string& a, u64 m)
{
    if (a == "0" || m == 0) return "0";
    std::string out;
    u64 carry = 0;  // fine while m < ~1e17; button numbers are small
    for(auto it = a.rbegin(); it != a.rend(); ++it)
    {
        carry += static_cast<u64>(*it - '0') * m;
        out += static_cast<char>('0' + static_cast<int>(carry % 10));
        carry /= 10;
    }
    while(carry)
    {
        out += static_cast<char>('0' + static_cast<int>(carry % 10));
        carry /= 10;
    }
    return normalize(std::string(out.rbegin(), out.rend()));
}

// Long division by a small divisor; returns the quotient, stores the remainder.
std::string div(const std::string& a, u64 d, u64* rem = nullptr)
{
    std::string q;
    u64 r = 0;
    for(char c : a)
    {
        r = r * 10 + static_cast<unsigned>(c - '0');
        q += static_cast<char>('0' + static_cast<int>(r / d));
        r %= d;
    }
    if(rem) *rem = static_cast<u64>(r);
    return normalize(q);
}

std::string add(const std::string& a, const std::string& b)
{
    std::string out;
    int carry = 0;
    for(std::size_t i = 0; i < std::max(a.size(), b.size()) || carry; ++i)
    {
        int s = carry;
        if (i < a.size()) s += a[a.size() - 1 - i] - '0';
        if (i < b.size()) s += b[b.size() - 1 - i] - '0';
        out += static_cast<char>('0' + s % 10);
        carry = s / 10;
    }
    return normalize(std::string(out.rbegin(), out.rend()));
}

std::string to_octal_digits(std::string a)
{
    if (a == "0") return "0";
    std::string out;
    while(a != "0")
    {
        u64 r = 0;
        a = div(a, 8, &r);
        out += static_cast<char>('0' + r);
    }
    return std::string(out.rbegin(), out.rend());
}

}  // namespace dec

// ---------------------------------------------------------------------------
// Buttons
// ---------------------------------------------------------------------------
struct Button
{
    enum Kind { Append, Mul, Div, Replace, Oct, Bksp } kind;
    std::string a, b;  // operands as digit strings
};

static std::vector<Button> parse(const std::string& text)
{
    std::vector<Button> buttons;
    for(std::size_t i = text.find('['); i != std::string::npos; i = text.find('[', i))
    {
        auto close = text.find(']', i);
        std::string tok = text.substr(i + 1, close - i - 1);
        i = close;
        if(tok == "oct")       buttons.push_back({Button::Oct, "", ""});
        else if(tok == "bksp") buttons.push_back({Button::Bksp, "", ""});
        else if(tok[0] == '*') buttons.push_back({Button::Mul, tok.substr(1), ""});
        else if(tok[0] == '/')
        {
            if(dec::normalize(tok.substr(1)) == "0")
            {
                throw std::runtime_error("division by zero in button [" + tok + "]");
            }
            buttons.push_back({Button::Div, tok.substr(1), ""});
        }
        else if(auto arrow = tok.find("->"); arrow != std::string::npos)
        {
            // An empty search string would match at every position without
            // advancing, so the replace loop in press() would never end.
            if(arrow == 0)
            {
                throw std::runtime_error("empty search string in button [" + tok + "]");
            }
            buttons.push_back({Button::Replace, tok.substr(0, arrow), tok.substr(arrow + 2)});
        }
        else
        {
            buttons.push_back({Button::Append, tok, ""});
        }
    }
    return buttons;
}

static std::string press(const std::string& v, const Button& btn)
{
    switch(btn.kind)
    {
    case Button::Append:
        return v == "0" ? dec::normalize(btn.a) : v + btn.a;
    case Button::Mul:
        return dec::mul(v, std::stoull(btn.a));
    case Button::Div:
        return dec::div(v, std::stoull(btn.a));
    case Button::Replace:
    {
        std::string out;
        for(std::size_t i = 0; i < v.size();)
        {
            if(v.compare(i, btn.a.size(), btn.a) == 0)
            {
                out += btn.b; i += btn.a.size();
            }
            else out += v[i++];
        }
        return dec::normalize(out);
    }
    case Button::Oct:
        return dec::to_octal_digits(v);
    case Button::Bksp:
        return v.size() <= 1 ? "0" : v.substr(0, v.size() - 1);
    }
    return v;
}

// Every value reachable with at most `max_presses` presses.
static std::set<std::string> reachable(const std::vector<Button>& buttons, int max_presses)
{
    std::set<std::string> seen{"0"};
    std::set<std::string> frontier{"0"};
    for(int step = 0; step < max_presses; ++step)
    {
        std::set<std::string> next;
        for(const auto& v : frontier)
        {
            for(const auto& btn : buttons)
            {
                next.insert(press(v, btn));
            }
        }
        // Only expand values not seen at a shallower depth: their successors
        // within the remaining presses are already covered.
        frontier.clear();
        for(auto& v : next)
        {
            if(seen.insert(v).second)
            {
                frontier.insert(v);
            }
        }
    }
    return seen;
}

static std::string part1(const std::vector<Button>& buttons)
{
    std::string sum = "0";
    for(const auto& v : reachable(buttons, 3))
    {
        sum = dec::add(sum, v);
    }
    return sum;
}

// Part 2: any number of presses, but the screen holds at most four digits;
// a press that would need more digits does nothing. That leaves only 10,000
// possible values (0..9999), so a plain BFS over all of them is enough.
// It reuses press() from Part 1 and just throws away results that are too long.
static std::string part2(const std::vector<Button>& buttons)
{
    constexpr std::size_t kMaxDigits = 4;
    std::vector<bool> seen(10'000, false);
    std::vector<std::string> queue{"0"};
    seen[0] = true;
    i64 sum = 0;

    for(std::size_t head = 0; head < queue.size(); ++head)
    {
        const std::string v = queue[head];
        sum += std::stoll(v);
        for(const auto& btn : buttons)
        {
            std::string next = press(v, btn);
            if(next.size() > kMaxDigits) continue;  // the button does nothing
            const auto n = static_cast<std::size_t>(std::stoi(next));
            if(!seen[n])
            {
                seen[n] = true;
                queue.push_back(std::move(next));
            }
        }
    }
    return std::to_string(sum);
}

int main(int argc, char** argv)
{
    const auto buttons = parse(read_file(input_path(argc, argv)));
    run("Part 1", [&] { return part1(buttons); });
    run("Part 2", [&] { return part2(buttons); });
}