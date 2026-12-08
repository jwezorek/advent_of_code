
#include "../util/util.h"
#include "y2026.h"
#include <cstdint>
#include <print>
#include <string>
#include <string_view>

/*------------------------------------------------------------------------------------------------*/

namespace {

    struct parameters {
        std::string seed;
        int password_start;
        int password_length;
    };

    parameters parse_parameters(const std::vector<std::string>& inp) {
        return {
            aoc::split(inp[0], ' ').back(),
            aoc::extract_numbers(inp[1]).front(),
            aoc::extract_numbers(inp[2]).front()
        };
    }

    char character_at(std::string_view seed, std::int64_t index) {
        if (seed.size() == 1) {
            return seed.front();
        }

        const auto seed_length = static_cast<std::int64_t>(seed.size());
        const auto chunk_start = [seed_length](std::int64_t step) {
            return seed_length + step * (step - 1) / 2;
        };

        while (index >= seed_length) {
            // Find the last chunk that starts at or before index.
            std::int64_t low = 1;
            std::int64_t high = 2;
            while (chunk_start(high) <= index) {
                high *= 2;
            }
            while (high - low > 1) {
                const auto mid = (low + high) / 2;
                if (chunk_start(mid) <= index) {
                    low = mid;
                } else {
                    high = mid;
                }
            }

            // Chunk k copies source indices [k - 1, 2*k - 2] in reverse.
            const auto offset = index - chunk_start(low);
            index = 2 * low - 2 - offset;
        }
        return seed[index];
    }

    std::string generate_password(const parameters& params, std::int64_t start_offset = 0) {
        const auto first_index = start_offset + params.password_start - 1;
        std::string password;
        for (int i = 0; i < params.password_length; ++i) {
            password.push_back(character_at(params.seed, first_index + i));
        }
        return password;
    }
}

void aoc::y2026::day_08(const std::string& title) {
    const auto params = parse_parameters(
        aoc::file_to_string_vector(aoc::input_path(2026, 8))
    );

    std::println("--- Day 8: {} ---", title);
    std::println("  part 1: {}", generate_password(params));
    std::println("  part 2: {}", generate_password(params, 100'000'000'000'000LL));
}
