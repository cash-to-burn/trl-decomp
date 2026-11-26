#include "game/pc/MovieSubtitles.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "cdc/cdcFile/FileSystem.h"
#include "cdc/cdcSys/Allocator.h"
#include "game/Save/SaveInfo.h"
#include "game/font.h"
#include "game/main.h"
#include "game/subtitle.h"

// 0x0045c390 (returns global cdc::FileSystem*)
extern cdc::FileSystem* GetFS();
// 0x004315d0 (PDB: 0x00432860 / FONT_SetColour)
extern void FONT_SetColour(uint32_t colour);
// 0x00431600 (PDB: 0x00432890 / FONT_GetColour)
extern uint32_t FONT_GetColour();

// 0x004020d0 (PDB: 0x00402640 / ??0MovieSubtitles@@QAE@XZ)
MovieSubtitles::MovieSubtitles()
{
    mSubtitleData = nullptr;
    mNextFrame = 0;
    mSubtitleStart = nullptr;
    mSubtitleEnd = nullptr;
}

// 0x004020e0 (PDB: 0x00402650 / ??1MovieSubtitles@@QAE@XZ)
MovieSubtitles::~MovieSubtitles()
{
    if (mSubtitleData != nullptr) {
        cdc::Alloc::Default()->Free(mSubtitleData);
        mSubtitleData = nullptr;
    }
}

// 0x00402110 (PDB: 0x00402680 / ?Load@MovieSubtitles@@QAEXPBD@Z)
void MovieSubtitles::Load(const char* movieName)
{
    char baseName[128];
    std::strcpy(baseName, movieName);

    if (std::strrchr(baseName, '_') != nullptr) {
        *std::strrchr(baseName, '_') = '\0';
    }
    std::strcat(baseName, "_5");

    char path[128];
    std::sprintf(path, "\\TR7\\local\\strings\\movies\\%s.sch", baseName);

    if (!GetFS()->FileExists(path)) {
        return;
    }

    mSubtitleSize = static_cast<int>(GetFS()->GetFileSize(path));
    mSubtitleData = static_cast<char*>(FSHelper_ReadFile(path, 0, GetFS()));

    static const char* const kLangTags[9] = {
        "lang_english",   // 0x00efd4dc
        "lang_french",    // 0x00efd4d0
        "lang_german",    // 0x00efd4c4
        "lang_italian",   // 0x00efd4b4
        "lang_spanish",   // 0x00efd4a4
        "lang_japanese",  // 0x00efd494
        "lang_portugese", // 0x00efd484
        "lang_polish",    // 0x00efd478
        "lang_ukenglish", // 0x00efd468
    };

    const char* langTag = nullptr;
    int16_t lang = GlobalSave->subtitleLanguage;
    if (lang >= 0 && lang <= 8) {
        langTag = kLangTags[lang];
    }

    char* p = mSubtitleData;
    char* end = mSubtitleData + mSubtitleSize;

    if (langTag != nullptr) {
        size_t tagLen = std::strlen(langTag);
        while (p < end) {
            if (std::strncmp(p, langTag, tagLen) == 0) {
                while (p < end && *p != '"' && *p != '\n') {
                    ++p;
                }
                if (p >= end) {
                    break;
                }
                if (*p == '"') {
                    ++p;
                    char* lineEnd = p;
                    while (lineEnd < end && *lineEnd != '\n') {
                        ++lineEnd;
                    }
                    while (*lineEnd != '"') {
                        --lineEnd;
                    }
                    if (p <= lineEnd) {
                        mSubtitleStart = p;
                        mSubtitleEnd = lineEnd;
                        return;
                    }
                }
            } else {
                while (p < end && *p != '\n') {
                    ++p;
                }
                if (p >= end) {
                    break;
                }
                ++p;
            }
        }
    }

    cdc::Alloc::Default()->Free(mSubtitleData);
    mSubtitleData = nullptr;
    mSubtitleStart = nullptr;
    mSubtitleEnd = nullptr;
}

// 0x00402330 (PDB: 0x004028a0 / ?Process@MovieSubtitles@@QAEXH@Z)
void MovieSubtitles::Process(int frame)
{
    if (mSubtitleStart < mSubtitleEnd) {
        if (mSubtitleStart[0] == '\\' && mSubtitleStart[1] == '(') {
            double secs = std::atof(mSubtitleStart + 2);
            mNextFrame = static_cast<int>(secs * 30.0 + 0.5);
            while (mSubtitleStart < mSubtitleEnd && *mSubtitleStart != ')') {
                ++mSubtitleStart;
            }
            ++mSubtitleStart;
        }

        if (frame >= mNextFrame) {
            char line[256] = {};
            int len = 0;
            while (len < 255 && mSubtitleStart < mSubtitleEnd) {
                char ch = *mSubtitleStart;
                if (ch == '\\') {
                    if (mSubtitleStart[1] == '(') {
                        break;
                    }
                    ++mSubtitleStart;
                    ch = *mSubtitleStart;
                    if (ch == 'n') {
                        ++mSubtitleStart;
                        line[len] = '\0';
                        if (len != 0) {
                            gSubtitleHandler.Add(line, 90);
                        }
                        len = 0;
                        continue;
                    }
                    line[len] = static_cast<char>(line[len] + ch);
                } else {
                    line[len] = ch;
                }
                ++mSubtitleStart;
                ++len;
            }
            line[len] = '\0';
            if (len != 0) {
                gSubtitleHandler.Add(line, 90);
            }
        }
    }

    float sx = 0.0f;
    float sy = 0.0f;
    Font::GetScale(&sx, &sy);
    uint32_t oldColor = FONT_GetColour();
    Font::SetScale(1.0f, 1.0f);
    FONT_SetColour(0x80808080u);
    gSubtitleHandler.Draw();
    Font::SetScale(sx, sy);
    FONT_SetColour(oldColor);
}
