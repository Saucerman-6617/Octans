/* Only the scheduler gets a virtual clock. Transport timeouts must still
 * advance on the system clock, even when the simulated receiver is silent. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>

extern uint64_t scan_time;
static uint64_t scan_tick(void) {
    return scan_time ? scan_time : GetTickCount64();
}
#define GetTickCount64 scan_tick
#include "../engine/engine.c"
