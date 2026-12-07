
#include "../util/util.h"
#include "y2026.h"
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/eigen.hpp>
#include <Eigen/SparseLU>
#include <cstdint>
#include <limits>
#include <print>
#include <ranges>
#include <variant>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include "../util/vec2.h"

namespace r = std::ranges;
namespace rv = std::ranges::views;

/*------------------------------------------------------------------------------------------------*/

namespace {

    using point = aoc::vec2<int>;
    using rational = boost::multiprecision::cpp_rational;
    using coordinates = Eigen::Matrix<rational, Eigen::Dynamic, 2>;
    using matrix = Eigen::SparseMatrix<rational, Eigen::ColMajor, Eigen::Index>;

    enum class instruction_type {
        is,
        from,
        between
    };

    struct between_object {
        std::string loc1;
        std::string loc2;
    };

    struct from_object {
        std::string loc;
        point delta;
    };

    using insruction_object = std::variant<point, between_object, from_object>;

    struct instruction {
        instruction_type type;
        std::string subject;
        insruction_object object;
    };

    instruction_type get_instruction_type(const std::string& str) {
        if (str.contains("from")) {
            return instruction_type::from;
        }
        if (str.contains("between")) {
            return instruction_type::between;
        }
        return instruction_type::is;
    }

    instruction parse_instruction(const std::string& str) {
        auto type = get_instruction_type(str);
        auto parts = aoc::extract_alphanumeric_with_negtive_numbers(str);

        insruction_object obj = point{ 0,0 };
        instruction instr = { type, parts[0], point{ 0,0 } };

        switch (type) {
            case instruction_type::is:
                obj = point{
                    std::stoi(parts[3]),
                    std::stoi(parts[4])
                };
                break;
            case instruction_type::from:
                obj = from_object{
                    parts[5],
                    point{
                        std::stoi(parts[2]),
                        std::stoi(parts[3])
                    }

                };
                break;
            case instruction_type::between:
                obj = between_object{
                    parts[3],
                    parts[5]
                };
                break;
        }

        instr.object = obj;
        return instr;
    }

    using instr_table = std::unordered_map<std::string, std::vector<instruction>>;

    std::optional<point> evaluate_variable(const std::string& var, const instr_table& instrs,
            std::unordered_map<std::string, point>& variables) {

        auto it = instrs.find(var);
        if (it == instrs.end() || it->second.empty()) {
            return {};
        }
        const auto& definitions = it->second;
        if (definitions.size() > 1) {
            throw std::runtime_error("Multiple definitions for " + var);
        }

        if (variables.contains(var)) {
            return variables.at(var);
        }

        auto new_variable_value = std::visit(
            aoc::overload{
                [&](const point& pt)->std::optional<point> {
                    return pt;
                },

                [&](const between_object& between)->std::optional<point> {
                    auto loc1 = evaluate_variable(between.loc1, instrs, variables);
                    auto loc2 = evaluate_variable(between.loc2, instrs, variables);
                    if (!loc1 || !loc2) {
                        return {};
                    }
                    return point{
                        static_cast<int>((std::int64_t{loc1->x} + loc2->x) / 2),
                        static_cast<int>((std::int64_t{loc1->y} + loc2->y) / 2)
                    };
                },

                [&](const from_object& from)->std::optional<point> {
                    auto loc = evaluate_variable(from.loc, instrs, variables);
                    if (!loc) {
                        return {};
                    }
                    auto x = std::int64_t{loc->x} + from.delta.x;
                    auto y = std::int64_t{loc->y} + from.delta.y;
                    if (!std::in_range<int>(x) || !std::in_range<int>(y)) {
                        return std::nullopt;
                    }
                    return point{static_cast<int>(x), static_cast<int>(y)};
                }
            },
            definitions.front().object
        );
        if (!new_variable_value) {
            return {};
        }
        variables[var] = *new_variable_value;
        return new_variable_value;
    }

    std::string point_to_str(const std::optional<point>& pt) {
        if (!pt) {
            return "unresolved";
        }
        return std::format("{},{}", pt->x, pt->y);
    }

    instr_table instructions_to_table(const std::vector<instruction>& instrs) {
        instr_table table;
        for (const auto& instr : instrs) {
            table[instr.subject].push_back(instr);
        }
        return table;
    }

    std::optional<point> shovel_location(const instr_table& table) {
        std::unordered_map<std::string, point> variables;
        return evaluate_variable("SHOVEL", table, variables);
    }

    std::unordered_map<std::string, size_t> columns_for(const std::vector<instruction>& instrs) {
        std::unordered_map<std::string, size_t> columns;
        for (const auto& instr : instrs) {
            columns.try_emplace(instr.subject, columns.size());
            if (const auto* from = std::get_if<from_object>(&instr.object)) {
                columns.try_emplace(from->loc, columns.size());
            } else if (const auto* between = std::get_if<between_object>(&instr.object)) {
                columns.try_emplace(between->loc1, columns.size());
                columns.try_emplace(between->loc2, columns.size());
            }
        }
        return columns;
    }

    std::optional<point> solve_for(
            const std::string& target, const std::vector<instruction>& instrs) {

        const auto columns = columns_for(instrs);
        auto target_column = columns.find(target);
        if (target_column == columns.end()) {
            return std::nullopt;
        }
        matrix coefficients(instrs.size(), columns.size());
        coordinates rhs = coordinates::Zero(instrs.size(), 2);
        for (Eigen::Index i = 0; i < rhs.rows(); ++i) {
            const auto& instr = instrs[i];
            const auto subject = columns.at(instr.subject);
            if (const auto* location = std::get_if<point>(&instr.object)) {
                coefficients.coeffRef(i, subject) = 1;
                rhs.row(i) << location->x, location->y;
            } else if (const auto* from = std::get_if<from_object>(&instr.object)) {
                coefficients.coeffRef(i, subject) = 1;
                coefficients.coeffRef(i, columns.at(from->loc)) -= 1;
                rhs.row(i) << from->delta.x, from->delta.y;
            } else {
                const auto& between = std::get<between_object>(instr.object);
                coefficients.coeffRef(i, subject) = 2;
                coefficients.coeffRef(i, columns.at(between.loc1)) -= 1;
                coefficients.coeffRef(i, columns.at(between.loc2)) -= 1;
            }
        }

        coefficients.makeCompressed();

        // If the rule rows are independent, solve (A Aᵀ) Y = B, then X = Aᵀ Y.
        Eigen::SparseLU<matrix> lu(coefficients * coefficients.transpose());
        if (lu.info() != Eigen::Success) {
            return std::nullopt;
        }
        const coordinates weights = lu.solve(rhs);
        const coordinates solution = coefficients.transpose() * weights;
        if (coefficients * solution != rhs) {
            return std::nullopt;
        }
        const auto& x = solution(target_column->second, 0);
        const auto& y = solution(target_column->second, 1);
        return point{x.convert_to<int>(), y.convert_to<int>()};
    }
}

void aoc::y2026::day_07(const std::string& title) {

    auto inp = aoc::file_to_string_vector(
            aoc::input_path(2026, 7)
        ) | rv::transform(parse_instruction) | r::to<std::vector>();

    auto definitions = instructions_to_table(inp);
    std::println("--- Day 7: {} ---", title);
    std::println("  part 1: {}", point_to_str(shovel_location(definitions)));
    std::println("  part 2: {}", point_to_str(solve_for("X", inp)));
    
}
