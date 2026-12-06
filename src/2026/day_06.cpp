
#include "../util/util.h"
#include "../util/vec2.h"
#include "y2026.h"
#include <Eigen/Dense>
#include <filesystem>
#include <functional>
#include <print>
#include <ranges>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <queue>

namespace r = std::ranges;
namespace rv = std::ranges::views;

/*------------------------------------------------------------------------------------------------*/

namespace {

    using graph = std::unordered_map<int, std::vector<int>>;

    graph parse_graph(const std::vector<std::string>& inp) {
        graph g;
        for (const auto& edges : inp | 
                rv::transform([](auto&& str){ return aoc::extract_numbers(str);})) {
            auto u = edges.front();
            for (const auto& v : edges | rv::drop(1)) {
                g[u].push_back(v);
                g[v].push_back(u);
            }
        }
        return g;
    }

    int degree(const graph& g, int u) {
        return static_cast<int>(g.at(u).size());
    }

    int shortest_path_to_edge(const graph& g, int start) {

        struct state {
            int u;
            int dist;
        };

        std::queue<state> queue;

        std::unordered_set<int> visited;
        queue.push({ start, 0 });

        while (!queue.empty()) {
            auto curr = queue.front();
            queue.pop();

            if (degree(g, curr.u) != 4) {
                return curr.dist;
            }

            if (visited.contains(curr.u)) {
                continue;
            }
            visited.insert(curr.u);

            for (const auto& v : g.at(curr.u)) {
                queue.push({ v, curr.dist + 1 });
            }

        }

        return -1;
    }

    int vertex_farthest_from_edge(const graph& g) {

        auto interior = g | rv::filter(
                [&](auto&& item) {
                    const auto& [u, _] = item;
                    return degree(g, u) == 4;
                }
            ) | rv::keys | r::to<std::vector>();

        std::unordered_map<int, int> id_to_dist;
        for (auto u : interior) {
            id_to_dist[u] = shortest_path_to_edge(g, u);
        }

        auto farthest = r::max_element(id_to_dist,
            [](const auto& lhs, const auto& rhs) {
                return lhs.second < rhs.second;
            }
        );

        return farthest->first;
    }

    std::vector<int> shortest_path(const graph& g, int u, int v) {
        if (!g.contains(u) || !g.contains(v)) {
            return {};
        }

        std::queue<int> queue;
        std::unordered_map<int, int> parent;
        parent.emplace(u, u);
        queue.push(u);

        while (!queue.empty()) {
            int curr = queue.front();
            queue.pop();

            if (curr == v) {
                std::vector<int> path;
                for (int vertex = v; vertex != u; vertex = parent.at(vertex)) {
                    path.push_back(vertex);
                }
                path.push_back(u);
                r::reverse(path);
                return path;
            }

            for (int neighbor : g.at(curr)) {
                if (!parent.contains(neighbor)) {
                    parent[neighbor] = curr;
                    queue.push(neighbor);
                }
            }
        }

        return {};
    }

    int unplaced_item(const std::vector<int>& items, const std::unordered_set<int>& placed) {
        auto unplaced = items | rv::filter(
                [&](auto&& v) {return !placed.contains(v); }
            ) | r::to<std::vector>();
        if (unplaced.size() != 1) {
            throw std::runtime_error("unplaced item: no unique item");
        }
        return unplaced.front();
    }

    void insert_next_row(std::vector<std::vector<int>>& grid, std::unordered_set<int>& placed, const graph& g) {
        const auto& prev_row = grid.back();
        auto left = unplaced_item(g.at(prev_row.front()), placed);
        auto right = unplaced_item(g.at(prev_row.back()), placed);
        auto new_row = shortest_path(g, left, right);
        grid.emplace_back(new_row);
        placed.insert(new_row.begin(), new_row.end());
    }

    std::vector<std::vector<int>> graph_to_grid(const graph& g) {
        auto corners = g | rv::filter(
            [&](auto&& item) {
                const auto& [u, _] = item;
                return degree(g, u) == 2;
            }
        ) | rv::keys | r::to<std::vector>();

        // arbitrarily choose one of the corners to be the upper
        // left;
        int u = corners.front();
        std::vector<std::vector<int>> paths = {
            shortest_path(g, u, corners[1]),
            shortest_path(g, u, corners[2]),
            shortest_path(g, u, corners[3])
        };
        r::sort(paths,
            [](const auto& lhs, const auto& rhs) {
                return lhs.size() < rhs.size();
            }
        );

        // there are two paths that are on the same row or
        // column as u. the lenghts of these paths is
        // the grid dimension. The other is the diagonal.

        auto n = paths.front().size();

        // just make the first one the first row
        std::vector<std::vector<int>> grid;
        std::unordered_set<int> placed;

        grid.emplace_back(paths.front());
        placed.insert(paths.front().begin(), paths.front().end());

        for (int i = 1; i < n; ++i) {
            insert_next_row(grid, placed, g);
        }

        return grid;
    }

    using point = aoc::vec2<int>;

    point find_vert_in_grid(int id, const std::vector<std::vector<int>> & grid) {
        int n = static_cast<int>(grid.size());
        for (int y = 0; y < n; ++y) {
            for (int x = 0; x < n; ++x) {
                if (grid[y][x] == id) {
                    return { x, y };
                }
            }
        }
        throw std::runtime_error("find_vert_in_grid: not found");
    }

    using matrix = Eigen::Matrix<double, 3, 3>;
    using vec = Eigen::Matrix<double, 3, 1>;
    using point = aoc::vec2<int>;

    point apply(const matrix& mat, const point& pt) {
        const vec v = mat * vec(
            static_cast<double>(pt.x),
            static_cast<double>(pt.y),
            1.0
        );

        return {
            static_cast<int>(std::lround(v[0])),
            static_cast<int>(std::lround(v[1]))
        };
    }

    matrix find_mapping(point a1, point a2, point b1, point b2,
            point c1, point c2) {
        matrix source;
        source << a1.x, b1.x, c1.x,
            a1.y, b1.y, c1.y,
            1.0, 1.0, 1.0;

        matrix target;
        target << a2.x, b2.x, c2.x,
            a2.y, b2.y, c2.y,
            1.0, 1.0, 1.0;

        const auto lu = source.transpose().fullPivLu();
        if (!lu.isInvertible()) {
            throw std::runtime_error("find_mapping: source points are collinear");
        }

        // Solve mapping * source = target by transposing both sides.
        return lu.solve(target.transpose()).transpose();
    }

    std::string do_part_2(const graph& g) {
        auto grid = graph_to_grid(g);

        auto id_1_loc = find_vert_in_grid(1, grid);
        auto id_2_loc = find_vert_in_grid(2, grid);
        auto id_3_loc = find_vert_in_grid(3, grid);

        auto id_2026_loc = find_vert_in_grid(2026, grid);

        auto mat = find_mapping(
            id_1_loc, { 47,30 },
            id_2_loc, { 29,59 },
            id_3_loc, { 56,35 }
        );

        auto answer = apply(mat, id_2026_loc);
        return std::format("{},{}", answer.x, answer.y);
    }

}

void aoc::y2026::day_06(const std::string& title) {

    auto g = parse_graph(
        aoc::file_to_string_vector(
            aoc::input_path(2026, 6)
        )
    );

    std::println("--- Day 6: {} ---", title);

    std::println("  part 1: {}", vertex_farthest_from_edge(g) );
    std::println("  part 2: {}", do_part_2(g) );
    
}
