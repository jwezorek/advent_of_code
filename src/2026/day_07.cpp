
#include "../util/util.h"
#include "y2026.h"
#include <filesystem>
#include <functional>
#include <print>
#include <ranges>
#include <variant>
#include <optional>
#include <unordered_map>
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

    struct result {
        std::string var;
        point loc;
    };

    std::optional<point> evaluate(const instruction& instr, 
            const std::unordered_map<std::string, point>& variables) {

        return std::visit(
            aoc::overload{
                [&](const point& pt)->std::optional<point> {
                    return pt;
                },

                [&](const between_object& between)->std::optional<point> {
                    if (!variables.contains(between.loc1) || !variables.contains(between.loc2)) {
                        return {};
                    }
                    auto loc1 = variables.at(between.loc1);
                    auto loc2 = variables.at(between.loc2);
                    auto sum = loc1 + loc2;
                    return point{
                        sum.x / 2,
                        sum.y / 2
                    };
                },

                [&](const from_object& from)->std::optional<point> {
                    if (!variables.contains(from.loc)) {
                        return {};
                    }
                    auto loc = variables.at(from.loc);
                    return loc + from.delta;
                }
            },
            instr.object
        );
    }

    using instr_table = std::unordered_map<std::string, instruction>;

    point evaluate_variable(const std::string& var, const instr_table& instrs,
            std::unordered_map<std::string, point>& variables) {
        if (!instrs.contains(var)) {
            throw std::runtime_error("evaluate_variable: var not found");
        }

        if (variables.contains(var)) {
            return variables.at(var);
        }

        const auto& instr = instrs.at(var);
        auto new_variable_value = std::visit(
            aoc::overload{
                [&](const point& pt)->point {
                    return pt;
                },

                [&](const between_object& between)->point {
                    auto loc1 = evaluate_variable(between.loc1, instrs, variables);
                    auto loc2 = evaluate_variable(between.loc2, instrs, variables);
                    auto sum = loc1 + loc2;
                    return point{
                        sum.x / 2,
                        sum.y / 2
                    };
                },

                [&](const from_object& from)->point {
                    auto loc = evaluate_variable(from.loc, instrs, variables);
                    return loc + from.delta;
                }
            },
            instr.object
        );
        variables[var] = new_variable_value;
        return new_variable_value;
    }

    std::string point_to_str(const point& pt) {
        return std::format("{},{}", pt.x, pt.y);
    }

    instr_table instructions_to_table(const std::vector<instruction>& instrs) {
        return instrs | rv::transform(
            [](const auto& instr)->instr_table::value_type {
                return { instr.subject, instr };
            }
        ) | r::to<instr_table>();
    }

    point shovel_location(const std::vector<instruction>& instrs) {
        std::unordered_map<std::string, point> variables;
        auto tbl = instructions_to_table(instrs);
        return evaluate_variable("SHOVEL", tbl, variables);
    }

    point find_x(const std::vector<std::string>& instrs) {
        auto instrs_no_x = instrs | rv::filter(
                [](auto&& str) {return !str.contains("X"); }
            ) | rv::transform(parse_instruction) | r::to<std::vector>();

        // "WR is between C and X"

        std::unordered_map<std::string, point> variables;
        auto tbl = instructions_to_table(instrs_no_x);

        //auto WR_loc = evaluate_variable("WR", tbl, variables);
        //auto C_loc = evaluate_variable("C", tbl, variables);

        return {};
    }
}

void aoc::y2026::day_07(const std::string& title) {

    auto inp_strings = aoc::file_to_string_vector(
        aoc::input_path(2026, 7)
    );
    auto inp = inp_strings | rv::transform(parse_instruction) | r::to<std::vector>();

    std::println("--- Day 7: {} ---", title);
    std::println("  part 1: {}", point_to_str(shovel_location(inp)));
    std::println("  part 2: {}", point_to_str(find_x(inp_strings)));
    
}
