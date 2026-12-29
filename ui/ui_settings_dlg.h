#ifndef OCTANS_UI_SETTINGS_DLG_H
#define OCTANS_UI_SETTINGS_DLG_H

#include "ui_internal.h"

namespace octans_ui {

// The whole track accepts a press. Hover follows the small circle that was
// drawn, so moving along the rest of a track does not trigger extra paints.
struct SliderPointer {
    float x = -1, y = -1;
    float cx = 0, cy = 0, radius = 0;

    bool OnThumb() const {
        const float dx = x - cx, dy = y - cy;
        return radius > 0 && dx * dx + dy * dy <= radius * radius;
    }
    bool Move(float px, float py) {
        const bool was_over = OnThumb();
        x = px;
        y = py;
        return was_over != OnThumb();
    }
    bool Hover(float center_x, float center_y, float normal_radius) {
        cx = center_x;
        cy = center_y;
        radius = normal_radius;
        return OnThumb();
    }
};

// Shared by the device menu and global settings.
struct ThemeSelector {
    D2D1_RECT_F track = {}, segments[3] = {};
    float pos = 0, target = 0, press = 0;

    void Layout(D2D1_RECT_F bounds);
    int Hit(float x, float y) const;
    void Draw(ID2D1RenderTarget *rt, ID2D1SolidColorBrush *brush, ID2D1Factory *factory,
              ID2D1StrokeStyle *stroke, IDWriteFactory *write, IDWriteTextFormat *font,
              float blend, int hover, int focus, bool mixed) const;
};

/* Show the native borderless Settings window (General toggles + Interface Language).
 * Returns true when the calling menu should also close. */
bool ShowSettingsDialog(HWND owner, const char *device_id = nullptr);

void ShowPendingSettingsPage();

} /* namespace octans_ui */

#endif /* OCTANS_UI_SETTINGS_DLG_H */
