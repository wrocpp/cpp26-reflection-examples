// verify: gcc-only
// A MODEL of the technique behind CppReflectUI's contrast check: not the library's code, no LVGL, no CppReflectUI.
// The compiler walks a constexpr tree, carries the ground and the text colour down, and stops the build when a label
// is under 4.5 to 1. The message is built at compile time and names both colours.
// Build: g++ -std=c++26 contrast_model.cpp
// Prints: each label of two screens with its colours and ratio. Exits 0.
// The second screen has LVGL's own blue and is asserted to FAIL, so the default build stays green.
// Limits: opaque grounds and one state only. No themes, no half-transparent colours, no pictures or gradients.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace model {

using rgb = unsigned;  // 0xRRGGBB

constexpr rgb white       = 0xffffff;
constexpr rgb page_grey   = 0xf5f5f5;  // the ground of an LVGL screen
constexpr rgb ink         = 0x212121;  // the text of an LVGL screen
constexpr rgb lvgl_blue   = 0x2196f3;  // the default blue of LVGL's theme
constexpr rgb darker_blue = 0x1565c0;  // what crui::display starts that theme with

constexpr double enough = 4.5;  // WCAG 2.2, success criterion 1.4.3, asked here of every size of text

// Every view here is of a string literal or of an array with static storage.
struct node {
    std::string_view label{};     // the words of a label; empty for a box
    std::optional<rgb> ground{};  // unset: what lies under shows through
    std::optional<rgb> text{};    // unset: the colour of the parent
    std::span<const node> kids{};
};

struct colours {
    rgb ground;
    rgb text;
};

constexpr colours on_the_screen{.ground = page_grey, .text = ink};  // what LVGL's screen gives its widgets

struct pair_found {
    std::string_view label;
    colours seen;
    double ratio;
};

// Relative luminance and contrast, with the constants of WCAG 2.2.
constexpr double linear(rgb channel) {
    constexpr double full = 255.0, straight_until = 0.04045, slope = 12.92, offset = 0.055, exponent = 2.4;
    const double c = channel / full;
    return c <= straight_until ? c / slope : std::pow((c + offset) / (1 + offset), exponent);
}

constexpr double luminance(rgb c) {
    constexpr double red = 0.2126, green = 0.7152, blue = 0.0722;
    constexpr rgb byte     = 0xff;
    constexpr int red_at   = 16;
    constexpr int green_at = 8;
    return red * linear((c >> red_at) & byte) + green * linear((c >> green_at) & byte) + blue * linear(c & byte);
}

constexpr double contrast(rgb a, rgb b) {
    constexpr double flare = 0.05;
    const double la = luminance(a), lb = luminance(b);
    return (std::max(la, lb) + flare) / (std::min(la, lb) + flare);
}

// The walk. It runs in the compiler for the assertions and at run time for the printout.
constexpr void walk(const node& n, colours above, auto&& seen) {
    const colours here{.ground = n.ground.value_or(above.ground), .text = n.text.value_or(above.text)};
    if (!n.label.empty())
        seen(pair_found{.label = n.label, .seen = here, .ratio = contrast(here.text, here.ground)});
    for (const node& kid : n.kids) walk(kid, here, seen);
}

constexpr std::optional<pair_found> first_unreadable(const node& screen) {
    std::optional<pair_found> bad;
    walk(screen, on_the_screen, [&bad](const pair_found& p) {
        if (!bad && p.ratio < enough) bad = p;  // compared before any rounding
    });
    return bad;
}

constexpr unsigned ten = 10;

constexpr std::string digits(unsigned n) {
    return (n < ten ? std::string{} : digits(n / ten)) + static_cast<char>('0' + n % ten);
}

// Cuts to one decimal and never rounds up, so 4.49 does not read as 4.5.
constexpr std::string tenths(double v) {
    const auto n = static_cast<unsigned>(v * ten);
    return digits(n / ten) + "." + digits(n % ten);
}

constexpr std::string hex(rgb c) {
    constexpr int nibble = 4, first = 20;
    constexpr rgb low_nibble = 0xf;
    std::string out          = "#";
    for (int shift = first; shift >= 0; shift -= nibble) out += "0123456789abcdef"[(c >> shift) & low_nibble];
    return out;
}

consteval std::string message(const node& screen) {
    const auto bad = first_unreadable(screen);
    if (!bad) return {};
    return "model: the label '" + std::string(bad->label) + "' cannot be read: " + hex(bad->seen.text) + " on " +
           hex(bad->seen.ground) + " is a contrast of " + tenths(bad->ratio) +
           ", and text needs " + tenths(enough) + ". Change its text colour or its ground.";
}

constexpr node print_word[]{{.label = "Print"}};

constexpr node fixed_parts[]{{.label = "Printer"}, {.ground = darker_blue, .text = white, .kids = print_word}};
constexpr node fixed_screen{.kids = fixed_parts};

constexpr node stock_parts[]{{.label = "Printer"}, {.ground = lvgl_blue, .text = white, .kids = print_word}};
constexpr node stock_screen{.kids = stock_parts};

static_assert(!first_unreadable(fixed_screen), message(fixed_screen));
static_assert(first_unreadable(stock_screen), "white on LVGL's own blue has to be refused");

constexpr int label_column = 8;

void report(const char* name, const node& screen) {
    std::printf("%s\n", name);
    walk(screen, on_the_screen, [](const pair_found& p) {
        std::printf("  %-*.*s %s on %s is %s to 1%s\n", label_column, static_cast<int>(p.label.size()), p.label.data(),
                    hex(p.seen.text).c_str(), hex(p.seen.ground).c_str(), tenths(p.ratio).c_str(),
                    p.ratio < enough ? ", refused" : "");
    });
}

}  // namespace model

int main() {
    model::report("darker blue", model::fixed_screen);
    model::report("LVGL's blue", model::stock_screen);
}
