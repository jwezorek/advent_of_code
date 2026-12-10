
#include "../util/util.h"
#include "../util/vec2.h"
#include "y2026.h"
#include <algorithm>
#include <array>
#include <functional>
#include <print>
#include <ranges>
#include <unordered_set>
#include <queue>
#include <utility>

namespace r = std::ranges;
namespace rv = std::ranges::views;

/*------------------------------------------------------------------------------------------------*/

namespace {

    using vec2 = aoc::vec2<int>;
    using vec2_set = aoc::vec2_set<int>;
    using grid = std::vector<std::string>;

    struct region {
        std::vector<vec2> initial_locations;
        vec2_set crystals;
        std::vector<vec2> shelter_locations;
    };

    std::tuple<int, int> dimensions(const grid& g) {
        return { 
            static_cast<int>(g.front().size()), 
            static_cast<int>(g.size()) 
        };
    }

    region to_region(const grid& inp) {
        auto [wd, hgt] = dimensions(inp);
        region rgn;
        for (auto [x, y] : r::cartesian_product_view( rv::iota(0, wd), rv::iota(0, hgt) )) {
            auto tile = inp[y][x];
            if (tile == '@') {
                rgn.initial_locations.push_back({ x,y });
            } else if (tile == 'S') {
                rgn.shelter_locations.push_back({ x , y });
            } else if (tile == '#') {
                rgn.crystals.insert({ x,y });
            }
        }
        return rgn;
    }

    std::vector<region> parse_input(const grid& inp) {
        return aoc::group_strings_separated_by_blank_lines(inp) | rv::transform(
            to_region
        ) | r::to<std::vector>();
    }

    auto directions() {
        const static std::array<vec2, 4> offsets = { {
            { 0,-1 },{ 1,0 },{ 0,1 },{ -1,0 }
        } };
        return rv::all(offsets);
    }

    auto neighbors(const vec2& loc) {
        
        return directions() | rv::transform(
            [&](auto&& delta) { return loc + delta; }
        );
    }

    int shortest_path(const vec2_set& walls, vec2 start, vec2 dest) {
        std::queue<std::tuple<vec2, int>> queue;
        vec2_set visited;
        queue.emplace(start, 0);

        while (!queue.empty()) {
            auto [loc, dist] = queue.front();
            queue.pop();

            if (loc == dest) {
                return dist;
            }

            if (visited.contains(loc)) {
                continue;
            }
            visited.insert(loc);

            for (auto v : neighbors(loc) | rv::filter(
                    [&](auto&& pt) {return !walls.contains(pt); })) {
                queue.emplace(v, dist + 1);
            }

        }

        return -1;
    }

    int total_individual_shortest_paths(const region& rgn) {
        return r::fold_left(
            rv::zip_transform(
                [&](vec2 from, vec2 to)->int {
                    return shortest_path(rgn.crystals, from, to);
                },
                rgn.initial_locations,
                rgn.shelter_locations
            ),
            0,
            std::plus<>()
        );
    }

    // Number each chamber's open tiles so every broadcast is a table lookup.
    struct chamber {
        std::vector<std::array<int, 4>> moves;
        int start;
    };

    chamber build_chamber(const region& rgn, std::size_t robot) {
        const auto shelter = rgn.shelter_locations[robot];
        std::vector<vec2> tiles{ shelter };  // Tile zero is always the shelter.
        aoc::vec2_map<int, int> ids{ { shelter, 0 } };
        chamber result;

        for (int tile = 0; tile < static_cast<int>(tiles.size()); ++tile) {
            auto location = tiles[tile];
            std::array<int, 4> moves;
            for (auto [direction, delta] : rv::enumerate(directions())) {
                auto next = location + delta;
                moves[direction] = tile;
                if (!rgn.crystals.contains(next)) {
                    auto [it, inserted] = ids.try_emplace(next, static_cast<int>(tiles.size()));
                    if (inserted) {
                        tiles.push_back(next);
                    }
                    moves[direction] = it->second;
                }
            }
            result.moves.push_back(moves);
        }

        auto start = ids.find(rgn.initial_locations[robot]);
        result.start = start == ids.end() ? -1 : start->second;
        return result;
    }

    struct pair_distances {
        int first;
        int second;
        std::size_t width;
        std::vector<int> distances;

        int remaining(const std::vector<int>& positions) const {
            return distances[positions[first] * width + positions[second]];
        }
    };

    pair_distances build_pair_distances(const std::vector<chamber>& chambers, int i, int j) {
        const auto& left = chambers[i].moves;
        const auto& right = chambers[j].moves;
        pair_distances table{ i, j, right.size(), std::vector<int>(left.size() * right.size(), -1) };
        std::queue<std::pair<int, int>> queue;
        queue.emplace(0, 0);
        table.distances[0] = 0;

        while (!queue.empty()) {
            auto [a, b] = queue.front();
            queue.pop();
            int distance = table.distances[a * table.width + b] + 1;
            for (int dir = 0; dir < 4; ++dir) {
                // A robot either moved from behind or stayed against a wall.
                int back = (dir + 2) % 4;
                for (int prev_a : { left[a][back], a }) {
                    if (left[prev_a][dir] != a) {
                        continue;
                    }
                    for (int prev_b : { right[b][back], b }) {
                        if (right[prev_b][dir] != b) {
                            continue;
                        }
                        auto& previous = table.distances[prev_a * table.width + prev_b];
                        if (previous < 0) {
                            previous = distance;
                            queue.emplace(prev_a, prev_b);
                        }
                    }
                }
            }
        }
        return table;
    }

    int shortest_path_simultaneous(const region& rgn) {
        const int count = static_cast<int>(rgn.initial_locations.size());
        if (count < 2) {
            return total_individual_shortest_paths(rgn);
        }

        std::vector<chamber> chambers;
        std::vector<int> start;
        for (int i = 0; i < count; ++i) {
            chambers.push_back(build_chamber(rgn, i));
            start.push_back(chambers.back().start);
            if (start.back() < 0) {
                return -1;
            }
        }

        std::vector<pair_distances> pairs;
        int limit = 0;
        for (auto [i, j] : aoc::two_combos_indices(count)) {
            auto table = build_pair_distances(chambers, i, j);
            int distance = table.remaining(start);
            if (distance < 0 || count == 2) {
                return distance;
            }
            limit = std::max(limit, distance);
            pairs.push_back(std::move(table));
        }

        const std::vector<int> goal(count, 0);
        // Search in BFS order within a move limit. A pair that needs more
        // broadcasts than we have left rules out this state for this pass.
        for (;; ++limit) {
            std::unordered_set<std::vector<int>, aoc::vector_hash<int>> visited{ start };
            std::queue<std::vector<int>> queue;
            queue.push(start);
            bool exceeded_limit = false;

            for (int depth = 0; !queue.empty(); ++depth) {
                for (auto level_size = queue.size(); level_size > 0; --level_size) {
                    auto positions = std::move(queue.front());
                    queue.pop();
                    if (positions == goal) {
                        return depth;
                    }
                    for (int dir = 0; dir < 4; ++dir) {
                        auto next = positions;
                        for (int i = 0; i < count; ++i) {
                            next[i] = chambers[i].moves[positions[i]][dir];
                        }
                        // The first arrival this pass has the most moves left.
                        if (!visited.insert(next).second) {
                            continue;
                        }
                        bool feasible = true;
                        for (const auto& pair : pairs) {
                            const int remaining = pair.remaining(next);
                            if (remaining < 0) {
                                feasible = false;
                                break;
                            }
                            if (remaining > limit - depth - 1) {
                                exceeded_limit = true;
                                feasible = false;
                                break;
                            }
                        }
                        if (feasible) {
                            queue.push(std::move(next));
                        }
                    }
                }
            }
            if (!exceeded_limit) {
                return -1;
            }
        }
    }

}

void aoc::y2026::day_10(const std::string& title) {

    auto inp = parse_input(
        aoc::file_to_string_vector(
            aoc::input_path(2026, 10)
        )
    );

    std::println("--- Day 10: {} ---", title);
    std::println("  part 1: {}", r::fold_left( 
            inp | rv::transform(total_individual_shortest_paths),
            1LL,
            std::multiplies<int64_t>()
        )
    );
    std::println("  part 2: {}", r::fold_left(
            inp | rv::transform(shortest_path_simultaneous),
            1LL,
            std::multiplies<int64_t>()
        )
    );
    
}
