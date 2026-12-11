
#include "y2026.h"
#include <vector>
#include <functional>
#include <print>

void aoc::y2026::do_advent_of_code(int day) {
    const static auto advent_of_code_2026 = std::vector<std::function<void()>>{
        []() { day_01( "Dusty Shed" ); },
        []() { day_02( "Fulminating Farmland" ); },
        []() { day_03( "Foggy Forest" ); },
        []() { day_04( "Perilous Pier" ); },
        []() { day_05( "Rhythmic Factory" ); },
        []() { day_06( "Obscured Airfield" ); },
        []() { day_07( "Lava Flows" ); },
        []() { day_08( "Word Pass" ); },
        []() { day_09( "Peaceful Parlor" ); },
        []() { day_10( "Icy Expanse" ); },
        []() { day_11( "Sprawling Warehouse" ); },
        []() { day_12( "<unknown>" ); }
    };
    
    auto index = day - 1;
    if (index < 0) {
        std::print("invalid day: {0}\n", day);
        return;
    }

    if (index < advent_of_code_2026.size()) {
        advent_of_code_2026[index]();
    }
    else {
        std::print("Day {0} is not complete.\n", day);
    }
}
