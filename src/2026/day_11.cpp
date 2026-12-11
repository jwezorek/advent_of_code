
#include "../util/util.h"
#include "y2026.h"
#include <filesystem>
#include <functional>
#include <print>
#include <ranges>
#include <optional>
#include <unordered_set>
#include <boost/icl/interval_set.hpp>
#include <cstdint>
#include <limits>

using accumulator_set = boost::icl::interval_set<std::int64_t>;
using interval = accumulator_set::interval_type;
using limits = std::numeric_limits<std::int64_t>;

namespace r = std::ranges;
namespace rv = std::ranges::views;
namespace icl = boost::icl;

/*------------------------------------------------------------------------------------------------*/

namespace {

    struct if_clause {
        bool greater_than;
        int64_t arg;

        bool matches(int64_t acc) const {
            return greater_than ? acc > arg : acc < arg;
        }

        interval matching_interval(const interval& i) const {
            const auto allowed = greater_than
                ? interval::left_open(arg, limits::max())      // acc > arg
                : interval::right_open(limits::lowest(), arg); // acc < arg
            return i & allowed;
        }

        interval nonmatching_interval(const interval& i) const {
            const auto allowed = greater_than
                ? interval::closed(limits::lowest(), arg)      // acc <= arg
                : interval::closed(arg, limits::max());        // acc >= arg
            return i & allowed;
        }
    };

    struct instruction {
        bool add;
        int64_t arg;
        std::optional<if_clause> if_clause;
    };

    instruction parse_instruction(const std::string& str) {
        auto values = aoc::extract_numbers_int64(str, true);
        bool is_add = str.contains('+');
        auto arg = values.front();
        std::optional<if_clause> if_ = (values.size() == 2) ?
            std::optional<if_clause>{if_clause{ str.contains('>'), values.back() }} :
            std::optional<if_clause>{};
        return {
            is_add,
            arg,
            if_
        };
    }

    int64_t do_instruction(int64_t acc, const instruction& instr) {
        if (instr.if_clause && !instr.if_clause->matches(acc)) {
            return acc;
        }
        if (instr.add) {
            return acc + instr.arg;
        }
        return instr.arg - acc;
    }

    accumulator_set do_instruction_backwards(const interval& acc, const instruction& instr) {
        auto lo = icl::first(acc);  
        auto hi = icl::last(acc);   
        interval acc1_if_ran = instr.add ? 
            interval::closed(lo - instr.arg, hi - instr.arg) : 
            interval::closed(instr.arg - hi, instr.arg - lo);

        if (!instr.if_clause) {
            accumulator_set set;
            set.add(acc1_if_ran);
            return set;
        }

        accumulator_set candidates;
        candidates.add(instr.if_clause->matching_interval(acc1_if_ran));
        candidates.add(instr.if_clause->nonmatching_interval(acc));

        return candidates;
    }

    int64_t run_instructions(const std::vector<instruction>& instrs, int64_t initial_val) {
        int64_t acc = initial_val;
        for (const auto& instr : instrs) {
            acc = do_instruction(acc, instr);
        }
        return acc;
    }

    size_t run_instructions_backwards(const std::vector<instruction>& instrs, int64_t final_val) {
        accumulator_set branches;
        branches.insert(interval::closed(final_val, final_val));
        for (const auto& instr : rv::reverse(instrs)) {
            accumulator_set new_branches;
            for (const auto& acc2 : branches) {
                new_branches += do_instruction_backwards(acc2, instr);
            }
            branches = new_branches;
        }
        return branches.size();
    }
}

void aoc::y2026::day_11(const std::string& title) {

    auto inp = aoc::file_to_string_vector(
            aoc::input_path(2026, 11)
        ) | rv::transform(
            parse_instruction
        ) | r::to<std::vector>();

    std::println("--- Day 11: {} ---", title);
    std::println("  part 1: {}", run_instructions(inp, 2026));
    std::println("  part 2: {}", run_instructions_backwards(inp, 2026));
    
}
