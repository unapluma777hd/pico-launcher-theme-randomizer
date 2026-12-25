#pragma once
#include <memory>
#include "../background/IThemeBackground.h"

class CustomSubBackground : public IThemeBackground
{
public:
    void VBlank() override;
    void LoadResources(const ITheme& theme, const VramContext& vramContext) override;

private:
    static constexpr u32 MAX_SECTIONS = 8;
    static constexpr u32 MAX_FRAMES = 8;                  // new frames per section
    static constexpr u32 MAX_STEPS = 32;
    static constexpr u32 MAX_FRAME_BYTES = 16 * 1024;
    static constexpr u32 MAX_ANIMATION_BYTES = 64 * 1024; // new frames, all sections

    struct Step
    {
        u8 frame;
        u16 duration; // in vblanks
    };

    struct Section
    {
        u16 x, y, width, height;
        u8 stepCount;
        u8 currentStep;
        u16 remaining;
        Step steps[MAX_STEPS];
        std::unique_ptr<u8[]> frames; // frame 0 is the original background
    };

    Section _sections[MAX_SECTIONS];
    u32 _sectionCount = 0;

    void LoadAnimation(const ITheme& theme, const u8* background);
    static void DrawFrame(const Section& section, u32 frame);
};
