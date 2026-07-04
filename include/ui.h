#pragma once

#include <TFT_eSPI.h>
#include "gua_engine.h"

namespace CyberGua::UI {

void begin(TFT_eSPI& tft);
void drawBoot(TFT_eSPI& tft);
void drawGua(TFT_eSPI& tft, const GuaResult& gua);
void drawFooter(TFT_eSPI& tft, const char* text);

}
