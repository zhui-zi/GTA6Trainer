#pragma once
#include <cstdint>
#include <string>

namespace cash {

inline constexpr int64_t kLimit = 20000;

struct Result {
    bool finished = false;
    bool automatic = false;
    int64_t before = -1;
    int64_t expected = -1;
    int64_t actual = -1;
};

void init(uint8_t* gameBase);
int64_t getCash();
bool canRefill();

// An empty error means the transaction was accepted. Only tick confirms its balance.
std::string request(int64_t delta, bool zh, bool automatic = false);
Result tick();

}  // namespace cash
