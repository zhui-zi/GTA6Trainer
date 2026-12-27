#pragma once
#include <cstdint>
#include <string>

namespace overlay {

enum Align { ALIGN_LEFT = 0, ALIGN_CENTER = 1, ALIGN_RIGHT = 2 };

bool start();
void stop();
bool menuVisible();

// Called on the script tick thread
void beginFrame();
void drawRect(float x, float y, float w, float h, uint32_t rgba, float radius = 0.0f);
void drawBorder(float x, float y, float w, float h, uint32_t rgba, float thickness = 1.0f, float radius = 0.0f);
void drawText(const std::string& utf8, float x, float y, float w, float h, float sizePx, uint32_t rgba,
              Align align = ALIGN_LEFT, bool bold = false);
void endFrame();

// Thread-safe HUD updates. A negative speed hides the readout.
void setVehicleSpeed(int kph);
void toast(const std::string& utf8);

}  // namespace overlay
