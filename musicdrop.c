/*
 * musicdrop — drop MP3s into /Music, tap to rebuild the signed library.
 * LVGL surface (Montserrat fonts, hb_color_* panels/buttons) matching
 * notes.c / clock.c conventions.
 */

#include "hb_sdk.h"
#include "hb_prefs.h"
#include "lvgl/lvgl.h"
#include "ns.h"
#include "ns_lib.h"
#include <stdarg.h>
#include <string.h>

extern int md_format(char *out, unsigned cap, const char *fmt, ...);
extern int md_vformat(char *out, unsigned cap, const char *fmt, va_list ap);

enum { ST_IDLE, ST_SYNC, ST_DONE, ST_REBOOT };

static int s_state;
static uint32_t s_reboot_at;
static char s_status[160];
static char s_detail[200];
static int s_result;
static int s_tracks;
static int s_covers;
static uint32_t s_elapsed;
static int s_log_live;
static int s_phase;
static int s_pdone;
static int s_ptotal;

static lv_obj_t *s_label_status;
static lv_obj_t *s_label_pct;
static lv_obj_t *s_label_detail;
static lv_obj_t *s_bar;
static lv_obj_t *s_btn_sync;
static lv_obj_t *s_panel_done;

void ns_log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    md_vformat(s_detail, sizeof s_detail, fmt, ap);
    va_end(ap);
    if (s_log_live) {
        hb_fs_stream_write(s_detail, (uint32_t)strlen(s_detail));
        hb_fs_stream_write("\n", 1);
    }
}

static void on_progress(int phase, int i, int n)
{
    s_phase = phase;
    s_pdone = i;
    s_ptotal = n;
}

static void set_status(const char *s)
{
    strcpy(s_status, s);
    lv_label_set_text(s_label_status, s_status);
}

static void set_pct(int pct)
{
    if (s_ptotal > 0) {
        pct = s_pdone * 100 / s_ptotal;
    }
    lv_bar_set_value(s_bar, pct, LV_ANIM_OFF);
    char t[16];
    md_format(t, sizeof t, "%d %%", pct);
    lv_label_set_text(s_label_pct, t);
}

static void show_idle(void)
{
    s_state = ST_IDLE;
    lv_obj_add_flag(s_panel_done, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_btn_sync, LV_OBJ_FLAG_HIDDEN);
    set_status("Drop MP3s into /Music, then tap Sync.");
    lv_label_set_text(s_label_pct, "");
    lv_bar_set_value(s_bar, 0, LV_ANIM_OFF);
    lv_label_set_text(s_label_detail, "");
}

static void show_sync(void)
{
    s_state = ST_SYNC;
    lv_obj_clear_flag(s_panel_done, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_btn_sync, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_panel_done, LV_OBJ_FLAG_HIDDEN);
    set_status("Syncing music library...");
    lv_label_set_text(s_label_detail, "scanning");
    lv_bar_set_value(s_bar, 0, LV_ANIM_OFF);
    lv_label_set_text(s_label_pct, "0 %");
}

static void show_done(void)
{
    s_state = ST_DONE;
    lv_obj_add_flag(s_btn_sync, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_panel_done, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_size(s_panel_done, 216, 150);
    lv_obj_center(s_panel_done);
    lv_obj_set_style_bg_color(s_panel_done, lv_color_hex(hb_color_surface()), 0);
    lv_obj_set_style_radius(s_panel_done, 12, 0);
    lv_obj_set_style_pad_all(s_panel_done, 16, 0);
    lv_obj_set_style_border_width(s_panel_done, 0, 0);
    lv_obj_clear_flag(s_panel_done, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(s_panel_done);
    lv_obj_set_style_text_color(title, s_result >= 0 ? lv_color_hex(hb_color_success()) : lv_color_hex(hb_color_danger()), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_label_set_text(title, s_result >= 0 ? "Sync complete" : "Sync failed");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    char line[96];
    lv_obj_t *res = lv_label_create(s_panel_done);
    lv_obj_set_style_text_color(res, lv_color_hex(hb_color_text()), 0);
    lv_obj_set_style_text_font(res, &lv_font_montserrat_16, 0);
    if (s_result == -2) {
        lv_label_set_text(res, "Library already current.");
    } else if (s_result >= 0) {
        md_format(line, sizeof line, "%d tracks   %d covers", s_tracks, s_covers);
        lv_label_set_text(res, line);
    } else {
        lv_label_set_text(res, "No library was written.");
    }
    lv_obj_align(res, LV_ALIGN_TOP_MID, 0, 38);

    md_format(line, sizeof line, "time %u ms", s_elapsed);
    lv_obj_t *tm = lv_label_create(s_panel_done);
    lv_obj_set_style_text_color(tm, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(tm, &lv_font_montserrat_16, 0);
    lv_label_set_text(tm, line);
    lv_obj_align(tm, LV_ALIGN_TOP_MID, 0, 62);

    lv_obj_t *note = lv_label_create(s_panel_done);
    lv_obj_set_style_text_color(note, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(note, &lv_font_montserrat_14, 0);
    lv_label_set_text(note, s_result >= 0 ? "Restarting..." : "Tap to retry");
    lv_obj_align(note, LV_ALIGN_BOTTOM_MID, 0, -12);
}

static void show_reboot(void)
{
    s_state = ST_REBOOT;
    lv_obj_add_flag(s_panel_done, LV_OBJ_FLAG_HIDDEN);
    set_status("Restarting to reload library...");
}

static void on_sync_clicked(lv_event_t *e)
{
    (void)e;
    ns_lib_stats st;
    memset(&st, 0, sizeof st);
    hb_fs_mkdir("/Apps/Data/NanoSync");
    s_log_live = hb_fs_stream_open("/Apps/Data/NanoSync/sync.txt");
    show_sync();
    uint32_t t0 = hb_time_uptime_ms();
    s_result = ns_lib_sync("", &st, true);
    if (s_log_live) {
        hb_fs_stream_close();
        s_log_live = 0;
    }
    s_tracks = st.tracks;
    s_covers = st.covers;
    s_elapsed = hb_time_uptime_ms() - t0;
    if (s_result >= 0) {
        s_reboot_at = hb_time_uptime_ms() + 1600;
        show_reboot();
    } else {
        show_done();
    }
}

static void tick(void)
{
    if (s_state == ST_SYNC) {
        int pct = 0;
        if (s_ptotal > 0) pct = s_pdone * 100 / s_ptotal;
        set_pct(pct);
        const char *phase_txt = s_phase == 0 ? "scanning files" :
                                s_phase == 1 ? "reading tags" : "writing database";
        lv_label_set_text(s_label_detail, phase_txt);
    } else if (s_state == ST_REBOOT && hb_time_uptime_ms() >= s_reboot_at) {
        volatile uint32_t *bad = (volatile uint32_t *)0u;
        *bad = 1u;
    }
}

HB_APP_ENTRY(payload_entry)
{
    hb_trace_init();
    ns_progress_cb = on_progress;

    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(hb_color_bg()), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    lv_obj_t *hdr = lv_label_create(scr);
    lv_obj_set_style_text_color(hdr, lv_color_hex(hb_color_primary()), 0);
    lv_obj_set_style_text_font(hdr, &lv_font_montserrat_24, 0);
    lv_label_set_text(hdr, "MUSIC DROP");
    lv_obj_align(hdr, LV_ALIGN_TOP_LEFT, 12, 10);

    const char *lines[] = {
        "1. unplug → Disk Mode",
        "2. copy MP3s into /Music",
        "3. reboot, then open this app",
    };
    int yy = 52;
    for (int i = 0; i < 3; i++) {
        lv_obj_t *l = lv_label_create(scr);
        lv_obj_set_style_text_color(l, lv_color_hex(hb_color_text()), 0);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_16, 0);
        lv_label_set_text(l, lines[i]);
        lv_obj_align(l, LV_ALIGN_TOP_LEFT, 12, yy);
        yy += 24;
    }

    s_btn_sync = lv_button_create(scr);
    lv_obj_set_size(s_btn_sync, 170, 48);
    lv_obj_align(s_btn_sync, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(s_btn_sync, lv_color_hex(hb_color_primary()), 0);
    lv_obj_set_style_radius(s_btn_sync, 10, 0);
    lv_obj_add_event_cb(s_btn_sync, on_sync_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_t *bl = lv_label_create(s_btn_sync);
    lv_label_set_text(bl, "TAP TO SYNC");
    lv_obj_set_style_text_color(bl, lv_color_hex(hb_color_text()), 0);
    lv_obj_set_style_text_font(bl, &lv_font_montserrat_20, 0);
    lv_obj_center(bl);

    s_panel_done = lv_obj_create(scr);
    lv_obj_set_size(s_panel_done, 216, 150);
    lv_obj_center(s_panel_done);
    lv_obj_add_flag(s_panel_done, LV_OBJ_FLAG_HIDDEN);

    s_label_status = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_status, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(s_label_status, &lv_font_montserrat_14, 0);
    lv_label_set_text(s_label_status, "");
    lv_obj_align(s_label_status, LV_ALIGN_BOTTOM_MID, 0, -10);

    s_label_pct = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_pct, lv_color_hex(hb_color_text()), 0);
    lv_obj_set_style_text_font(s_label_pct, &lv_font_montserrat_20, 0);
    lv_label_set_text(s_label_pct, "");
    lv_obj_align(s_label_pct, LV_ALIGN_CENTER, 0, -40);

    s_bar = lv_bar_create(scr);
    lv_obj_set_size(s_bar, 180, 8);
    lv_obj_align(s_bar, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(s_bar, lv_color_hex(0x222531), 0);
    lv_obj_set_style_bg_color(s_bar, lv_color_hex(hb_color_primary()), LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_bar, 4, LV_PART_INDICATOR);
    lv_bar_set_range(s_bar, 0, 100);
    lv_bar_set_value(s_bar, 0, LV_ANIM_OFF);

    s_label_detail = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_detail, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(s_label_detail, &lv_font_montserrat_14, 0);
    lv_label_set_text(s_label_detail, "");
    lv_obj_align(s_label_detail, LV_ALIGN_CENTER, 0, 44);

    lv_obj_t *foot = lv_label_create(scr);
    lv_obj_set_style_text_color(foot, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(foot, &lv_font_montserrat_14, 0);
    lv_label_set_text(foot, "Home button = exit");
    lv_obj_align(foot, LV_ALIGN_BOTTOM_RIGHT, -8, -8);

    show_idle();
    hb_lv_set_frame_cb(tick);
}
