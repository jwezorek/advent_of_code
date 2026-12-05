
#include "../util/util.h"
#include "y2026.h"
#include <filesystem>
#include <functional>
#include <print>
#include <ranges>
#include <unordered_set>
#include <stack>

namespace r = std::ranges;
namespace rv = std::ranges::views;

/*------------------------------------------------------------------------------------------------*/

namespace {
    enum class button_type {
        append,
        multiply,
        divide,
        replace,
        octal,
        backspace
    };

    struct button {
        button_type op;
        int arg1;
        int arg2;
    };

    button parse_button(const std::string& inp) {
        auto values = aoc::extract_numbers(inp);
        if (inp.contains("*")) {
            return { button_type::multiply, values.front(), 0 };
        }
        if (inp.contains("/")) {
            return { button_type::divide, values.front(), 0 };
        }
        if (inp.contains("->")) {
            return { button_type::replace, values.front(), values.back() };
        }
        if (inp.contains("oct")) {
            return { button_type::octal, 0, 0 };
        }
        if (inp.contains("bksp")) {
            return { button_type::backspace, 0, 0 };
        }
        return { button_type::append, values.front(), 0 };
    }

    int replace(int value, int replacee, int replace_with) {
        auto str = std::to_string(value);
        auto from = std::to_string(replacee);
        auto to = std::to_string(replace_with);

        size_t pos = 0;
        while ((pos = str.find(from, pos)) != std::string::npos) {
            str.replace(pos, from.size(), to);
            pos += to.size();
        }

        return std::stoi(str);
    }

    int to_octal(int value) {
        return std::stoi(std::format("{:o}", value));
    }

    int do_backspace(int value) {
        if (value < 10) {
            return 0;
        }
        return value / 10;
    }

    int do_button_press(const button& btn, int v, bool four_digits = false) {
        int new_value = 0;
        switch (btn.op) {
            case button_type::append:
                new_value = v * 10 + btn.arg1;
                break;
            case button_type::multiply:
                new_value = v * btn.arg1;
                break;
            case button_type::divide:
                new_value = v / btn.arg1;
                break;
            case button_type::replace:
                new_value = replace(v, btn.arg1, btn.arg2);
                break;
            case button_type::octal:
                new_value = to_octal(v);
                break;
            case button_type::backspace:
                new_value = do_backspace(v);
                break;
        }
        if (!four_digits) {
            return new_value;
        }
        return (new_value < 10000) ? new_value : v;
    }

    std::vector<button> parse_buttons(const std::string& inp) {
        return aoc::split(inp, ' ') | rv::transform(parse_button) | r::to<std::vector>();
    }

    std::vector<std::vector<int>> permutations_with_repetition(int n, int k) {
        std::vector<std::vector<int>> result;
        std::vector<int> current(k);

        auto generate = [&](auto&& self, int pos) -> void {
            if (pos == k) {
                result.push_back(current);
                return;
            }

            for (int i = 0; i < n; ++i) {
                current[pos] = i;
                self(self, pos + 1);
            }
            };

        generate(generate, 0);
        return result;
    }

    int do_part_1(const std::vector<button>& btns) {

        std::unordered_set<int> values;
        auto permutations = permutations_with_repetition(static_cast<int>(btns.size()), 3);
        for (const auto& permutation : permutations) {
            int value = 0;
            for (auto i : permutation) {
                value = do_button_press(btns[i], value);
            }
            values.insert(value);
        }

        return r::fold_left(
            values,
            0,
            std::plus<>()
        );
    }

    int do_part_2(const std::vector<button>& btns) {

        std::unordered_set<int> values;
        std::stack<int> stack;
        stack.push(0);

        while (!stack.empty()) {
            int current = stack.top();
            stack.pop();

            if (values.contains(current)) {
                continue;
            }
            values.insert(current);
            for (const auto& btn : btns) {
                stack.push(do_button_press(btn, current, true));
            }
        }

        return r::fold_left(
            values,
            0,
            std::plus<>()
        );
    }
}

void aoc::y2026::day_05(const std::string& title) {

    auto inp = parse_buttons(
        aoc::file_to_string(
            aoc::input_path(2026, 5)
        )
    ); 

    std::println("--- Day 5: {} ---", title);
    std::println("  part 1: {}", do_part_1(inp) );
    std::println("  part 2: {}", do_part_2(inp) );
    
}
