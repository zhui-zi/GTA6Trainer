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

// Add an exact amount of carried cash via PedInventory AddItem transaction.
// Returns empty string on success, or a diagnostic message on failure.
std::string addCash(int64_t amount);

// Remove an exact amount of carried cash via PedInventory RemoveItemByHash transaction.
// Clamps to current cash if amount exceeds it. Returns empty string on success.
std::string removeCash(int64_t amount);

// True if engine patterns resolved and story cash cheat is ready.
bool isAvailable();

// True if direct inventory cash add/remove is available on this build.
bool isDirectAvailable();

}  // namespace cash
