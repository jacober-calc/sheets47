// Original Sheets47 code, MIT license. Lifecycle structure follows official DMCP
// services and the documented Brainbox references; no GPL application code copied.
#include "app/application.hpp"
#include "ui/renderer.hpp"
#include "files.hpp"
#include "input.hpp"
#include "setup.hpp"
#include "util/text.hpp"
#include <cerrno>
#include <cstdlib>
#include <exception>
#include <memory>
#include <sys/time.h>
#include "sdk.hpp"

namespace {
using namespace sheets47;

class DeviceDisplay final : public DisplayPort {
public:
    // Clears the row once, then draws only its black runs with the ROM's own
    // fill routine (about half the calls of drawing every run in both colours).
    void row(unsigned y, const uint8_t* pixels) override {
        lcd_fill_rect(0, y, LCD_X, 1, 0);
        for (unsigned x = 0; x < LCD_X;) {
            if (x % 8 == 0 && pixels[x / 8] == 0) {
                x += 8;
                continue;
            }
            if (!black(pixels, x)) {
                ++x;
                continue;
            }
            unsigned end = x + 1;
            while (end < LCD_X && black(pixels, end)) ++end;
            lcd_fill_rect(x, y, end - x, 1, 1);
            x = end;
        }
    }
    void refresh(unsigned first, unsigned count) override {
        lcd_refresh_lines(int(first), int(count));
        lcd_refresh_wait();
    }

private:
    static bool black(const uint8_t* pixels, unsigned x) { return pixels[x / 8] & (0x80u >> (x % 8)); }
};

int app_menu(uint8_t) { return MRET_UNIMPL; }
const char* app_menu_label(uint8_t, char*, int) { return nullptr; }

[[noreturn]] void fatal(const char* message) {
    lcd_clear_buf();
    disp_stat_t display = *t20;
    display.inv = 0;
    display.bgfill = 1;
    display.lnfill = 0;
    display.newln = 0;
    lcd_setXY(&display, 4, 20);
    lcd_writeText(&display, "sheets47 0.1.0");
    lcd_setXY(&display, 4, 60);
    lcd_writeText(&display, message);
    lcd_setXY(&display, 4, 100);
    lcd_writeText(&display, "ENTER: DMCP menu");
    lcd_refresh();
    lcd_refresh_wait();
    for (;;) {
        CLR_ST(STAT_RUNNING);
        sys_sleep();
        SET_ST(STAT_RUNNING);
        if (!key_empty() && key_pop() == KEY_ENTER) {
            set_reset_magic(RUN_DMCP_MAGIC);
            sys_reset();
        }
    }
}

// Heap figures are shown only on the INFO page, so they are read only there.
void update_memory_info(Application& app) {
    TextWriter(app.memory_info)
        .text("HEAP ")
        .number(sys_free_mem() / 1024)
        .text("K / LARGEST ")
        .number(sys_largest_free_mem() / 1024)
        .text("K");
}
}  // namespace

// libstdc++'s default std::terminate handler prints a demangled type name to a
// console this device does not have, linking the C++ demangler (about 33 KiB).
// Replacing it shows the stop on the display instead.
// Hooks referenced only by library objects are marked used so LTO keeps them.
namespace __gnu_cxx {
[[gnu::used]] void __verbose_terminate_handler() { fatal("Internal error; saved files retained"); }
}  // namespace __gnu_cxx

extern "C" [[noreturn, gnu::used]] void _exit(int) { fatal("Runtime stopped; restart from DMCP"); }

// newlib routes failed internal assertions (for example a bignum allocation in
// its number formatting) here; its default prints with fiprintf to a console
// this device does not have, which links stdio. Report on the display instead.
extern "C" [[noreturn, gnu::used]] void __assert_func(const char*, int, const char*, const char*) {
    fatal("Internal error; saved files retained");
}

extern "C" {
void* __dso_handle = &__dso_handle;
void _init() {}
void _fini() {}
struct _reent;
void __wrap__free_r(struct _reent*, void* p) { std::free(p); }

// The RTC holds local wall time; seconds are encoded without a time zone.
int _gettimeofday(struct timeval* result, void*) {
    tm_t time;
    dt_t date;
    rtc_read(&time, &date);
    if (!result || date.year < 1970 || date.month < 1 || date.month > 12 || date.day < 1 || date.day > 31) {
        errno = EINVAL;
        return -1;
    }
    constexpr long UnixEpochJulianDay = 2440588;  // 1970-01-01
    result->tv_sec = static_cast<time_t>(julian_day(&date) - UnixEpochJulianDay) * 86400 + time.hour * 3600 +
                     time.min * 60 + time.sec;
    result->tv_usec = time.csec * 10000;
    return 0;
}
}

extern "C" void program_main() {
    using namespace sheets47;
    try {
        run_menu_item_app = app_menu;
        menu_line_str_app = app_menu_label;
        switch_usb_powered_freq();
        // No application clock, animation or blink timer is started.
        CLR_ST(STAT_CLK_WKUP_ENABLE | STAT_CLK_WKUP_SECONDS | STAT_CLK_WKUP_FLAG);
        auto files = std::make_unique<dmcp5::DeviceFiles>();
        auto storage = std::make_unique<Storage>(*files);
        auto app = std::make_unique<Application>(*storage);
        auto renderer = std::make_unique<Renderer>();
        DeviceDisplay display;
        if (ST(STAT_CLEAN_RESET)) {
            CLR_ST(STAT_CLEAN_RESET);
            app->notify("Clean start; FILE > OPEN restores saved work");
        } else {
            app->start();
        }
        renderer->draw(*app);
        renderer->present(display, true);
        reset_auto_off();
        for (;;) {
            if (ST(STAT_PGM_END) || ST(STAT_SUSPENDED)) {
                if (!ST(STAT_SUSPENDED)) {
                    app->suspend();  // Saves only when there are unsaved edits.
                    lcd_refresh_wait();
                    LCD_power_off(0);
                    SET_ST(STAT_SUSPENDED | STAT_OFF);
                }
                CLR_ST(STAT_RUNNING);
                sys_sleep();
                continue;
            }
            if (key_empty()) {
                CLR_ST(STAT_RUNNING);
                sys_sleep();
                if (ST(STAT_PGM_END) || ST(STAT_SUSPENDED)) continue;
            }
            SET_ST(STAT_RUNNING);
            bool redraw = false;
            if (ST(STAT_OFF)) {
                LCD_power_on();
                rtc_wakeup_delay();
                CLR_ST(STAT_OFF);
                app->resumed();
                renderer->invalidate();
                redraw = true;
            }
            if (ST(STAT_POWER_CHANGE)) {
                switch_usb_powered_freq();
                CLR_ST(STAT_POWER_CHANGE);
            }
            if (!key_empty()) {
                reset_auto_off();
                const int raw_key = key_pop();
                const auto event = dmcp5::decode_key(raw_key);
                if (app->shifted && event.key == Key::Exit) {
                    app->shifted = false;
                    SET_ST(STAT_PGM_END);  // SHIFT+EXIT powers off through the suspend path above.
                    continue;
                }
                redraw |= app->handle(event);
                if (event.key == Key::Unmapped && app->mode != Mode::Confirm) {
                    // The raw code helps verify the DM32 keymap on hardware.
                    char message[80];
                    app->notify(TextWriter(message).text("Unmapped key ").number(raw_key).text("; use FILE > SETUP").c_str());
                }
                if (app->take_setup_request()) {
                    if (dmcp5::open_setup(*app)) renderer->invalidate();
                    redraw = true;
                }
            }
            if (redraw) {
                if (app->mode == Mode::Info) update_memory_info(*app);
                try {
                    renderer->draw(*app);
                    renderer->present(display);
                } catch (const std::bad_alloc&) {
                    // Keep running with the workbook intact; the next redraw repaints everything.
                    app->notify("Memory full; cancel edit or save workbook");
                    renderer->invalidate();
                }
            }
        }
    } catch (const std::bad_alloc&) {
        fatal("Not enough free memory");
    } catch (...) {
        fatal("Unexpected error; saved files retained");
    }
}
