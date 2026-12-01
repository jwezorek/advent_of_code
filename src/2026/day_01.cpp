
#include "../util/util.h"
#include "y2026.h"
#include <filesystem>
#include <functional>
#include <print>
#include <ranges>
#include <unordered_map>
#include <algorithm>
#include <tuple>

namespace r = std::ranges;
namespace rv = std::ranges::views;

/*------------------------------------------------------------------------------------------------*/

namespace {

    int prod_of_three_from_sorted_histogram(const std::vector<int>& inp, bool ascending) {
        std::unordered_map<int, int> counts;
        for (const auto& i : inp) {
            ++counts[i];
        }
        auto counts_vec = counts | rv::transform(
            [](const auto& pair)->std::tuple<int, int> {
                    return { pair.first, pair.second };
                }
            )| r::to<std::vector>();
        r::sort(counts_vec,
            [ascending](const auto& lhs, const auto& rhs)->bool {
                if (ascending) {
                    return std::get<1>(lhs) < std::get<1>(rhs);
                } else {
                    return std::get<1>(lhs) > std::get<1>(rhs);
                }
            }
        );
        return r::fold_left(counts_vec | rv::take(3) | rv::keys,
            1,
            std::multiplies<int>()
        );
    }

}

void aoc::y2026::day_01(const std::string& title) {

    auto inp = aoc::file_to_string_vector(
            aoc::input_path(2026, 1)
        ) | rv::transform(
            [](const auto& str)->int {
                return std::stoi(str);
            }
        ) | r::to<std::vector>();

    std::println("--- Day 1: {} ---", title);
    std::println("  part 1: {}", prod_of_three_from_sorted_histogram(inp, false) );
    std::println("  part 2: {}", prod_of_three_from_sorted_histogram(inp, true) );
    
}
