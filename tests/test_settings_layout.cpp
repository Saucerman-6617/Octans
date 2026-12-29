// Standalone layout check linked against the built UI archive. No windows or config writes.
#include "../ui/ui_settings_dlg.cpp"
#include "../ui/ui_panel.h"
#include <cstdio>
#include <utility>

int main() {
    using namespace octans_ui;
    int checked = 0;
    static_assert(sizeof(octans_device_view_t) == 296, "keep device snapshot ABI");
    auto &st = GetState();
    st.demo_hooks.on_action = [](int, void *) {};
    int idx[MAX_DEVICES] = {};
    octans_device_view_t views[4] = {};
    for (int i = 0; i < 4; ++i) views[i].id[0] = static_cast<char>('a' + i);
    auto select = [&]() { return SelectAutoTaskbar(views, 4, idx); };
#define CHECK_AUTO(expr) do { if (!(expr)) { printf("auto taskbar failure at %d\n", __LINE__); return 4; } ++checked; } while (0)
    st.display_mode = DISPLAY_MODE_BOTH;
    CHECK_AUTO(!st.auto_taskbar && !select());
    st.auto_taskbar = true;
    views[1].power_state = OCTANS_PWR_SLEEPING;
    views[2].power_state = OCTANS_PWR_OFFLINE;
    CHECK_AUTO(select() == 2 && idx[0] == 0 && idx[1] == 3 && !st.pinned_count);
    std::swap(views[0], views[3]);
    views[1].power_state = OCTANS_PWR_CHARGING;
    CHECK_AUTO(select() == 3 && idx[0] == 3 && idx[1] == 0 && idx[2] == 1);
    auto all = [](const char *) { return true; };
    auto only_a = [](const char *id) { return !strcmp(id, "a"); };
    CHECK_AUTO(!PanelStartupDevice(st, [](const char *) { return false; }));
    CHECK_AUTO(PanelStartupDevice(st, all) == st.auto_entries[0].id && st.auto_entries[0].id[0] == 'a');
    views[3].power_state = OCTANS_PWR_SLEEPING;
    CHECK_AUTO(select() == 3 && idx[0] == 3);
    st.hide_sleeping_capsules = true;
    CHECK_AUTO(select() == 2 && idx[0] == 0);
    st.hide_sleeping_capsules = false;
    CHECK_AUTO(select() == 3 && idx[0] == 3);
    views[3].source_removed = 1;
    CHECK_AUTO(select() == 2 && idx[0] == 0);
    views[3].source_removed = 0;
    CHECK_AUTO(select() == 2);
    views[3].power_state = OCTANS_PWR_DISCHARGING;
    CHECK_AUTO(select() == 3 && idx[2] == 3);
    st.pinned_count = st.hidden_count = 1;
    strcpy(st.pinned_ids[0], "b");
    strcpy(st.hidden_ids[0], "d");
    CHECK_AUTO(select() == 1 && idx[0] == 3 && !strcmp(st.pinned_ids[0], "b"));
    CHECK_AUTO(PanelStartupDevice(st, all) == st.pinned_ids[0]);
    CHECK_AUTO(PanelStartupDevice(st, only_a) == st.auto_entries[0].id);
    ActionToggleAutoTaskbar("a");
    CHECK_AUTO(!select() && !AutoTaskbarEnabled("a"));
    ActionToggleAutoTaskbar("a");
    CHECK_AUTO(select() == 1 && AutoTaskbarEnabled("a"));
    strcpy(st.displays[0].id, "a");
    st.displays[0].mask = DISP_MODE;
    st.displays[0].prefs.display_mode = DISPLAY_MODE_TRAY_ONLY;
    CHECK_AUTO(!select());
    st.displays[0] = {};
    st.hidden_count = st.pinned_count = 0;
    views[1] = views[3];
    CHECK_AUTO(select() == 2);
    st.display_mode = DISPLAY_MODE_TRAY_ONLY;
    CHECK_AUTO(!select() && !st.auto_count);
    st.display_mode = DISPLAY_MODE_TASKBAR_ONLY;
    CHECK_AUTO(select() == 2);
    CHECK_AUTO(PanelStartupDevice(st, all) == st.auto_entries[0].id);
    CHECK_AUTO(PanelStartupDevice(st, only_a) == st.auto_entries[1].id);
    st.pinned_count = MAX_DEVICES;
    SettingsState full{};
    strcpy(full.id, "a");
    ChangeMode(full, DISPLAY_MODE_TRAY_ONLY);
    CHECK_AUTO(full.prefs.display_mode == DISPLAY_MODE_TASKBAR_ONLY && select() == 2);
    auto moved = full.prefs;
    moved.capsule_anchor = ANCHOR_CUSTOM;
    ApplyDisplay("a", moved, DISP_MODE | DISP_POSITION | DISP_SCREEN);
    CHECK_AUTO(DisplayFor("a").capsule_anchor != ANCHOR_CUSTOM && st.pinned_count == MAX_DEVICES);
    st.pinned_count = 0;
    st.auto_taskbar = false;
    CHECK_AUTO(!select() && !st.auto_count && !st.pinned_count);
    // Hover belongs to the round thumb, not the track or the corners of its box.
    SliderPointer pointer;
    pointer.Move(35, 20);
    CHECK_AUTO(!pointer.Hover(80, 20, 6));
    CHECK_AUTO(!pointer.Move(50, 20) && pointer.Move(80, 20) && pointer.OnThumb());
    CHECK_AUTO(!pointer.Move(84, 24) && pointer.Move(85, 25) && !pointer.OnThumb());
    CHECK_AUTO(pointer.Move(80, 20) && !pointer.Hover(90, 20, 6));
    // Returning from device settings must not silently clear other overrides.
    SettingsState local{}, global{};
    strcpy(local.id, "a");
    local.prefs = DisplayFor(local.id);
    global.prefs = DisplayFor(nullptr);
    ChangeMode(local, DISPLAY_MODE_TASKBAR_ONLY);
    CHECK_AUTO(IsDevicePinned(st, "a") && HasTaskbarPinOverride() && !OffersAutoTaskbar(local));
    local.prefs.capsule_gap = -4;
    local.prefs.capsule_margin = -7;
    local.prefs.capsule_anchor = ANCHOR_BEFORE_APPS;
    ApplySetting(local, DISP_GAP | DISP_MARGIN | DISP_POSITION);
    ActionSetPollIntervalSeconds(120, "a");
    ApplySetting(global, DISP_MARGIN);
    CHECK_AUTO(DisplayFor("a").capsule_margin == kDefaultCapsuleMargin && DisplayFor("a").capsule_gap == -4 &&
               DisplayFor("a").poll_interval_seconds == 120 && DisplayFor("a").capsule_anchor == ANCHOR_BEFORE_APPS);
    ActionSetPollIntervalSeconds(global.prefs.poll_interval_seconds, "");
    CHECK_AUTO(!HasCustomField(DISP_POLL) && HasCustomField(DISP_POSITION) && HasCustomField(DISP_GAP));
    ChangeMode(global, DISPLAY_MODE_TRAY_ONLY);
    CHECK_AUTO(!HasTaskbarPinOverride() && DisplayFor("a").display_mode == DISPLAY_MODE_TRAY_ONLY &&
               DisplayFor("a").capsule_gap == -4 && IsDevicePinned(st, "a"));
    // In tray-only mode a pinned device can keep the sleep switch visible.
    // Changing the global mode clears its override before the first frame.
    for (auto mode : {DISPLAY_MODE_TASKBAR_ONLY, DISPLAY_MODE_BOTH}) {
        ChangeMode(local, DISPLAY_MODE_TASKBAR_ONLY);
        InitModeLayout(global);
        LayoutSettings(global, 600);
        const float bottom = global.rc_display_card.bottom;
        global.focused_hit = SET_HIT_DISPLAY_MODE;
        CHECK_AUTO(!global.expanded && global.rc_sleep.right > 0 &&
                   NextSettingsHit(global, false) == SET_HIT_HIDE_SLEEPING);
        ChangeMode(global, mode);
        CHECK_AUTO(!HasTaskbarPinOverride() && ShowSleepRow(global));
        for (float progress : {0.f, .02f, .2f, .85f, 1.f}) {
            global.expanded = progress;
            LayoutSettings(global, 600);
            const auto &r = global.rc_sleep;
            CHECK_AUTO(r.right > 0 && global.rc_display_card.bottom >= bottom &&
                       HitTestSettings(global, (r.left + r.right) / 2, (r.top + r.bottom) / 2) == SET_HIT_HIDE_SLEEPING);
        }
        ChangeMode(global, DISPLAY_MODE_TRAY_ONLY);
        CHECK_AUTO(!ShowSleepRow(global));
    }
    // A seventeenth device must not replace the first device's alert or icon.
    st.kind_override_count = st.alert_config_count = MAX_DEVICES;
    strcpy(st.kind_overrides[0].id, "first");
    strcpy(st.alert_configs[0].id, "first");
    ActionSetDeviceKind("extra", OCTANS_DEV_MOUSE);
    ActionSetDeviceAlert("extra", true, 20);
    CHECK_AUTO(!strcmp(st.kind_overrides[0].id, "first") && !strcmp(st.alert_configs[0].id, "first"));
    ActionSetDeviceKind("first", OCTANS_DEV_KEYBOARD);
    ActionSetDeviceAlert("first", true, 25);
    CHECK_AUTO(st.kind_overrides[0].kind == OCTANS_DEV_KEYBOARD && GetDeviceAlertThreshold(st, "first") == 25);
    st.kind_override_count = st.alert_config_count = 0;
    // Full override storage must leave both the UI and stored values unchanged.
    for (auto &entry : st.displays) entry.mask = DISP_MARGIN;
    SettingsState extra{};
    strcpy(extra.id, "extra");
    extra.prefs = DisplayFor(extra.id);
    NudgeOption(extra, SET_HIT_MARGIN, 1);
    CHECK_AUTO(extra.prefs.capsule_margin == DisplayFor(extra.id).capsule_margin);
    for (auto &entry : st.displays) entry = {};
    st.display_mode = DISPLAY_MODE_TASKBAR_ONLY;
    st.pinned_count = 0;
#undef CHECK_AUTO
    for (int device = 0; device < 4; ++device) {
        st.auto_taskbar = device >= 2;
        st.pinned_count = device == 3;
        strcpy(st.pinned_ids[0], "a");
        for (int mode = 0; mode <= 2; ++mode) {
            for (int flags = 0; flags < 32; ++flags) {
                SettingsState s{};
                if (device) s.id[0] = 'a';
                if (device >= 2) s.query_mode = 0;
                s.width_scale = 1.f;
                s.prefs.display_mode = static_cast<BatteryDisplayMode>(mode);
                InitModeLayout(s);
                s.nebula_pos = (flags & 2) != 0;
                s.numbers_pos = (flags & 4) != 0;
                s.background_pos = (flags & 8) != 0;
                s.prefs.capsule_anchor = flags & 16 ? ANCHOR_CUSTOM : ANCHOR_BEFORE_APPS;
                s.prefs.capsule_numbers = s.numbers_pos > 0;
                s.prefs.capsule_background = s.background_pos > 0;
                LayoutSettings(s, flags & 1 ? 600.f : 1080.f);
                const auto &r = s.rc_sleep;
                int hit = HitTestSettings(s, (r.left + r.right) / 2, (r.top + r.bottom) / 2);
                const bool sleep = !device && mode;
                if ((r.right > 0) != sleep || (sleep && (hit != SET_HIT_HIDE_SLEEPING || r.bottom - r.top < 28 ||
                    r.top < s.rc_display_mode.bottom || r.bottom > s.rc_details.top))) return 1;
                if (s.rc_poll_interval.bottom > s.rc_gen_card.bottom || s.rc_gen_card.bottom >= s.rc_display_card.top ||
                    s.rc_details.bottom >= s.logical_h || (device ? s.rc_alert.bottom >= s.rc_poll_interval.top :
                    s.rc_auto_update.bottom >= s.rc_poll_interval.top || s.rc_details.bottom >= s.rows[0].top)) return 2;
                if (!device) {
                    s.focused_hit = SET_HIT_AUTOSTART;
                    if (NextSettingsHit(s, false) != SET_HIT_AUTO_UPDATE) return 16;
                    s.focused_hit = SET_HIT_POLL_INTERVAL;
                    if (NextSettingsHit(s, true) != SET_HIT_AUTO_UPDATE || NextSettingsHit(s, false) != SET_HIT_DISPLAY_MODE)
                        return 17;
                    s.focused_hit = SET_HIT_DISPLAY_MODE;
                    if (!mode && NextSettingsHit(s, false) != SET_HIT_LANGUAGE) return 18;
                }
                const auto &a = s.rc_auto_bar;
                const bool offered = mode && (!device || device == 2);
                if ((a.right > 0) != offered || (offered &&
                    (HitTestSettings(s, (a.left + a.right)/2, (a.top + a.bottom)/2) != SET_HIT_AUTO_TASKBAR ||
                     a.top < s.rc_display_mode.bottom || a.bottom - a.top < 28 ||
                     a.bottom > (device ? s.rc_details.top : r.top)))) return 3;
                if (s.query_mode >= 0 && (s.rc_poll_interval.bottom > s.rc_query_mode.top ||
                    s.rc_query_mode.bottom >= s.rc_display_card.top)) return 5;
                if (mode && (s.rc_display_card.bottom >= s.rc_appearance.top ||
                    s.rc_appearance.top >= s.rc_numbers.top || s.rc_transparency.bottom > s.rc_appearance.bottom)) return 6;
                if (mode) {
                    const float x = SliderRight(s);
                    const auto hit_row = [&](const D2D1_RECT_F &row) {
                        return HitTestSettings(s, x, (row.top + row.bottom) * .5f);
                    };
                    if ((hit_row(s.rc_gap) == SET_HIT_GAP) != s.prefs.capsule_numbers ||
                        (hit_row(s.rc_radius) == SET_HIT_RADIUS) != s.prefs.capsule_background ||
                        (hit_row(s.rc_transparency) == SET_HIT_TRANSPARENCY) != s.prefs.capsule_background)
                        return 19;
                    s.focused_hit = SET_HIT_ANCHOR;
                    const int next = NextSettingsHit(s, false);
                    if (next != (flags & 16 ? SET_HIT_CAPSULE_SLIDER : SET_HIT_MARGIN)) return 7;
                    s.focused_hit = next;
                    if (NextSettingsHit(s, true) != SET_HIT_ANCHOR || NextSettingsHit(s, false) != SET_HIT_NUMBERS ||
                        s.rc_anchor.bottom >= s.rc_slider.top || s.rc_slider.bottom > s.rc_numbers.top) return 8;
                }
                if (!(flags & 16)) {
                    const float cy = (s.rc_slider.top + s.rc_slider.bottom) * .5f;
                    if ((HitTestSettings(s, OptionLeft(s), cy) == SET_HIT_MARGIN) != (mode != 0)) return 9;
                    s.drag_hit = SET_HIT_MARGIN;
                    if (OptionAt(s, OptionLeft(s, SET_HIT_MARGIN)) != kMinCapsuleMargin || OptionAt(s, SliderRight(s)) != kMaxCapsuleMargin ||
                        OptionField(s.drag_hit) != DISP_MARGIN) return 10;
                    OptionValue(s.prefs, SET_HIT_MARGIN) = 0;
                    if (s.prefs.capsule_margin || s.prefs.capsule_gap != kDefaultCapsuleGap) return 11;
                }
                ++checked;
            }
        }
    }
    // Every integer on the preset slider must be reachable, even with the
    // wider English/Russian captions. Custom travel shares the same row.
    for (int lang = 0; lang < UI_LANG_COUNT; ++lang) {
        st.language = static_cast<UiLanguage>(lang);
        for (bool device : {false, true}) {
            SettingsState s{};
            if (device) s.id[0] = 'a';
            s.prefs.display_mode = DISPLAY_MODE_TASKBAR_ONLY;
            InitModeLayout(s);
            s.background_pos = s.numbers_pos = 1;
            if (!device) {
                s.nebula_pos = 1;
                for (float limit : {600.f, 1080.f}) {
                    LayoutSettings(s, limit);
                    for (auto row : {s.rc_poll_interval, s.rc_nebula, s.rc_taskbar_monitor, s.rc_anchor}) {
                        const float mid = (row.top + row.bottom) / 2;
                        if (mid - 16 < row.top || mid + 15 > row.bottom) return 19;
                        ++checked;
                    }
                }
            }
            for (int anchor = ANCHOR_AUTO; anchor <= ANCHOR_LAST; ++anchor) {
                s.prefs.capsule_anchor = static_cast<CapsuleAnchor>(anchor);
                LayoutSettings(s, 600);
                s.focused_hit = SET_HIT_ANCHOR;
                const bool custom = anchor == ANCHOR_CUSTOM;
                if (NextSettingsHit(s, false) != (custom ? SET_HIT_CAPSULE_SLIDER : SET_HIT_MARGIN)) return 12;
                const float y = (s.rc_slider.top + s.rc_slider.bottom) / 2;
                if (custom) {
                    if (HitTestSettings(s, OptionLeft(s), y) == SET_HIT_MARGIN) return 13;
                } else {
                    s.drag_hit = SET_HIT_MARGIN;
                    const float left = OptionLeft(s, SET_HIT_MARGIN), right = SliderRight(s);
                    const int low = (anchor == ANCHOR_BEFORE_APPS || anchor == ANCHOR_AFTER_APPS) ?
                        kMinCapsuleMargin : 0;
                    if (right - left < kMaxCapsuleMargin - low) return 14;
                    for (int v = low; v <= kMaxCapsuleMargin; ++v) {
                        const float x = roundf(left + (right - left) * (v - low) / (kMaxCapsuleMargin - low));
                        if (HitTestSettings(s, x, y) != SET_HIT_MARGIN || OptionAt(s, x) != v) return 15;
                    }
                }
                ++checked;
            }
        }
    }
    printf("Settings layout: %d checks passed\n", checked);
}
