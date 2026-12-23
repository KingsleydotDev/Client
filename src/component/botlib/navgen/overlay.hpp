#pragma once

namespace jb::bots::navgen
{
    struct OverlayPainter
    {
        void (*line)(float fromX, float fromY, float toX, float toY, float thickness, unsigned int color);
        void (*mark)(float x, float y, float size, unsigned int color);
        void (*label)(float x, float y, unsigned int color, const char* text);
    };

    void RegisterOverlayDvars();

    bool DrawOverlay(const OverlayPainter& painter, float width, float height);
}
