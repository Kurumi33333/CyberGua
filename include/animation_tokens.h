#pragma once

#include <Arduino.h>

namespace CyberGua::Animation {

static constexpr uint32_t RitualIntroMs = 1200;
static constexpr uint32_t PageTransitMs = 220;
static constexpr uint32_t TypewriterStepMs = 85;
static constexpr uint32_t CastingHoldMs = 500;
static constexpr uint32_t YaoRevealStepMs = 130;
static constexpr uint32_t TripleGuaStaggerMs = 160;
static constexpr uint8_t AnimationFpsTarget = 24;

static constexpr uint8_t CastingTypewriterGlyphCount = 24;
static constexpr uint8_t CastingTypewriterLineCount = 3;
static constexpr uint8_t CastingTypewriterLineBufferSize = 96;
static constexpr uint8_t Utf8PrefixBufferSize = 128;
static constexpr uint8_t TripleGuaColumnCount = 3;
static constexpr uint32_t AnimationFrameIntervalMs = 1000 / AnimationFpsTarget;
static constexpr uint32_t CastingTotalMs = TypewriterStepMs * CastingTypewriterGlyphCount + CastingHoldMs;
static constexpr uint32_t TripleGuaTotalMs = TripleGuaStaggerMs * TripleGuaColumnCount;
static constexpr uint16_t ProgressMax = 255;
static constexpr uint8_t RippleRingCount = 3;
static constexpr uint16_t MatrixMaxRadius = 188;
static constexpr uint8_t MatrixCellW = 20;
static constexpr uint8_t MatrixCellH = 14;
static constexpr uint8_t RitualCoreBaseRadius = 4;
static constexpr uint8_t RitualCoreMaxRadius = 18;
static constexpr uint8_t RippleRadiusBase = 24;
static constexpr uint8_t RippleRadiusStep = 28;
static constexpr uint8_t RippleProgressStagger = 42;
static constexpr uint8_t RitualTitleBoxAppearProgress = 190;
static constexpr uint8_t RitualTitleTextAppearProgress = 210;
static constexpr uint8_t PageTitleBoxAppearProgress = 150;
static constexpr uint8_t PageTitleTextAppearProgress = 170;

}  // namespace CyberGua::Animation
