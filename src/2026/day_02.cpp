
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
        const std::string cmds = "roygbv";
        const static std::unordered_map<char, int> pos_tbl = {
            { 'r', 0 },{ 'o', 1 },{ 'y', 2 },{ 'g', 3 },{ 'b', 4 },{ 'v', 5 }
        };

        int count = 0;
        int pos = pos_tbl.at(from);
        for (int i = 1; i < 6; ++i) {
            ++count;
            auto idx = (pos + i) % 6;
            if (cmds[idx] == to) {
                break;
            }
        }

        return count;
    }

    int total_distance_of_waypoints(const std::string& cmds) {
        int total_dist = 0;
        char curr_loc = 'r';
        for (const auto cmd : cmds) {
            total_dist += distance_between_waypoints(curr_loc, cmd);
            curr_loc = cmd;
        }
        return total_dist;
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
