
#include "../util/util.h"
#include "y2026.h"
#include <boost/multiprecision/cpp_int.hpp>
#include <limits>
#include <map>
#include <functional>
#include <print>
#include <ranges>
#include <variant>
#include <optional>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <boost/scope/scope_exit.hpp>
#include "../util/vec2.h"

namespace r = std::ranges;
namespace rv = std::ranges::views;

/*------------------------------------------------------------------------------------------------*/

namespace {

    using point = aoc::vec2<int>;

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

    using instruction_ptr = std::shared_ptr<instruction>;
    using instr_table = std::unordered_map<std::string, std::vector<instruction_ptr>>;

    std::optional<instruction> unique_var_definition(const std::string& var, const std::vector<instruction_ptr>& instr_refs) {
        std::optional<instruction> definition;
        for (const auto& instr : instr_refs) {
            if (instr->subject == var) {
                if (definition) {
                    return std::nullopt;
                }
                definition = *instr;
            }
        }
        return definition;
    }

    std::optional<point> evaluate_variable(const std::string& var, const instr_table& instrs,
            std::unordered_map<std::string, point>& variables, std::unordered_set<std::string>& active) {

        if (!instrs.contains(var)) {
            return {};
        }

        if (variables.contains(var)) {
            return variables.at(var);
        }

        const auto& variable_references = instrs.at(var);
        auto instr = unique_var_definition(var, variable_references);
        if (!instr || !active.insert(var).second) {
            return {};
        }
        boost::scope::scope_exit pop_variable([&] { active.erase(var); });

        auto new_variable_value = std::visit(
            aoc::overload{
                [&](const point& pt)->std::optional<point> {
                    return pt;
                },

                [&](const between_object& between)->std::optional<point> {
                    auto loc1 = evaluate_variable(between.loc1, instrs, variables, active);
                    auto loc2 = evaluate_variable(between.loc2, instrs, variables, active);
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
                    auto loc = evaluate_variable(from.loc, instrs, variables, active);
                    if (!loc) {
                        return {};
                    }
                    return *loc + from.delta;
                }
            },
            instr->object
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
            auto ref = std::make_shared<instruction>(instr);
            auto add_reference = [&](const std::string& var) {
                auto& refs = table[var];
                if (refs.empty() || refs.back() != ref) {
                    refs.push_back(ref);
                }
            };

            add_reference(instr.subject);
            if (const auto* from = std::get_if<from_object>(&instr.object)) {
                add_reference(from->loc);
            } else if (const auto* between = std::get_if<between_object>(&instr.object)) {
                add_reference(between->loc1);
                add_reference(between->loc2);
            }
        }
        return table;
    }

    std::optional<point> shovel_location(const instr_table& table) {
        std::unordered_map<std::string, point> variables;
        std::unordered_set<std::string> active;
        return evaluate_variable("SHOVEL", table, variables, active);
    }

    using rational = boost::multiprecision::cpp_rational;

    struct equation {
        // Eliminate higher columns first. Column zero is the requested variable.
        std::map<size_t, rational, std::greater<>> terms;
        rational x = 0;
        rational y = 0;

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
            x -= scale * pivot.x;
            y -= scale * pivot.y;
        }
    };

    equation equation_for(const instruction& instr, const auto& column_for) {
        equation row;
        auto subject = column_for(instr.subject);
        if (const auto* location = std::get_if<point>(&instr.object)) {
            row.add_term(subject, 1);
            row.x = location->x;
            row.y = location->y;
        } else if (const auto* from = std::get_if<from_object>(&instr.object)) {
            row.add_term(subject, 1);
            row.add_term(column_for(from->loc), -1);
            row.x = from->delta.x;
            row.y = from->delta.y;
        } else {
            const auto& between = std::get<between_object>(instr.object);
            row.add_term(subject, 2);
            row.add_term(column_for(between.loc1), -1);
            row.add_term(column_for(between.loc2), -1);
        }
        return row;
    }

    std::optional<point> solve_for(const std::string& target, const instr_table& table) {
        if (!table.contains(target)) {
            return std::nullopt;
        }
        std::vector<std::string> names{target};
        std::unordered_map<std::string, size_t> columns{{target, 0}};
        auto column_for = [&](const std::string& name) {
            auto [it, inserted] = columns.try_emplace(name, names.size());
            if (inserted) {
                names.push_back(name);
            }
            return it->second;
        };

        std::unordered_set<const instruction*> seen;
        std::unordered_map<size_t, equation> pivots;
        for (size_t i = 0; i < names.size(); ++i) {
            for (const auto& instr : table.at(names[i])) {
                if (!seen.insert(instr.get()).second) {
                    continue;
                }
                auto row = equation_for(*instr, column_for);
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
                } else if (row.x != 0 || row.y != 0) {
                    return std::nullopt;
                }
            }
        }

        // A pivot in the last column to be eliminated fixes the target on its own.
        auto target_row = pivots.find(0);
        if (target_row == pivots.end()) {
            return std::nullopt;
        }
        const auto& row = target_row->second;
        const auto& coefficient = row.terms.at(0);
        rational x = row.x / coefficient;
        rational y = row.y / coefficient;
        auto fits_coordinate = [](const rational& value) {
            return denominator(value) == 1 && value >= std::numeric_limits<int>::min()
                && value <= std::numeric_limits<int>::max();
        };
        if (!fits_coordinate(x) || !fits_coordinate(y)) {
            return std::nullopt;
        }
        return point{x.convert_to<int>(), y.convert_to<int>()};
    }
}

void aoc::y2026::day_07(const std::string& title) {

    auto inp = aoc::file_to_string_vector(
            aoc::input_path(2026, 7)
        ) | rv::transform(parse_instruction) | r::to<std::vector>();

    auto table = instructions_to_table(inp);
    std::println("--- Day 7: {} ---", title);
    std::println("  part 1: {}", point_to_str(shovel_location(table)));
    std::println("  part 2: {}", point_to_str(solve_for("X", table)));
    
}
