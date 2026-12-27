#pragma once
#include <windows.h>
#include <cstdint>
#include <string>

namespace core {

void log(const char* fmt, ...);
const std::wstring& dataDir();

bool start(HMODULE self);
void shutdown();
bool registerExceptionHandler(PVECTORED_EXCEPTION_HANDLER handler, ULONG first = 0);

uint8_t*    gameBase();
uint32_t    gameBuild();
size_t      nativeCount();
std::string layerName();

// Input state (polled once per game tick)
bool keyDown(int vk);
bool keyPressed(int vk);
bool padDown(WORD mask);
bool padPressed(WORD mask);
void setInputBlocked(bool blocked);

}  // namespace core
