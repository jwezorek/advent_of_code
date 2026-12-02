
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
        static std::unordered_map<char, int> pos_tbl = {
            { 'r', 0 },
            { 'o', 1 },
            { 'y', 2 },
            { 'g', 3 },
            { 'b', 4 },
            { 'v', 5 }
        };

        static std::unordered_map<std::string, int> tbl;
        std::string key = std::vector<char>{ from, to } | r::to<std::string>();
        if (tbl.contains(key)) {
            return tbl[key];
        }
        int count = 0;
        int pos = pos_tbl[from];
        for (int i = 1; i < 6; ++i) {
            ++count;
            auto idx = (pos + i) % 6;
            if (cmds[idx] == to) {
                break;
            }
        }
        tbl[key] = count;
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
}

void aoc::y2026::day_02(const std::string& title) {

    auto inp = aoc::trim(
        aoc::file_to_string(
            aoc::input_path(2026, 2)
        )
    );

    std::println("--- Day 2: {} ---", title);
    std::println("  part 1: {}", total_distance_of_waypoints( inp ));
    std::println("  part 2: {}", 0);
    
}
