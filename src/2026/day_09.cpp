
#include "../util/util.h"
#include "../util/vec2.h"
#include "y2026.h"
#include <filesystem>
#include <functional>
#include <print>
#include <ranges>
#include <unordered_map>
#include <map>
#include <queue>
#include <string_view>

namespace r = std::ranges;
namespace rv = std::ranges::views;

/*------------------------------------------------------------------------------------------------*/

namespace {

    using vec2 = aoc::vec2<int>;
    using grid = std::vector<std::string>;

    enum class direction {
        north = 0, east, south, west
    };

    auto directions() {
        return rv::iota(0, 4) | rv::transform(
            [](auto i)->direction {
                return static_cast<direction>(i);
            }
        );
    }

    vec2 offset_from_dir(direction dir) {
        static const std::unordered_map<direction, vec2> tbl{
            { direction::north,{ 0, -1 } },
            { direction::east,{ 1, 0 } },
            { direction::south,{ 0,1 } },
            { direction::west,{ -1,0 } }
        };
        return tbl.at(dir);
    }

    direction opposite_dir(direction dir) {
        static const std::unordered_map<direction, direction> tbl{
            { direction::north, direction::south },
            { direction::east,direction::west },
            { direction::south, direction::north },
            { direction::west,direction::east }
        };
        return tbl.at(dir);
    }

    std::tuple<int, int> dimensions(const grid& g) {
        return { g.empty() ? 0 : static_cast<int>(g.front().size()), static_cast<int>(g.size()) };
    }

    bool is_in_grid(const grid& g, const vec2& loc) {
        auto [wd, hgt] = dimensions(g);
        return (loc.x >= 0 && loc.x < wd && loc.y >= 0 && loc.y < hgt);
    }

    bool is_blocked(char tile, direction dir) {
        static const std::unordered_map<char, std::vector<direction>> tbl{
            { '.', {} },
            { '#', directions() | r::to<std::vector>()},
            { 'L',{ direction::west, direction::south } },
            { 'J',{ direction::east, direction::south } },
            { '7',{ direction::north, direction::east } },
            { 'F',{ direction::north, direction::west } },
            { '|',{ direction::east, direction::west } },
            { '-',{ direction::north, direction::south } }
        };
        return r::contains(tbl.at(tile), dir);
    }

    bool is_open(char tile, direction dir) {
        return !is_blocked(tile, dir);
    }

    bool is_trace_tile(char tile) {
        static const std::unordered_set<char> set = { 'L','J','7','F','|','-' };
        return set.contains(tile);
    }

    bool is_blocked(const grid& g, const vec2& loc, direction dir) {
        auto neighbor = loc + offset_from_dir(dir);
        if (!is_in_grid(g, neighbor)) {
            return true;
        }
        auto neighbor_tile = g[neighbor.y][neighbor.x];
        if (neighbor_tile == '.') {
            return false;
        }
        return is_blocked(neighbor_tile, opposite_dir(dir));
    }

    std::vector<direction> blocked_neighbors(const grid& g, const vec2& loc) {
        return directions() | rv::filter(
            [&](direction dir)->bool {
                return is_blocked(g, loc, dir);
            }
        ) | r::to<std::vector>();
    }

    std::vector<vec2> neighbors(const grid& g, const vec2& loc) {
        return directions() | rv::transform(
            [&](direction d)->vec2 {
                return loc + offset_from_dir(d);
            }
        ) | rv::filter(
            [&](vec2 v)->bool {
                return is_in_grid(g, v);
            }
        ) | r::to<std::vector>();
    }

    std::vector<direction> forced_connections(const grid& g, const vec2& loc) {
        std::vector<direction> forced;
        for (auto dir : directions()) {
            auto neighbor = loc + offset_from_dir(dir);
            if (!is_in_grid(g, neighbor)) {
                continue;
            }
            auto tile = g[neighbor.y][neighbor.x];
            if (!is_trace_tile(tile)) {
                continue;
            }
            if (is_open(tile, opposite_dir(dir))) {
                forced.push_back(dir);
            }
        }
        return forced;
    }

    char tile_from_blocked_neighbors(direction dir1, direction dir2) {
        if (dir2 < dir1) {
            std::swap(dir1, dir2);
        }
        static const std::map<std::pair<direction, direction>, char> tbl{
            { { direction::north, direction::east }, '7' },
            { { direction::north, direction::south }, '-' },
            { { direction::north, direction::west }, 'F' },
            { { direction::east, direction::south }, 'J' },
            { { direction::east, direction::west }, '|' },
            { { direction::south, direction::west }, 'L' }
        };
        return tbl.at({ dir1,dir2 });
    }

    char tile_from_forced_connections(direction dir1, direction dir2) {
        if (dir2 < dir1) {
            std::swap(dir1, dir2);
        }
        static const std::map<std::pair<direction, direction>, char> tbl{
            { { direction::north, direction::east }, 'L' },
            { { direction::north, direction::south }, '|' },
            { { direction::north, direction::west }, 'J' },
            { { direction::east, direction::south }, 'F' },
            { { direction::east, direction::west }, '-' },
            { { direction::south, direction::west }, '7' }
        };
        return tbl.at({ dir1,dir2 });
    }

    int64_t score_grid(const grid& g) {
        auto [wd, hgt] = dimensions(g);
        static const std::unordered_map<char, int> tbl = {
            { '|' , 2 },{ '-' , 3 },{ 'F' , 5 },
            { '7' , 7 },{ 'L' , 11 },{ 'J' , 13 }
        };
        int64_t score = 0;
        for (int y = 0; y < hgt; ++y) {
            for (int x = 0; x < wd; ++x) {
                auto tile = g[y][x];
                if (tbl.contains(tile)) {
                    score += (1 + y + 1000LL * x) * tbl.at(tile);
                }
            }
        }
        return score;
    }

    [[nodiscard]] grid deduce_traces(grid g) {
        auto [wd, hgt] = dimensions(g);
        bool made_deduction = false;
        do {
            made_deduction = false;
            for (int y = 0; y < hgt; ++y) {
                for (int x = 0; x < wd; ++x) {
                    auto& tile = g[y][x];
                    if (tile != '.') {
                        continue;
                    }
                    auto loc = vec2{ x,y };
                    auto blocked = blocked_neighbors(g, loc);
                    if (blocked.size() == 2) {
                        tile = tile_from_blocked_neighbors(blocked.front(), blocked.back());
                        made_deduction = true;
                        continue;
                    }
                    auto forced = forced_connections(g, loc);
                    if (forced.size() == 2) {
                        tile = tile_from_forced_connections(forced.front(), forced.back());
                        made_deduction = true;
                        continue;
                    }
                }
            }
        } while (made_deduction);
        return g;
    }

    std::vector<vec2> map_empty_traces(const grid& g) {
        auto [wd, hgt] = dimensions(g);
        std::vector<vec2> map;
        for (int y = 0; y < hgt; ++y) {
            for (int x = 0; x < wd; ++x) {
                if (g[y][x] == '.') {
                    map.emplace_back(x, y);
                }
            }
        }
        return map;
    }

    std::string pack_state(const grid& g, const std::vector<vec2>& map) {
        std::string state;
        state.reserve(map.size());
        for (auto loc : map) {
            state.push_back(g[loc.y][loc.x]);
        }
        return state;
    }

    grid unpack_state(const grid& grid, const std::string& state, const std::vector<vec2>& map) {
        auto g = grid;
        for (size_t i = 0; i < map.size(); ++i) {
            auto loc = map[i];
            g[loc.y][loc.x] = state[i];
        }
        return g;
    }

    struct trace_analysis {
        int closed_loops = 0;
        bool has_open_traces = false;
    };

    trace_analysis inspect_traces(const grid& g) {
        trace_analysis result;
        auto [wd, hgt] = dimensions(g);
        std::vector<std::vector<bool>> seen(hgt, std::vector<bool>(wd));
        for (int y = 0; y < hgt; ++y) {
            for (int x = 0; x < wd; ++x) {
                if (seen[y][x] || !is_trace_tile(g[y][x])) {
                    continue;
                }
                std::vector<vec2> pending{{x, y}};
                bool closed = true;
                seen[y][x] = true;
                while (!pending.empty()) {
                    auto loc = pending.back();
                    pending.pop_back();
                    for (auto dir : directions()) {
                        if (!is_open(g[loc.y][loc.x], dir)) {
                            continue;
                        }
                        auto next = loc + offset_from_dir(dir);
                        if (is_blocked(g, loc, dir) || g[next.y][next.x] == '.') {
                            closed = false;
                        } else if (!seen[next.y][next.x]) {
                            seen[next.y][next.x] = true;
                            pending.push_back(next);
                        }
                    }
                }
                if (closed) {
                    ++result.closed_loops;
                } else {
                    result.has_open_traces = true;
                }
            }
        }
        return result;
    }

    std::vector<std::string> next_states(
            const grid& g, const std::string& state, const std::vector<vec2>& state_map) {
        for (size_t i = 0; i < state.size(); ++i) {
            if (state[i] != '.') {
                continue;
            }
            auto loc = state_map[i];
            auto forced = forced_connections(g, loc);
            if (forced.empty()) {
                continue;
            }
            auto blocked = blocked_neighbors(g, loc);
            std::vector<std::string> states;
            for (char tile : std::string_view{"LJ7F|-"}) {
                if (r::all_of(forced, [&](direction d) { return is_open(tile, d); }) &&
                    r::all_of(blocked, [&](direction d) { return is_blocked(tile, d); })) {
                    states.push_back(state);
                    states.back()[i] = tile;
                }
            }
            return states;
        }
        return {};
    }

    grid find_circuit(const grid& initial) {

        auto g = deduce_traces(initial);
        auto empty_to_loc = map_empty_traces(g);
        std::queue<std::string> queue;
        queue.push(pack_state(g, empty_to_loc));

        while (!queue.empty()) {
            auto state = queue.front();
            queue.pop();

            auto grid = unpack_state(g, state, empty_to_loc);
            auto traces = inspect_traces(grid);
            auto empties = r::count(state, '.');

            if (traces.closed_loops == 1 && empties == 0 && !traces.has_open_traces) {
                return grid;
            }

            if (traces.closed_loops != 0 || empties == 0) {
                continue;
            }

            for (const auto& next : next_states(grid, state, empty_to_loc)) {
                queue.push(
                    pack_state(
                        deduce_traces(
                            unpack_state(g, next, empty_to_loc)
                        ), 
                        empty_to_loc
                    )
                );
            }
        }

        return {};
    }
}

void aoc::y2026::day_09(const std::string& title) {

    auto grid = aoc::file_to_string_vector(aoc::input_path(2026, 9));

    std::println("--- Day 9: {} ---", title);
    std::println("  part 1: {}", score_grid(deduce_traces(grid)));
    std::println("  part 2: {}", score_grid(find_circuit(grid)));
    
}
