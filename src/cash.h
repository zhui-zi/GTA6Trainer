#pragma once
#include <cstdint>
#include <string>

namespace cash {

// Resolve script_call / young_space / old_space patterns in game image.
void init(uint8_t* gameBase);

// Read player's carried cash via inventory natives (-1 if unavailable).
int64_t getCash();

// Execute GTA VI's built-in story cash cheat (+$250,000 up to carried cash cap).
// Returns empty string on success, or a diagnostic message on failure.
std::string addStoryCash();

// True if engine patterns resolved and cash cheat is ready.
bool isAvailable();

}  // namespace cash
