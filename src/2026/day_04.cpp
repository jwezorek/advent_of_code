
#include "../util/util.h"
#include "y2026.h"
#include <filesystem>
#include <functional>
#include <print>
#include <ranges>
#include <unordered_set>

namespace r = std::ranges;
namespace rv = std::ranges::views;

/*------------------------------------------------------------------------------------------------*/

namespace {

    std::vector<std::string> pattern_groups(const std::string& pattern, int n) {
        return pattern | rv::chunk(n) | rv::transform(
            [n](auto&& chunk) {
                auto s = chunk | r::to<std::string>();
                s.resize(n, '?');
                return s;
            }
        ) | r::to<std::vector<std::string>>();
    }

    int num_types_of_non_question_mark_chars(const std::string& str) {
        auto chars = str | rv::filter([](char c) { 
                return c != '?'; 
                }
            ) | r::to<std::unordered_set<char>>();
        return static_cast<int>(chars.size());
    }

    bool groups_can_be_satisfied(const std::vector<std::string>& groups) {
        for (size_t i = 0; i < groups.front().size(); ++i) {
            auto ith_chars = groups | rv::transform(
                    [i](auto&& str) { 
                        return str[i]; 
                    }
                ) | r::to<std::string>();
            if (num_types_of_non_question_mark_chars(ith_chars) > 1) {
                return false;
            }
        }
        return true;
    }

    int shortest_instruction_seq(const std::string& pattern) {
        int n = static_cast<int>(pattern.size());
        for (int i = 1; i < n; ++i) {
            auto groups = pattern_groups(pattern, i);
            if (groups_can_be_satisfied(groups)) {
                return i;
            }
        }
        return n;
    }
}

void aoc::y2026::day_04(const std::string& title) {

    auto inp = aoc::file_to_string_vector(
            aoc::input_path(2026, 4)
        ); 

    std::println("--- Day 4: {} ---", title);

    std::println("  part 1: {}",
        r::fold_left(
            inp | rv::transform(
                [](auto&& s) { 
                    return shortest_instruction_seq(s); 
                }
            ),
            0,
            std::plus<>()
        )
    );

    std::println("  part 2: {}", 
        shortest_instruction_seq(
            inp | rv::join | r::to<std::string>()
        )
    );
    
}
