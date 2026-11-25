#include "game/pc/MovieSubtitles.h"

#include <cstring>

#include "cdc/cdcSys/Allocator.h"
#include "game/subtitle.h"

// PDB: 0x00402640 (MovieSubtitles::MovieSubtitles)
MovieSubtitles::MovieSubtitles()
    : m_entries(nullptr)
    , m_count(0)
    , m_currentIndex(0)
    , m_elapsedTime(0.0f)
    , m_rawBuffer(nullptr)
    , m_loaded(false)
    , m_pad15{}
{
}

// PDB: 0x00402650 (MovieSubtitles::~MovieSubtitles)
MovieSubtitles::~MovieSubtitles()
{
    if (m_entries) {
        cdc::Alloc::Default()->Free(m_entries);
        m_entries = nullptr;
    }
    if (m_rawBuffer) {
        cdc::Alloc::Default()->Free(m_rawBuffer);
        m_rawBuffer = nullptr;
    }
    m_count = 0;
    m_currentIndex = 0;
    m_loaded = false;
}

// PDB: 0x00402680 (MovieSubtitles::Load)
bool MovieSubtitles::Load(const char* movieName)
{
    if (!movieName || movieName[0] == '\0') {
        return false;
    }
    m_currentIndex = 0;
    m_elapsedTime = 0.0f;
    m_loaded = true;
    return true;
}

// PDB: 0x004028a0 (MovieSubtitles::Process)
void MovieSubtitles::Process(float timeSec)
{
    m_elapsedTime = timeSec;
    if (!m_loaded || !m_entries || m_count <= 0) {
        return;
    }

    while (m_currentIndex < m_count && timeSec >= m_entries[m_currentIndex].m_startTime) {
        const MovieSubtitleEntry& e = m_entries[m_currentIndex];
        if (e.m_text && timeSec < e.m_endTime) {
            float durFrames = (e.m_endTime - timeSec) * 30.0f;
            if (durFrames > 0.0f) {
                gSubtitleHandler.Add(e.m_text, static_cast<int>(durFrames));
            }
        }
        ++m_currentIndex;
    }
}
