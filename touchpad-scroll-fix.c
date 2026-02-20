/*
 * A simple fix for touchpad scroll speed in Wayland.
 */

/*
 * Copyright (c) 2026 Vladislav A
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH
 * REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY
 * AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT,
 * INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM
 * LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR
 * OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR
 * PERFORMANCE OF THIS SOFTWARE.
 */

/*
 * sudo apt-get install build-essential libinput-dev
 * cc -m64 -fPIC -shared -ldl -linput -o touchpad-scroll-fix.so touchpad-scroll-fix.c
 * sudo cp touchpad-scroll-fix.so /usr/local/lib/touchpad-scroll-fix.so
 * echo '0.5' | sudo tee /usr/local/etc/touchpad-scroll-fix.conf
 * echo '/usr/local/lib/touchpad-scroll-fix.so' | sudo tee -a /etc/ld.so.preload
 */

#define _GNU_SOURCE

#include <dlfcn.h>
#include <stdio.h>
#include <stddef.h>
#include <locale.h>

#include <libinput.h>

double libinput_event_pointer_get_scroll_value(
    struct libinput_event_pointer *event,
    enum libinput_pointer_axis axis)
{
    static const double DEFAULT_SCROLL_VALUE_MULTIPLIER = 1.0;
    static const char  *DEFAULT_CONFIG_FILE_PATH        = "/usr/local/etc/touchpad-scroll-fix.conf";

    double scroll_value_multiplier = DEFAULT_SCROLL_VALUE_MULTIPLIER;
    const char *config_file_path   = DEFAULT_CONFIG_FILE_PATH;

    locale_t c_locale    = newlocale(LC_ALL_MASK, "C", NULL);
    locale_t prev_locale = uselocale(c_locale);

    FILE *config_file_stream = fopen(config_file_path, "r");

    if (config_file_stream != NULL) {
        fscanf(config_file_stream, "%lf", &scroll_value_multiplier);
        fclose(config_file_stream);
    }

    uselocale(prev_locale);
    freelocale(c_locale);

    double (*libinput_event_pointer_get_scroll_value_orig)(
        struct libinput_event_pointer *event,
        enum libinput_pointer_axis axis);

    libinput_event_pointer_get_scroll_value_orig =
        dlsym(RTLD_NEXT, "libinput_event_pointer_get_scroll_value");

    return libinput_event_pointer_get_scroll_value_orig(event, axis) * scroll_value_multiplier;
}
