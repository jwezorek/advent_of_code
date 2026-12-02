
#include "../util/util.h"
#include "y2026.h"
#include <filesystem>
#include <functional>
#include <print>
#include <ranges>
#include <unordered_map>

namespace r = std::ranges;
namespace rv = std::ranges::views;

/*------------------------------------------------------------------------------------------------*/

namespace {

    int distance_between_waypoints(char from, char to) {

        if (from == to) {
            return 6;
        }

        const static std::unordered_map<char, int> pos_tbl = {
            { 'r', 0 },{ 'o', 1 },{ 'y', 2 },{ 'g', 3 },{ 'b', 4 },{ 'v', 5 }
        };

        return ((pos_tbl.at(to) - pos_tbl.at(from)) + 6) % 6;
    }

    int total_distance_of_waypoints(const std::string& inp) {
        auto cmds = 'r' + inp;
        return r::fold_left(
            cmds | rv::adjacent<2> | rv::transform(
                [](auto&& pair)->int {
                    auto [from, to] = pair;
                    return distance_between_waypoints(from, to);
                }
            ),
            0,
            std::plus<int>()
        );
    }

    std::string sort_by_rvbgyo(const std::string& str) {
        auto cmds = str;
        const static std::unordered_map<char, int> pos_tbl = {
            { 'r', 0 },{ 'v', 1 },{ 'b', 2 },{ 'g', 3 },{ 'y', 4 },{ 'o', 5 }
        };
        r::sort(cmds,
            [&](char lhs, char rhs) {
                return pos_tbl.at(lhs) < pos_tbl.at(rhs);
            }
        );
        return cmds;
    }
}

void aoc::y2026::day_02(const std::string& title) {

    auto inp = aoc::trim(
        aoc::file_to_string(
            aoc::input_path(2026, 2)
        )
    );

    std::println("--- Day 2: {} ---", title);
    std::println("  part 1: {}", total_distance_of_waypoints( inp ));
    std::println("  part 2: {}", 
        total_distance_of_waypoints(
            sort_by_rvbgyo( inp )
        )
    );
    
}
