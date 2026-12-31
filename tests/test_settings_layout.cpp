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
    // #234: multi-monitor display selection helpers (single, subset, all).
    wchar_t spec[kTaskbarDisplayCap] = L"\\\\.\\DISPLAY1";
    const wchar_t mons3[3][CCHDEVICENAME] = { L"\\\\.\\DISPLAY1", L"\\\\.\\DISPLAY2", L"\\\\.\\DISPLAY3" };
    CHECK_AUTO(!DisplaySpecIsAll(spec) && DisplaySpecCount(spec) == 1 &&
               DisplaySpecMatches(spec, L"\\\\.\\display1") && !DisplaySpecMatches(spec, L"\\\\.\\DISPLAY2"));
    CHECK_AUTO(!DisplaySpecToggle(spec, L"\\\\.\\DISPLAY1", mons3, 3) && wcscmp(spec, L"\\\\.\\DISPLAY1") == 0);
    CHECK_AUTO(DisplaySpecToggle(spec, L"\\\\.\\DISPLAY2", mons3, 3) && DisplaySpecCount(spec) == 2 &&
               DisplaySpecMatches(spec, L"\\\\.\\DISPLAY1") && DisplaySpecMatches(spec, L"\\\\.\\DISPLAY2") &&
               !DisplaySpecMatches(spec, L"\\\\.\\DISPLAY3"));
    CHECK_AUTO(DisplaySpecToggle(spec, L"\\\\.\\DISPLAY1", mons3, 3) && DisplaySpecCount(spec) == 1 &&
               !DisplaySpecMatches(spec, L"\\\\.\\DISPLAY1") && DisplaySpecMatches(spec, L"\\\\.\\DISPLAY2"));
    CHECK_AUTO(DisplaySpecToggle(spec, L"*", mons3, 3) && DisplaySpecIsAll(spec) && DisplaySpecCount(spec) == -1 &&
               DisplaySpecMatches(spec, L"\\\\.\\DISPLAY1") && DisplaySpecMatches(spec, L"\\\\.\\DISPLAY3"));
    CHECK_AUTO(DisplaySpecToggle(spec, L"\\\\.\\DISPLAY3", mons3, 3) && !DisplaySpecIsAll(spec) &&
               DisplaySpecCount(spec) == 2 && DisplaySpecMatches(spec, L"\\\\.\\DISPLAY1") &&
               DisplaySpecMatches(spec, L"\\\\.\\DISPLAY2") && !DisplaySpecMatches(spec, L"\\\\.\\DISPLAY3"));
    const wchar_t mons1[1][CCHDEVICENAME] = { L"\\\\.\\DISPLAY1" };
    wcscpy(spec, L"*");
    CHECK_AUTO(!DisplaySpecToggle(spec, L"\\\\.\\DISPLAY1", mons1, 1) && DisplaySpecIsAll(spec));
    // Every visible screen can be selected, even when the serialized list exceeds 128 wchar_t.
    {
        wchar_t names[MAX_DEVICES][CCHDEVICENAME] = {};
        wchar_t selected[kTaskbarDisplayCap] = {};
        for (size_t i = 0; i < MAX_DEVICES; ++i) {
            _snwprintf(names[i], CCHDEVICENAME, L"\\\\.\\DISPLAY%u", static_cast<unsigned>(i + 1));
            CHECK_AUTO(DisplaySpecToggle(selected, names[i], names, static_cast<int>(i + 1)));
            CHECK_AUTO(DisplaySpecCount(selected) == static_cast<int>(i + 1) &&
                       DisplaySpecMatches(selected, names[i]));
        }
        CHECK_AUTO(!DisplaySpecToggle(selected, L"missing", names, MAX_DEVICES) &&
                   DisplaySpecCount(selected) == static_cast<int>(MAX_DEVICES));
        CHECK_AUTO(DisplaySpecToggle(selected, names[0], names, MAX_DEVICES) &&
                   !DisplaySpecMatches(selected, names[0]) && DisplaySpecMatches(selected, names[9]));
    }
    wchar_t mon_sum[64] = {};
    FormatDisplaySummary(L"*", mon_sum);
    CHECK_AUTO(wcscmp(mon_sum, Tr(STR_ALL_DISPLAYS)) == 0);
    FormatDisplaySummary(L"\\\\.\\DISPLAY1;\\\\.\\DISPLAY2", mon_sum);
    CHECK_AUTO(mon_sum[0] != L'\0' && wcscmp(mon_sum, Tr(STR_ALL_DISPLAYS)) != 0);

    // #272: hex color parsing, HSV/RGB round-trips, and per-device scale/color isolation.
    uint32_t parsed_rgb = 0;
    CHECK_AUTO(ParseHexColor(L"#FFFFFF", &parsed_rgb) && parsed_rgb == 0xFFFFFFu);
    CHECK_AUTO(ParseHexColor(L" 34de89 ", &parsed_rgb) && parsed_rgb == 0x34DE89u);
    CHECK_AUTO(!ParseHexColor(L"#FFF", &parsed_rgb) && !ParseHexColor(L"#GGGGGG", &parsed_rgb) &&
               !ParseHexColor(L"1234567", &parsed_rgb) && !ParseHexColor(L"", &parsed_rgb));
    CHECK_AUTO(!ParseHexColor(L"#00FF00AA", &parsed_rgb) && parsed_rgb == 0x34DE89u);
    CHECK_AUTO(ParseHexColor(L"#000000", &parsed_rgb) && parsed_rgb == 0);
    for (uint32_t c : {0x000000u, 0xFFFFFFu, 0xFF0000u, 0x00FF00u, 0x0000FFu, 0x34DE89u, 0x38BDF8u, 0xFFB02Eu, 0xFF5C6Cu}) {
        float h = 0.f, sv = 0.f, vv = 0.f;
        RgbToHsv(c, h, sv, vv);
        const uint32_t rt = HsvToRgb(h, sv, vv);
        const int dr = abs(static_cast<int>((c >> 16) & 0xFF) - static_cast<int>((rt >> 16) & 0xFF));
        const int dg = abs(static_cast<int>((c >> 8) & 0xFF) - static_cast<int>((rt >> 8) & 0xFF));
        const int db = abs(static_cast<int>(c & 0xFF) - static_cast<int>(rt & 0xFF));
        CHECK_AUTO(dr <= 1 && dg <= 1 && db <= 1);
    }
    wchar_t col_lbl[32] = {};
    FormatTextColorLabel(kTextColorAuto, col_lbl);
    CHECK_AUTO(wcscmp(col_lbl, Tr(STR_FOLLOW_THEME)) == 0);
    FormatTextColorLabel(kTextColorFlag | 0xFFFFFFu, col_lbl);
    CHECK_AUTO(wcscmp(col_lbl, Tr(STR_WHITE)) == 0);
    FormatTextColorLabel(kTextColorFlag | 0x123456u, col_lbl);
    CHECK_AUTO(wcscmp(col_lbl, L"#123456") == 0);
    // Resetting scale/color back to default releases per-device override bits.
    {
        DisplayPrefs dp = DisplayFor("dev_sc");
        dp.capsule_scale = 250;
        dp.capsule_text_color = kTextColorFlag | 0xFFFFFFu;
        wcscpy(dp.taskbar_display, L"\\\\.\\DISPLAY1;\\\\.\\DISPLAY2");
        ApplyDisplay("dev_sc", dp, DISP_SCALE | DISP_TEXT_COLOR | DISP_SCREEN);
        CHECK_AUTO(DisplayFor("dev_sc").capsule_scale == 250 &&
                   DisplayFor("dev_sc").capsule_text_color == (kTextColorFlag | 0xFFFFFFu) &&
                   DisplaySpecCount(DisplayFor("dev_sc").taskbar_display) == 2 &&
                   HasCustomField(DISP_SCALE) && HasCustomField(DISP_TEXT_COLOR) && HasCustomField(DISP_SCREEN));
        dp.capsule_scale = kDefaultCapsuleScale;
        dp.capsule_text_color = kTextColorAuto;
        ApplyDisplay("dev_sc", dp, DISP_SCALE | DISP_TEXT_COLOR);
        CHECK_AUTO(!HasCustomField(DISP_SCALE) && !HasCustomField(DISP_TEXT_COLOR) && HasCustomField(DISP_SCREEN));
        DisplayPrefs gscreen = DisplayFor(nullptr);
        wcscpy(gscreen.taskbar_display, L"*");
        ApplyDisplay(nullptr, gscreen, DISP_SCREEN);
        CHECK_AUTO(!HasCustomField(DISP_SCREEN) && DisplaySpecIsAll(DisplayFor("dev_sc").taskbar_display));
    }

    // A delayed tick must neither run a new animation nor acknowledge its pending frame.
    {
        HighRefreshPacer p;
        p.active = p.use_mm = true;
        p.generation = 2;
        p.pending = 1;
        CHECK_AUTO(!p.Acknowledge(1) && !p.pending);
        p.pending = 2;
        CHECK_AUTO(!p.Acknowledge(1) && p.pending == 2);
        CHECK_AUTO(p.Acknowledge(2) && !p.Acknowledge(2));
        p.pending = 2;
        p.Stop();
        CHECK_AUTO(!p.Acknowledge(2) && !p.pending && !p.IsFallback());
    }

    // #256: refresh-rate period calculation and default-off toggle state.
    CHECK_AUTO(!st.high_refresh_anim);
    CHECK_AUTO(HighRefreshPeriodMs(60) == 15 && HighRefreshPeriodMs(75) == 13 &&
               HighRefreshPeriodMs(120) == 8 && HighRefreshPeriodMs(144) == 7 &&
               HighRefreshPeriodMs(165) == 6 && HighRefreshPeriodMs(240) == 4 &&
               HighRefreshPeriodMs(360) == 3 && HighRefreshPeriodMs(500) == 3);
    ActionToggleHighRefreshAnim();
    CHECK_AUTO(st.high_refresh_anim);
    ActionToggleHighRefreshAnim();
    CHECK_AUTO(!st.high_refresh_anim);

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
                    s.rc_auto_update.bottom >= s.rc_high_refresh.top ||
                    s.rc_high_refresh.bottom >= s.rc_poll_interval.top ||
                    s.rc_details.bottom >= s.rows[0].top)) return 2;
                if (!device) {
                    const auto &hr = s.rc_high_refresh;
                    if (HitTestSettings(s, (hr.left + hr.right) / 2, (hr.top + hr.bottom) / 2) != SET_HIT_HIGH_REFRESH)
                        return 20;
                    s.focused_hit = SET_HIT_AUTOSTART;
                    if (NextSettingsHit(s, false) != SET_HIT_AUTO_UPDATE) return 16;
                    s.focused_hit = SET_HIT_AUTO_UPDATE;
                    if (NextSettingsHit(s, false) != SET_HIT_HIGH_REFRESH) return 21;
                    s.focused_hit = SET_HIT_POLL_INTERVAL;
                    if (NextSettingsHit(s, true) != SET_HIT_HIGH_REFRESH || NextSettingsHit(s, false) != SET_HIT_DISPLAY_MODE)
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
                    s.rc_appearance.top >= (device ? s.rc_scale.top : s.rc_numbers.top) ||
                    (device && s.rc_scale.bottom >= s.rc_numbers.top) ||
                    s.rc_transparency.bottom > s.rc_appearance.bottom)) return 6;
                if (mode) {
                    const float x = SliderRight(s);
                    const auto hit_row = [&](const D2D1_RECT_F &row) {
                        return HitTestSettings(s, x, (row.top + row.bottom) * .5f);
                    };
                    if ((hit_row(s.rc_scale) == SET_HIT_SCALE) != (device != 0) ||
                        (hit_row(s.rc_text_color) == SET_HIT_TEXT_COLOR) != (device != 0 && s.prefs.capsule_numbers) ||
                        (hit_row(s.rc_gap) == SET_HIT_GAP) != s.prefs.capsule_numbers ||
                        (hit_row(s.rc_radius) == SET_HIT_RADIUS) != s.prefs.capsule_background ||
                        (hit_row(s.rc_transparency) == SET_HIT_TRANSPARENCY) != s.prefs.capsule_background)
                        return 19;
                    s.focused_hit = SET_HIT_ANCHOR;
                    const int next = NextSettingsHit(s, false);
                    if (next != (flags & 16 ? SET_HIT_CAPSULE_SLIDER : SET_HIT_MARGIN)) return 7;
                    s.focused_hit = next;
                    if (NextSettingsHit(s, true) != SET_HIT_ANCHOR ||
                        NextSettingsHit(s, false) != (device ? SET_HIT_SCALE : SET_HIT_NUMBERS) ||
                        s.rc_anchor.bottom >= s.rc_slider.top || s.rc_slider.bottom > s.rc_numbers.top) return 8;
                    if (device && s.prefs.capsule_numbers) {
                        s.focused_hit = SET_HIT_BOLD;
                        if (NextSettingsHit(s, false) != SET_HIT_TEXT_COLOR) return 22;
                        s.focused_hit = SET_HIT_TEXT_COLOR;
                        if (NextSettingsHit(s, false) != SET_HIT_GAP) return 23;
                        if (s.rc_bold.bottom > s.rc_text_color.top || s.rc_text_color.bottom > s.rc_gap.top) return 24;
                    }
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
            if (device) {
                LayoutSettings(s, 600);
                s.drag_hit = SET_HIT_SCALE;
                const float sl = OptionLeft(s, SET_HIT_SCALE), sr = SliderRight(s);
                const float sy = (s.rc_scale.top + s.rc_scale.bottom) / 2;
                const int steps = (kMaxCapsuleScale - kMinCapsuleScale) / kCapsuleScaleStep;
                if (sr - sl < static_cast<float>(steps)) return 25;
                for (int k = 0; k <= steps; ++k) {
                    const int want = kMinCapsuleScale + k * kCapsuleScaleStep;
                    const float x = roundf(sl + (sr - sl) * k / steps);
                    if (HitTestSettings(s, x, sy) != SET_HIT_SCALE || OptionAt(s, x) != want) return 26;
                }
                NudgeOption(s, SET_HIT_SCALE, 1);
                if (s.prefs.capsule_scale != kMinCapsuleScale + kCapsuleScaleStep) return 27;
                NudgeOption(s, SET_HIT_SCALE, 0, VK_END);
                if (s.prefs.capsule_scale != kMaxCapsuleScale) return 28;
                NudgeOption(s, SET_HIT_SCALE, 0, VK_HOME);
                if (s.prefs.capsule_scale != kMinCapsuleScale) return 29;
                ++checked;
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
