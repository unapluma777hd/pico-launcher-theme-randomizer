#include "common.h"
#include <string.h>
#include <nds/arm9/background.h>
#include "json/ArduinoJson.h"
#include "core/mini-printf.h"
#include "../ITheme.h"
#include "CustomSubBackground.h"

#define ANIMATION_JSON_SIZE  16384
#define ANIMATION_JSON_MAX_FILE  16384

void CustomSubBackground::VBlank()
{
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0xF) | 5 | (4 << 8);
    REG_BG2CNT_SUB = BG_BMP16_256x256 | BG_PRIORITY_3 | BG_COLOR_16 | BG_MAP_BASE(2);
    REG_BG2HOFS_SUB = 0;
    REG_BG2VOFS_SUB = 0;
    REG_BG2X_SUB = 0;
    REG_BG2Y_SUB = 0;
    REG_BG2PA_SUB = 256;
    REG_BG2PB_SUB = 0;
    REG_BG2PC_SUB = 0;
    REG_BG2PD_SUB = 256;

    for (u32 i = 0; i < _sectionCount; i++)
    {
        Section& section = _sections[i];
        if (--section.remaining != 0)
            continue;

        const u32 previous = section.steps[section.currentStep].frame;
        section.currentStep = (section.currentStep + 1) % section.stepCount;
        const Step& step = section.steps[section.currentStep];
        section.remaining = step.duration;
        if (step.frame != previous)
            DrawFrame(section, step.frame);
    }
}

void CustomSubBackground::DrawFrame(const Section& section, u32 frame)
{
    const u16* source = reinterpret_cast<const u16*>(section.frames.get())
        + frame * section.width * section.height;
    // VRAM does not accept 8 bit writes, so copy halfword by halfword
    vu16* destination = reinterpret_cast<vu16*>((u8*)BG_GFX_SUB + 0x8000)
        + section.y * 256 + section.x;
    for (u32 row = 0; row < section.height; row++)
    {
        for (u32 column = 0; column < section.width; column++)
            destination[column] = source[column];
        source += section.width;
        destination += 256;
    }
}

void CustomSubBackground::LoadAnimation(const ITheme& theme, const u8* background)
{
    const auto file = std::make_unique<File>();
    if (!theme.OpenThemeFile(*file, "animation.json"))
        return;

    const u32 fileSize = file->GetSize();
    if (fileSize == 0 || fileSize > ANIMATION_JSON_MAX_FILE)
        return;

    std::unique_ptr<u8[]> fileData(new(cache_align) u8[fileSize]);
    if (!file->ReadExact(fileData.get(), fileSize))
        return;

    DynamicJsonDocument json(ANIMATION_JSON_SIZE);
    if (deserializeJson(json, fileData.get(), fileSize) != DeserializationError::Ok)
        return;

    u32 totalBytes = 0;
    u32 count = 0;
    u32 index = 0; // position in the json, it selects animN.bin
    for (JsonObjectConst item : json["secciones"].as<JsonArrayConst>())
    {
        const u32 fileIndex = index++;
        if (count >= MAX_SECTIONS)
            break;

        const int x = item["x"] | -1;
        const int y = item["y"] | -1;
        const int width = item["ancho"] | 0;
        const int height = item["alto"] | 0;
        const int frameCount = item["cuadros"] | 0;
        const JsonArrayConst steps = item["pasos"];

        if (x < 0 || y < 0 || width < 1 || height < 1 || width > 256 || height > 192
            || x > 256 - width || y > 192 - height
            || frameCount < 1 || frameCount > (int)MAX_FRAMES
            || steps.size() < 1 || steps.size() > MAX_STEPS)
            continue;

        const u32 frameBytes = width * height * 2;
        const u32 newBytes = frameBytes * frameCount;
        if (frameBytes > MAX_FRAME_BYTES || totalBytes + newBytes > MAX_ANIMATION_BYTES)
            continue;

        Section& section = _sections[count];
        section.x = x;
        section.y = y;
        section.width = width;
        section.height = height;
        section.stepCount = 0;
        for (JsonArrayConst pair : steps)
        {
            const int frame = pair[0] | -1;
            int milliseconds = pair[1] | 0;
            if (frame < 0 || frame > frameCount)
                break;
            if (milliseconds < 0)
                milliseconds = 0;
            else if (milliseconds > 600000)
                milliseconds = 600000;
            u32 vblanks = (milliseconds * 60 + 500) / 1000;
            if (vblanks < 1)
                vblanks = 1;
            section.steps[section.stepCount++] = { (u8)frame, (u16)vblanks };
        }
        if (section.stepCount != steps.size())
            continue;

        TCHAR name[16];
        mini_snprintf(name, sizeof(name), "anim%d.bin", (int)fileIndex);
        const auto frameFile = std::make_unique<File>();
        if (!theme.OpenThemeFile(*frameFile, name) || frameFile->GetSize() != newBytes)
            continue;

        std::unique_ptr<u8[]> newFrames(new(cache_align) u8[newBytes]);
        if (!frameFile->ReadExact(newFrames.get(), newBytes))
            continue;

        section.frames.reset(new(cache_align) u8[frameBytes + newBytes]);
        for (int row = 0; row < height; row++)
        {
            memcpy(section.frames.get() + row * width * 2,
                background + ((y + row) * 256 + x) * 2, width * 2);
        }
        memcpy(section.frames.get() + frameBytes, newFrames.get(), newBytes);

        section.currentStep = 0;
        section.remaining = section.steps[0].duration;
        if (section.steps[0].frame != 0)
            DrawFrame(section, section.steps[0].frame);

        totalBytes += newBytes;
        count++;
    }
    _sectionCount = count; // set last, so VBlank only sees complete sections
}

void CustomSubBackground::LoadResources(const ITheme& theme, const VramContext& vramContext)
{
    _sectionCount = 0;
    auto tmpBuf = std::unique_ptr<u8[]>(new(cache_align) u8[256 * 192 * 2]);
    const auto file = std::make_unique<File>();
    if (theme.OpenThemeFile(*file, "topbg.bin"))
    {
        u32 bytesRead = 0;
        file->Read(tmpBuf.get(), 256 * 192 * 2, bytesRead);
        memcpy((u8*)BG_GFX_SUB + 0x8000, tmpBuf.get(), 256 * 192 * 2);
        file->Close();
        if (bytesRead == 256 * 192 * 2)
            LoadAnimation(theme, tmpBuf.get());
    }
}
