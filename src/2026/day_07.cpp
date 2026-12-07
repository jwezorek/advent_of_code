
#include "../util/util.h"
#include "y2026.h"
#include <boost/multiprecision/cpp_int.hpp>
#include <map>
#include <functional>
#include <print>
#include <ranges>
#include <variant>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include "../util/vec2.h"

namespace r = std::ranges;
namespace rv = std::ranges::views;

/*------------------------------------------------------------------------------------------------*/

namespace {

    using rational = boost::multiprecision::cpp_rational;
    using point = aoc::vec2<rational>;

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
                    std::stoll(parts[3]),
                    std::stoll(parts[4])
                };
                break;
            case instruction_type::from:
                obj = from_object{
                    parts[5],
                    point{
                        std::stoll(parts[2]),
                        std::stoll(parts[3])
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
                    auto sum = *loc1 + *loc2;
                    return point{
                        sum.x / 2,
                        sum.y / 2
                    };
                },

                [&](const from_object& from)->std::optional<point> {
                    auto loc = evaluate_variable(from.loc, instrs, variables);
                    if (!loc) {
                        return {};
                    }
                    return *loc + from.delta;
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
        if (!pt || denominator(pt->x) != 1 || denominator(pt->y) != 1) {
            return "unresolved";
        }
        return std::format("{},{}", pt->x.str(), pt->y.str());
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

    struct equation {
        // Eliminate higher columns first. Column zero is the requested variable.
        std::map<size_t, rational, std::greater<>> terms;
        point rhs{};

        void add_term(size_t column, const rational& coefficient) {
            auto& sum = terms[column];
            sum += coefficient;
            if (sum == 0) {
                terms.erase(column);
            }
        }

        void eliminate(const equation& pivot) {
            rational scale = terms.begin()->second / pivot.terms.begin()->second;
            for (const auto& [column, coefficient] : pivot.terms) {
                add_term(column, -scale * coefficient);
            }
            rhs = rhs - scale * pivot.rhs;
        }
    };

    equation equation_for(const instruction& instr,
            std::unordered_map<std::string, size_t>& columns) {
        auto column_for = [&columns](const std::string& name) {
            return columns.try_emplace(name, columns.size()).first->second;
        };
        equation row;
        auto subject = column_for(instr.subject);
        if (const auto* location = std::get_if<point>(&instr.object)) {
            row.add_term(subject, 1);
            row.rhs = *location;
        } else if (const auto* from = std::get_if<from_object>(&instr.object)) {
            row.add_term(subject, 1);
            row.add_term(column_for(from->loc), -1);
            row.rhs = from->delta;
        } else {
            const auto& between = std::get<between_object>(instr.object);
            row.add_term(subject, 2);
            row.add_term(column_for(between.loc1), -1);
            row.add_term(column_for(between.loc2), -1);
        }
        return row;
    }

    std::optional<point> solve_for(const std::string& target, const std::vector<instruction>& instrs) {
        std::unordered_map<std::string, size_t> columns{{target, 0}};
        std::unordered_map<size_t, equation> pivots;
        for (const auto& instr : instrs) {
            auto row = equation_for(instr, columns);
            while (!row.terms.empty()) {
                auto column = row.terms.begin()->first;
                auto pivot = pivots.find(column);
                if (pivot == pivots.end()) {
                    break;
                }
                row.eliminate(pivot->second);
            }
            if (!row.terms.empty()) {
                auto column = row.terms.begin()->first;
                pivots.emplace(column, std::move(row));
            } else if (row.rhs != point{}) {
                return std::nullopt;
            }
        }

        // A pivot in the last column to be eliminated fixes the target on its own.
        auto target_row = pivots.find(0);
        if (target_row == pivots.end()) {
            return std::nullopt;
        }
        const auto& row = target_row->second;
        const auto& coefficient = row.terms.at(0);
        return point{row.rhs.x / coefficient, row.rhs.y / coefficient};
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
