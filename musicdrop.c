/*
 * musicdrop — drop MP3s into /Music, tap to rebuild the signed library.
 * LVGL surface using NanoApps' Montserrat fonts and hb_color_* theme.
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

static lv_obj_t *s_idle_group;
static lv_obj_t *s_sync_group;
static lv_obj_t *s_done_group;
static lv_obj_t *s_label_status;
static lv_obj_t *s_label_pct;
static lv_obj_t *s_label_detail;
static lv_obj_t *s_bar;
static lv_obj_t *s_done_card;
static lv_obj_t *s_btn_retry;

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
    strncpy(s_status, s, sizeof s_status - 1);
    s_status[sizeof s_status - 1] = 0;
    lv_label_set_text(s_label_status, s_status);
}

static void set_view(lv_obj_t *view)
{
    lv_obj_add_flag(s_idle_group, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_sync_group, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_done_group, LV_OBJ_FLAG_HIDDEN);
    if (view) {
        lv_obj_clear_flag(view, LV_OBJ_FLAG_HIDDEN);
    }
}

static void show_idle(void)
{
    s_state = ST_IDLE;
    set_view(s_idle_group);
    set_status("Copy MP3s into /Music first.");
}

static void show_sync(void)
{
    s_state = ST_SYNC;
    set_view(s_sync_group);
    set_status("Syncing music library...");
    lv_label_set_text(s_label_detail, "scanning files");
    lv_bar_set_value(s_bar, 0, LV_ANIM_OFF);
    lv_label_set_text(s_label_pct, "0 %");
}

static void show_done(void)
{
    s_state = ST_DONE;
    set_view(s_done_group);
    set_status("Sync finished.");
    lv_obj_clean(s_done_card);

    lv_obj_t *title = lv_label_create(s_done_card);
    lv_obj_set_style_text_color(title,
        s_result >= 0 ? lv_color_hex(hb_color_success()) : lv_color_hex(hb_color_danger()), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_label_set_text(title, s_result >= 0 ? "Complete" : "Failed");
    lv_obj_set_pos(title, 12, 10);

    char line[96];
    lv_obj_t *res = lv_label_create(s_done_card);
    lv_obj_set_style_text_color(res, lv_color_hex(hb_color_text()), 0);
    lv_obj_set_style_text_font(res, &lv_font_montserrat_16, 0);
    lv_obj_set_width(res, 190);
    lv_label_set_long_mode(res, LV_LABEL_LONG_WRAP);
    if (s_result == -2) {
        lv_label_set_text(res, "Library already current.");
    } else if (s_result >= 0) {
        md_format(line, sizeof line, "%d tracks, %d covers", s_tracks, s_covers);
        lv_label_set_text(res, line);
    } else {
        lv_label_set_text(res, "No library was written.");
    }
    lv_obj_set_pos(res, 12, 46);

    md_format(line, sizeof line, "time %u ms", s_elapsed);
    lv_obj_t *tm = lv_label_create(s_done_card);
    lv_obj_set_style_text_color(tm, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(tm, &lv_font_montserrat_14, 0);
    lv_label_set_text(tm, line);
    lv_obj_set_pos(tm, 12, 84);

    lv_obj_t *note = lv_label_create(s_done_card);
    lv_obj_set_style_text_color(note, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(note, &lv_font_montserrat_14, 0);
    lv_obj_set_width(note, 190);
    lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
    lv_label_set_text(note, s_result >= 0 ? "Restarting now." : "See sync.txt for details.");
    lv_obj_set_pos(note, 12, 112);

    if (s_result < 0) {
        lv_obj_clear_flag(s_btn_retry, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_btn_retry, LV_OBJ_FLAG_HIDDEN);
    }
}

static void show_reboot(void)
{
    s_state = ST_REBOOT;
    set_view(s_done_group);
    set_status("Restarting to reload library...");
    lv_obj_clean(s_done_card);

    lv_obj_t *title = lv_label_create(s_done_card);
    lv_obj_set_style_text_color(title, lv_color_hex(hb_color_primary()), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_label_set_text(title, "Restarting");
    lv_obj_set_pos(title, 12, 44);

    lv_obj_t *note = lv_label_create(s_done_card);
    lv_obj_set_style_text_color(note, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(note, &lv_font_montserrat_16, 0);
    lv_label_set_text(note, "Do not unplug.");
    lv_obj_set_pos(note, 12, 84);
    lv_obj_add_flag(s_btn_retry, LV_OBJ_FLAG_HIDDEN);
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

static void on_retry_clicked(lv_event_t *e)
{
    (void)e;
    on_sync_clicked(NULL);
}

static void tick(void)
{
    if (s_state == ST_SYNC) {
        int pct = s_ptotal > 0 ? s_pdone * 100 / s_ptotal : 0;
        lv_bar_set_value(s_bar, pct, LV_ANIM_OFF);
        char t[16];
        md_format(t, sizeof t, "%d %%", pct);
        lv_label_set_text(s_label_pct, t);
        const char *phase_txt = s_phase == 0 ? "scanning files" :
                                s_phase == 1 ? "reading tags" : "writing database";
        lv_label_set_text(s_label_detail, phase_txt);
    } else if (s_state == ST_REBOOT && hb_time_uptime_ms() >= s_reboot_at) {
        volatile uint32_t *bad = (volatile uint32_t *)0u;
        *bad = 1u;
    }
}

static lv_obj_t *make_group(lv_obj_t *scr, int y, int h)
{
    lv_obj_t *g = lv_obj_create(scr);
    lv_obj_set_size(g, 240, h);
    lv_obj_set_pos(g, 0, y);
    lv_obj_set_style_bg_opa(g, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(g, 0, 0);
    lv_obj_set_style_pad_all(g, 0, 0);
    lv_obj_clear_flag(g, LV_OBJ_FLAG_SCROLLABLE);
    return g;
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
    lv_obj_set_pos(hdr, 12, 8);

    s_label_status = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_status, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(s_label_status, &lv_font_montserrat_14, 0);
    lv_obj_set_width(s_label_status, 216);
    lv_label_set_long_mode(s_label_status, LV_LABEL_LONG_DOT);
    lv_label_set_text(s_label_status, "");
    lv_obj_set_pos(s_label_status, 12, 42);

    s_idle_group = make_group(scr, 72, 320);
    s_sync_group = make_group(scr, 72, 320);
    s_done_group = make_group(scr, 72, 320);

    const char *lines[] = {
        "1. Unplug, enter Disk Mode",
        "2. Copy MP3s into /Music",
        "3. Reboot, open this app",
    };
    for (int i = 0; i < 3; i++) {
        lv_obj_t *l = lv_label_create(s_idle_group);
        lv_obj_set_style_text_color(l, lv_color_hex(hb_color_text()), 0);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
        lv_label_set_text(l, lines[i]);
        lv_obj_set_pos(l, 12, 12 + i * 26);
    }

    lv_obj_t *btn = lv_button_create(s_idle_group);
    lv_obj_set_size(btn, 170, 48);
    lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, 124);
    lv_obj_set_style_bg_color(btn, lv_color_hex(hb_color_primary()), 0);
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_add_event_cb(btn, on_sync_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_t *bl = lv_label_create(btn);
    lv_label_set_text(bl, "TAP TO SYNC");
    lv_obj_set_style_text_color(bl, lv_color_hex(hb_color_text()), 0);
    lv_obj_set_style_text_font(bl, &lv_font_montserrat_20, 0);
    lv_obj_center(bl);

    lv_obj_t *tip = lv_label_create(s_idle_group);
    lv_obj_set_style_text_color(tip, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(tip, &lv_font_montserrat_14, 0);
    lv_obj_set_width(tip, 216);
    lv_label_set_long_mode(tip, LV_LABEL_LONG_WRAP);
    lv_label_set_text(tip, "Sync rebuilds the signed library on the iPod.");
    lv_obj_set_pos(tip, 12, 216);

    s_label_pct = lv_label_create(s_sync_group);
    lv_obj_set_style_text_color(s_label_pct, lv_color_hex(hb_color_text()), 0);
    lv_obj_set_style_text_font(s_label_pct, &lv_font_montserrat_36, 0);
    lv_label_set_text(s_label_pct, "0 %");
    lv_obj_align(s_label_pct, LV_ALIGN_TOP_MID, 0, 60);

    s_bar = lv_bar_create(s_sync_group);
    lv_obj_set_size(s_bar, 180, 10);
    lv_obj_align(s_bar, LV_ALIGN_TOP_MID, 0, 128);
    lv_obj_set_style_bg_color(s_bar, lv_color_hex(0x222531), 0);
    lv_obj_set_style_bg_color(s_bar, lv_color_hex(hb_color_primary()), LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_bar, 5, LV_PART_INDICATOR);
    lv_bar_set_range(s_bar, 0, 100);
    lv_bar_set_value(s_bar, 0, LV_ANIM_OFF);

    s_label_detail = lv_label_create(s_sync_group);
    lv_obj_set_style_text_color(s_label_detail, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(s_label_detail, &lv_font_montserrat_16, 0);
    lv_label_set_text(s_label_detail, "scanning files");
    lv_obj_align(s_label_detail, LV_ALIGN_TOP_MID, 0, 152);

    s_done_card = lv_obj_create(s_done_group);
    lv_obj_set_size(s_done_card, 216, 160);
    lv_obj_align(s_done_card, LV_ALIGN_TOP_MID, 0, 16);
    lv_obj_set_style_bg_color(s_done_card, lv_color_hex(hb_color_surface()), 0);
    lv_obj_set_style_radius(s_done_card, 12, 0);
    lv_obj_set_style_pad_all(s_done_card, 0, 0);
    lv_obj_set_style_border_width(s_done_card, 0, 0);
    lv_obj_clear_flag(s_done_card, LV_OBJ_FLAG_SCROLLABLE);

    s_btn_retry = lv_button_create(s_done_group);
    lv_obj_set_size(s_btn_retry, 170, 48);
    lv_obj_align(s_btn_retry, LV_ALIGN_TOP_MID, 0, 200);
    lv_obj_set_style_bg_color(s_btn_retry, lv_color_hex(hb_color_primary()), 0);
    lv_obj_set_style_radius(s_btn_retry, 10, 0);
    lv_obj_add_event_cb(s_btn_retry, on_retry_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_t *rl = lv_label_create(s_btn_retry);
    lv_label_set_text(rl, "TAP TO RETRY");
    lv_obj_set_style_text_color(rl, lv_color_hex(hb_color_text()), 0);
    lv_obj_set_style_text_font(rl, &lv_font_montserrat_20, 0);
    lv_obj_center(rl);
    lv_obj_add_flag(s_btn_retry, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *foot = lv_label_create(scr);
    lv_obj_set_style_text_color(foot, lv_color_hex(hb_color_text_dim()), 0);
    lv_obj_set_style_text_font(foot, &lv_font_montserrat_14, 0);
    lv_label_set_text(foot, "Home = exit");
    lv_obj_align(foot, LV_ALIGN_BOTTOM_RIGHT, -8, -8);

    show_idle();
    hb_lv_set_frame_cb(tick);
}
