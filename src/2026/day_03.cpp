
#include "../util/util.h"
#include "../util/vec2.h"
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
    
    bool is_square_with_nw_and_ne_corners(int nw_x, int ne_x, int n_y, 
            const std::vector<std::string>& forest) {

        int hgt = static_cast<int>(forest.size());
        int side = ne_x - nw_x;
        int s_y = n_y + side;
        
        if (s_y >= hgt) {
            return false;
        }

        return (forest[n_y][nw_x] == '#' && forest[n_y][ne_x] == '#' &&
            forest[s_y][nw_x] == '#' && forest[s_y][ne_x] == '#');
    }

    int count_squares_with_nw_corner(int nw_x, int nw_y, const std::vector<std::string>& forest) {
        int count = 0;
        int wd = static_cast<int>(forest.front().size());
        for (int ne_x = nw_x + 1; ne_x < wd; ++ne_x) {
            if (forest[nw_y][ne_x] == '#') {
                count += (is_square_with_nw_and_ne_corners(nw_x, ne_x, nw_y, forest)) ? 1 : 0;
            }
        }
        return count;
    }

    int count_squares(const std::vector<std::string>& forest) {
        int count = 0;
        int wd = static_cast<int>(forest.front().size());
        int hgt = static_cast<int>(forest.size());
        for (int y = 0; y < hgt - 1; ++y) {
            for (int x = 0; x < wd - 1; ++x) {
                if (forest[y][x] == '#') {
                    count += count_squares_with_nw_corner(x, y, forest);
                }
            }
        }
        return count;
    }

    using vec2 = aoc::vec2<int>;
    using vec2_set = aoc::vec2_set<int>;

    struct directed_side {
        vec2 v;
        vec2 delta;

        bool operator==(const directed_side& s) const {
            return v == s.v && delta == s.delta;
        }
    };

    struct hash_directed_side {
        size_t operator()(const directed_side& s) const {
            size_t seed = 0;
            boost::hash_combine(seed, s.v.x);
            boost::hash_combine(seed, s.v.y);
            boost::hash_combine(seed, s.delta.y);
            boost::hash_combine(seed, s.delta.y);
            return seed;
        }
    };

    using directed_side_set = std::unordered_set<directed_side, hash_directed_side>;

    vec2_set to_point_set(const std::vector<std::string>& grid) {
        vec2_set points;
        int wd = static_cast<int>(grid.front().size());
        int hgt = static_cast<int>(grid.size());
        for (int y = 0; y < hgt; ++y) {
            for (int x = 0; x < wd; ++x) {
                if (grid[y][x] == '#') {
                    points.insert({ x,y });
                }
            }
        }
        return points;
    }

    vec2 rotate_vec2(const vec2 v) {
        return { -v.y, v.x };
    }

    std::vector<directed_side> get_sides_of_square(const vec2& pt1, const vec2& pt2) {
        auto offset_1 = pt2 - pt1;
        auto offset_2 = rotate_vec2(offset_1);
        auto offset_3 = rotate_vec2(offset_2);
        auto offset_4 = rotate_vec2(offset_3);
        auto pt3 = pt2 + offset_2;
        auto pt4 = pt3 + offset_3;

        return {
            directed_side{ pt1, offset_1 },
            directed_side{ pt2, offset_2 },
            directed_side{ pt3, offset_3 },
            directed_side{ pt4, offset_4 }
        };
    }

    int count_squares(const vec2_set& points) {
        directed_side_set found;
        for (const auto& pt1 : points) {
            for (const auto& pt2 : points) {
                if (pt1 == pt2) {
                    continue;
                }

                auto sides = get_sides_of_square(pt1, pt2);
                if (!points.contains(sides[0].v) || !points.contains(sides[1].v) ||
                        !points.contains(sides[2].v) || !points.contains(sides[3].v)) {
                    continue;
                }

                bool already_counted = false;
                for (const auto& side : sides) {
                    if (found.contains(side)) {
                        already_counted = true;
                        break;
                    }
                }

                if (!already_counted) {
                    found.insert(sides.front());
                }
            }
        }

        return static_cast<int>(found.size());
    }
}

void aoc::y2026::day_03(const std::string& title) {

    auto inp = aoc::file_to_string_vector(
            aoc::input_path(2026, 3)
        ); 

    std::println("--- Day 3: {} ---", title);
    std::println("  part 1: {}", count_squares(inp));
    std::println("  part 2: {}", count_squares(to_point_set(inp)) );
    
}
