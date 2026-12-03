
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

    using next_point_fn = std::function<std::vector<vec2>(const vec2&, const vec2_set&)>;

    int count_squares(const vec2_set& points, const next_point_fn& next_point) {
        directed_side_set found;
        for (const auto& pt1 : points) {
            for (const auto& pt2 : next_point(pt1, points)) {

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

    std::vector<vec2> axis_aligned_next_pt(const vec2& pt, const vec2_set& points, int wd) {
        std::vector<vec2> next;
        for (int x = pt.x + 1; x < wd; ++x) {
            vec2 v = { x, pt.y };
            if (points.contains(v)) {
                next.push_back(v);
            }
        }
        return next;
    }
}

void aoc::y2026::day_03(const std::string& title) {

    auto grid = aoc::file_to_string_vector(
        aoc::input_path(2026, 3)
    );
    auto inp = to_point_set(grid);
    int wd = static_cast<int>(grid.front().size());

    std::println("--- Day 3: {} ---", title);

    std::println("  part 1: {}", count_squares(inp,
            [wd](const ::vec2& pt, const ::vec2_set& points) {
                return axis_aligned_next_pt(pt, points, wd);
            }
        )
    );

    std::println("  part 1: {}", count_squares(inp,
        [](const ::vec2& pt, const ::vec2_set& points) {
                auto temp = points;
                temp.erase(pt);
                return temp | r::to<std::vector>();
            }
        )
    );
}
