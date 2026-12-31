/* Only the scheduler gets a virtual clock. Transport timeouts must still
 * advance on the system clock, even when the simulated receiver is silent. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include "../core/hid_dev.h"

/* Exercise a real Win32 name collision without touching the tray's mutex. */
const wchar_t *scan_mutex_name;
static HANDLE scan_open_poll_mutex(const wchar_t *name) {
    return octans_hid_open_poll_mutex(scan_mutex_name ? scan_mutex_name : name);
}
#define octans_hid_open_poll_mutex scan_open_poll_mutex

extern uint64_t scan_time;
static uint64_t scan_tick(void) {
    return scan_time ? scan_time : GetTickCount64();
}
#define GetTickCount64 scan_tick
#include "../engine/engine.c"
