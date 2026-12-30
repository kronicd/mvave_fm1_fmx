/* SPDX-License-Identifier: MPL-2.0 */
/* The FMX test firmware (app.h): a list of tests, each run from the FM-1's side through firmware/common/fmx_client.c,
 * with what came back shown under the list. The encoder (SELECT) or OCT- / OCT+ moves; PLAY runs the test. The
 * buttons also come as USB MIDI notes: 60 PLAY, 62 down, 64 up (amidi -p hw:N,0,0 -S '90 3C 7F').
 *
 *   ID        the knock and FMX_OP_ID: the magic, the protocol and firmware versions, the caps, the state
 *   LED       FMX_OP_LED: off, on, blink, one step per PLAY (look at the board's LED)
 *   MIC       the mic on or off; while on, a level meter (peak, over ~0.1 s), the samples read and any lost
 *   DISPLAY   the panel to the RP2354, a blue and a red bar drawn by it, a line of the FM-1's own text passed through
 *             it, two seconds to look, then the panel back
 *   FM-1 CARD the card on the FM-1's side, as on an m-card (fm1-base's own SD driver): started, FMXTEST.BIN (64 KiB of
 *             a pattern) written and read back
 *   HAND-OVER the card to the RP2354 and back: unmount, FMX_OP_CARD 1, its FatFs up, the root listed, FMXTEST.BIN loaded
 *             into PSRAM and checked, 128 bytes of it changed by MEM_WRITE and read back, saved as FMXSAVE.BIN, 2 s of
 *             the mic recorded to FMXREC.WAV; FMX_OP_CARD 0, the hand-back waited for, the card mounted again, and
 *             FMXSAVE.BIN and FMXREC.WAV checked from the FM-1's side. Runs FM-1 CARD's write first
 *   LEASE     no op for 1.5 s: the addon must forget the knock (FMX_OP_ID unanswered), then a knock again
 *
 * The lease is kept by app_loop (a keepalive every FMX_KEEPALIVE_MS - 50 when nothing else was sent). Everything here
 * runs in the main loop: these are LCD transfers and card sessions. Part of the unity build (device/unity.c), after
 * the platform: lcd.c, gfx.c and sd.c are in scope. */

#include "fmx_client.c"

/* ---- the hooks: fm1-base's LCD driver and felucca-bsp's SPI1 helpers (firmware/common/examples/mic_example.c) --- */

#define FMX_SPI_BAUD 5u                 /* SPI1's divider for the reads: lsb / (b + 1) = 10 MHz (FMX_READ_HZ_MAX) */
#define FMX_WRITE_BAUD 5u               /* the same for the knock and the ops: 10 MHz (FMX_WRITE_HZ_MAX) */

static uint32_t fmx_last_op;            /* plat_ms of the last byte to the addon: app_loop's keepalive */
static uint32_t fmx_hold;               /* 1: app_loop sends no keepalive (the LEASE test) */

#ifndef PLAT_HOST
static uint32_t panel_baud;             /* the panel's own clock (lcd_baud_run at app_ui_init) */
static uint32_t cur_baud;               /* what slow() last set: the read puts it back */

static void h_cmd(void *c, uint8_t b)
{
    (void)c;
    lcd_cmd(b);
    fmx_last_op = plat_ms();
}
static void h_data(void *c, const uint8_t *p, unsigned n)
{
    static uint8_t buf[FMX_ARGS_MAX] __attribute__((aligned(4)));   /* lcd_data's DMA: RAM, 4-byte aligned */
    (void)c;
    if (n > sizeof buf)
        n = sizeof buf;
    memcpy(buf, p, n);
    lcd_data(buf, n);
    lcd_sync();
}
static void h_read(void *c, uint8_t *p, unsigned n)
{
    (void)c;
    lcd_sync();                         /* the panel's DMA done, CS high */
    fm1_sd_baud(FMX_SPI_BAUD);          /* before fm1_sd_open: its NOP goes out at this clock (issue #2) */
    fm1_sd_open(FMX_SPI_BAUD);          /* CS low, the NOP, PC8 an input */
    for (unsigned i = 0; i < n; i++)
        p[i] = fm1_sd_xfer(0xFFu);
    fm1_sd_close(cur_baud);             /* PC8 the panel's D/C again, CS high, the clock as slow() left it (issue #6) */
}
static void h_delay(void *c, unsigned us)
{
    uint32_t t0 = plat_ticks24(), last = t0;
    (void)c;
    while (plat_ticks24() - t0 < us * PLAT_TICKS_PER_US)
        if (plat_ticks24() - last > 100000u * PLAT_TICKS_PER_US) {   /* a long wait: the watchdog fed every 100 ms */
            last = plat_ticks24();
            fm1_wdt_feed();
        }
}
static void h_slow(void *c, bool on)
{
    (void)c;
    lcd_sync();                         /* the transfer before is done, CS high */
    cur_baud = on ? FMX_WRITE_BAUD : panel_baud;
    fm1_sd_baud(cur_baud);
}
static void fmx_hooks_init(void) { panel_baud = cur_baud = lcd_baud_run; }
#else
/* the host simulator: no addon (every read is the line's pull-up), so each test says so */
static void h_cmd(void *c, uint8_t b) { (void)c; (void)b; fmx_last_op = plat_ms(); }
static void h_data(void *c, const uint8_t *p, unsigned n) { (void)c; (void)p; (void)n; }
static void h_read(void *c, uint8_t *p, unsigned n) { (void)c; memset(p, 0xFF, n); }
static void h_delay(void *c, unsigned us) { (void)c; (void)us; }
static void h_slow(void *c, bool on) { (void)c; (void)on; }
static void fmx_hooks_init(void) {}
#endif

static const fmx_io_t io = {h_cmd, h_data, h_read, h_delay, h_slow, 0};

/* ---- the tests' state and results ---------------------------------------------------------------------------- */

enum { T_ID, T_LED, T_MIC, T_DISPLAY, T_CARD, T_HANDOVER, T_LEASE, NT };
static const char *const T_NAME[NT] = {"ID", "LED", "MIC", "DISPLAY", "FM-1 CARD", "HAND-OVER", "LEASE"};
enum { R_NONE, R_OK, R_FAIL, R_INFO };

static struct {
    uint32_t btn;
    int sel;
    uint8_t redraw;
    uint8_t knocked;                    /* the addon answered the last knock (app_loop keeps the lease) */
    uint8_t res[NT];                    /* R_* */
    char det[NT][3][40];                /* what came back, three lines */
    unsigned led;
    uint8_t mic;                        /* the live meter is on */
    uint32_t mic_reads, mic_samples, mic_lost, mic_next, mic_overruns;
    int32_t mic_peak, mic_win_peak;
    uint32_t mic_win, mic_last_draw;
    int ran;                            /* tests run (the host's check) */
    char msg[2][24];
    uint32_t msg_until;
} ui;

#define TEST_FILE "FMXTEST.BIN"
#define SAVE_FILE "FMXSAVE.BIN"
#define REC_FILE "FMXREC.WAV"
#define TEST_SIZE 65536u
#define REC_MS 2000u
#define WR_OFF 1024u                    /* where the MEM_WRITE test changes the loaded file */

static uint8_t buf[4096] __attribute__((aligned(4))) PLAT_POOL;
static fmx_audio_t audio;

static uint8_t pat(uint32_t i) { return (uint8_t)(i * 7u + (i >> 8) * 13u + (i >> 16)); }
static uint8_t wpat(uint32_t i) { return (uint8_t)(0xA5u ^ (i * 3u)); }

/* ---- text ---------------------------------------------------------------------------------------------------- */

static void copy(char *d, const char *s, uint32_t max)
{
    uint32_t i;
    for (i = 0; i + 1u < max && s && s[i]; i++)
        d[i] = s[i];
    d[i] = 0;
}
static char *put(char *d, const char *s)
{
    while (*s)
        *d++ = *s++;
    *d = 0;
    return d;
}
static char *put_int(char *d, int32_t v)
{
    char t[12];
    int k = 0;
    uint32_t u = v < 0 ? (uint32_t)-v : (uint32_t)v;
    if (v < 0)
        *d++ = '-';
    do {
        t[k++] = (char)('0' + u % 10u);
        u /= 10u;
    } while (u);
    while (k)
        *d++ = t[--k];
    *d = 0;
    return d;
}
static char *put_hex(char *d, uint32_t v, int digits)
{
    static const char H[] = "0123456789ABCDEF";
    while (digits--)
        *d++ = H[v >> (4 * digits) & 15u];
    *d = 0;
    return d;
}

static const char *err_name(int e)
{
    static const char *const N[] = {"OK", "BUSY", "NOT OURS", "USB", "NO CARD", "NO FS", "NO PSRAM", "NO MEM",
                                    "NOT FOUND", "IO", "RANGE", "ARG", "FORMAT", "ABORTED", "UNSUPPORTED", "NO JOB"};
    if (e >= 0 && e < (int)(sizeof N / sizeof N[0]))
        return N[e];
    if (e == FMX_E_NO_ANSWER)
        return "NO ANSWER";
    if (e == FMX_E_TIMEOUT)
        return "TIMEOUT";
    return "?";
}

static void det(int t, int line, const char *s) { copy(ui.det[t][line], s, sizeof ui.det[t][line]); }
static void result(int t, int r)
{
    ui.res[t] = (uint8_t)r;
    ui.ran++;
    ui.redraw = 1;
}
static void clear(int t)
{
    ui.res[t] = R_NONE;
    for (int i = 0; i < 3; i++)
        ui.det[t][i][0] = 0;
}

void app_say(const char *a, const char *b)
{
    copy(ui.msg[0], a, sizeof ui.msg[0]);
    copy(ui.msg[1], b, sizeof ui.msg[1]);
    ui.msg_until = plat_ms() + 1500u;
    ui.redraw = 1;
}

/* a step failed: its name and the error on line 2, the test failed */
static int fail(int t, const char *step, int e)
{
    char s[40];
    put(put(put(s, step), ": "), err_name(e));
    det(t, 2, s);
    result(t, R_FAIL);
    return -1;
}

/* the addon there and knocked: 0, or the test failed */
static int need_addon(int t)
{
    fmx_id_t id;
    if (ui.knocked && fmx_id(&io, &id))
        return 0;
    ui.knocked = (uint8_t)fmx_open(&io, &id);
    if (!ui.knocked) {
        det(t, 0, "no addon answered the knock");
        det(t, 1, "(an m-card, or the RP2354 not running)");
        result(t, R_FAIL);
        return -1;
    }
    return 0;
}

/* ---- the tests ----------------------------------------------------------------------------------------------- */

static void test_id(void)
{
    fmx_id_t id;
    char s[40], *q;
    clear(T_ID);
    ui.knocked = (uint8_t)fmx_open(&io, &id);
    if (!ui.knocked) {
        det(T_ID, 0, "no answer: an m-card, or no RP2354");
        result(T_ID, R_FAIL);
        return;
    }
    q = put(s, "magic ");
    q = put_hex(q, id.magic, 8);
    q = put(q, " proto ");
    put_int(q, id.proto);
    det(T_ID, 0, s);
    q = put(s, "fw ");
    q = put_int(q, id.fw_major);
    q = put(q, ".");
    q = put_int(q, id.fw_minor);
    q = put(q, "  caps");
    q = put(q, id.caps & FMX_CAP_MIC ? " MIC" : "");
    q = put(q, id.caps & FMX_CAP_DISPLAY ? " DISP" : "");
    put(q, id.caps & FMX_CAP_CARD ? " CARD" : "");
    det(T_ID, 1, s);
    q = put(s, "mic ");
    q = put_int(q, (int32_t)(id.mic_rate_mhz / 1000u));
    q = put(q, " Hz  state ");
    q = put_hex(q, id.state, 2);
    put(q, id.state & FMX_ST_CARD_IN ? " card in" : " no card");
    det(T_ID, 2, s);
    result(T_ID, id.magic == FMX_MAGIC && id.proto == FMX_PROTO_VERSION ? R_OK : R_FAIL);
}

static void test_led(void)
{
    static const char *const M[3] = {"off", "on", "blink"};
    char s[40];
    clear(T_LED);
    if (need_addon(T_LED))
        return;
    ui.led = (ui.led + 1u) % 3u;
    fmx_led(&io, ui.led);
    put(put(s, "LED "), M[ui.led]);
    det(T_LED, 0, s);
    det(T_LED, 1, "PLAY again: the next mode");
    result(T_LED, R_INFO);
}

static void test_mic(void)
{
    clear(T_MIC);
    if (ui.mic) {
        fmx_mic_stop(&io);
        ui.mic = 0;
        det(T_MIC, 0, "stopped");
        result(T_MIC, ui.mic_samples && !ui.mic_lost ? R_OK : ui.mic_samples ? R_INFO : R_FAIL);
        return;
    }
    if (need_addon(T_MIC))
        return;
    fmx_mic_start(&io, 2);              /* gain 2: a left shift of 2 before the 24 -> 16 bit cut */
    ui.mic = 1;
    ui.mic_reads = ui.mic_samples = ui.mic_lost = ui.mic_overruns = 0;
    ui.mic_next = 0;
    ui.mic_peak = ui.mic_win_peak = 0;
    ui.mic_win = 0;
    det(T_MIC, 0, "running: talk, tap the case");
    det(T_MIC, 1, "PLAY again stops it");
    result(T_MIC, R_INFO);
}

static void mic_pump(void)              /* app_loop: up to 3 reads a pass */
{
    for (int k = 0; k < 3; k++) {
        int n = fmx_read_audio(&io, &audio, FMX_AUDIO_MAX);
        if (n < 0) {
            ui.mic = 0;
            ui.knocked = 0;
            det(T_MIC, 0, "the read failed: lease lost?");
            result(T_MIC, R_FAIL);
            return;
        }
        if (!(audio.h.flags & FMX_AUDIO_RUNNING)) {
            ui.mic = 0;
            det(T_MIC, 0, "the addon says the mic stopped");
            result(T_MIC, R_FAIL);
            return;
        }
        if (n == 0)
            return;
        ui.mic_reads++;
        if (audio.h.flags & FMX_AUDIO_OVERRUN)
            ui.mic_overruns++;
        if (ui.mic_samples && audio.h.seq - ui.mic_next < 0x80000000u)
            ui.mic_lost += audio.h.seq - ui.mic_next;
        ui.mic_next = audio.h.seq + (uint32_t)n;
        ui.mic_samples += (uint32_t)n;
        for (int i = 0; i < n; i++) {
            int32_t v = audio.samples[i] < 0 ? -(int32_t)audio.samples[i] : audio.samples[i];
            if (v > ui.mic_win_peak)
                ui.mic_win_peak = v;
        }
        ui.mic_win += (uint32_t)n;
        if (ui.mic_win >= 4410u) {      /* ~0.1 s */
            ui.mic_peak = ui.mic_win_peak;
            ui.mic_win_peak = 0;
            ui.mic_win = 0;
        }
        if (n < (int)FMX_AUDIO_MAX)
            return;
    }
}

static void line(int32_t y, const char *t, uint16_t c, const char *right, uint16_t rc);

static void test_display(void)
{
    uint32_t keep = 0;
    int ok = 0;
    clear(T_DISPLAY);
    if (need_addon(T_DISPLAY))
        return;
#ifndef PLAT_HOST
    keep = lcd_baud_run;
    lcd_baud_run = FMX_WRITE_BAUD;      /* while the RP2354 has the panel, every LCD write slow: sd.c's sessions end
                                         * with lcd_baud_run too */
#endif
    fmx_display(&io, true);
    if (!fmx_display_wait(&io, true, 50)) {
        fail(T_DISPLAY, "take", FMX_E_TIMEOUT);
        goto back;
    }
    fmx_fill(&io, 0, 0, 239, 39, 0x001F);   /* blue, by the RP2354 */
    if (!fmx_display_wait(&io, true, 50)) {
        fail(T_DISPLAY, "fill 1", FMX_E_TIMEOUT);
        goto back;
    }
    fmx_fill(&io, 0, 40, 239, 79, 0xF800);  /* red under it */
    if (!fmx_display_wait(&io, true, 50)) {
        fail(T_DISPLAY, "fill 2", FMX_E_TIMEOUT);
        goto back;
    }
    line(88, "FM-1 text, passed through the RP2354", C_WHITE, 0, 0);
    for (int i = 0; i < 10; i++) {      /* 2 s to look */
        fmx_keepalive(&io);
        h_delay(0, 200000u);
    }
    det(T_DISPLAY, 0, "blue + red bars: the RP2354's fills");
    det(T_DISPLAY, 1, "white text under: the FM-1's, passed on");
    ok = 1;
back:
    fmx_display(&io, false);
    if (!fmx_display_wait(&io, false, 100)) {
        det(T_DISPLAY, 2, "hand-back not confirmed (clock stays slow)");
        result(T_DISPLAY, R_FAIL);
    } else {
#ifndef PLAT_HOST
        lcd_baud_run = keep;            /* (only once it's confirmed back: until then slow is the safe clock) */
#endif
        if (ok) {
            det(T_DISPLAY, 2, "panel back: did it look right?");
            result(T_DISPLAY, R_INFO);
        }
    }
    (void)keep;
    lcd_fill(0, 0, 240, 240, C_BLACK);
}

/* the FM-1's own card driver failed: its words on line 2 */
static int fail_sd(int t, const char *step, int e)
{
    char s[40];
    put(put(put(s, step), ": "), plat_sd_what(e));
    det(t, 2, s);
    result(t, R_FAIL);
    return -1;
}

/* FM-1 CARD's write and check, on the FM-1's side. 0, or the test t failed */
static int fm1_write_test(int t)
{
    FIL f;
    UINT n;
    int e = plat_sd_start();
    if (e)
        return fail_sd(t, "FM-1 card", e);
    if (f_open(&f, TEST_FILE, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
        return fail(t, "FM-1 open " TEST_FILE, FMX_E_IO);
    for (uint32_t at = 0; at < TEST_SIZE; at += sizeof buf) {
        for (uint32_t i = 0; i < sizeof buf; i++)
            buf[i] = pat(at + i);
        if (f_write(&f, buf, sizeof buf, &n) != FR_OK || n != sizeof buf) {
            f_close(&f);
            return fail(t, "FM-1 write", FMX_E_IO);
        }
    }
    if (f_close(&f) != FR_OK || f_open(&f, TEST_FILE, FA_READ) != FR_OK)
        return fail(t, "FM-1 close", FMX_E_IO);
    for (uint32_t at = 0; at < TEST_SIZE; at += sizeof buf) {
        if (f_read(&f, buf, sizeof buf, &n) != FR_OK || n != sizeof buf) {
            f_close(&f);
            return fail(t, "FM-1 read", FMX_E_IO);
        }
        for (uint32_t i = 0; i < sizeof buf; i++)
            if (buf[i] != pat(at + i)) {
                f_close(&f);
                return fail(t, "FM-1 read back", FMX_E_IO);
            }
    }
    f_close(&f);
    return 0;
}

static void test_card(void)
{
    plat_sd_info_t in;
    char s[40], *q;
    clear(T_CARD);
    if (fm1_write_test(T_CARD))
        return;
    plat_sd_info(&in);
    q = put(s, "card ");
    q = put_int(q, (int32_t)(in.sectors / 2048u));
    q = put(q, in.hc ? " MB SDHC  " : " MB SDSC  ");
    q = put_int(q, (int32_t)(in.khz / 1000u));
    put(q, " MHz");
    det(T_CARD, 0, s);
    q = put(s, "CRC ");
    q = put_int(q, (int32_t)in.crc_errors);
    q = put(q, " retries ");
    q = put_int(q, (int32_t)in.retries);
    q = put(q, " timeouts ");
    put_int(q, (int32_t)in.timeouts);
    det(T_CARD, 1, s);
    det(T_CARD, 2, TEST_FILE " 64 KiB written, read back");
    result(T_CARD, R_OK);
}

/* the card back to the FM-1 and mounted again: 0, or the test failed (FMX_ST_CARD still set: the card left alone) */
static int hand_back(int t)
{
    fmx_card(&io, false);
    if (!fmx_card_wait(&io, 1000))
        return fail(t, "hand-back", FMX_E_TIMEOUT);
    int e = plat_sd_start();
    if (e)
        return fail_sd(t, "FM-1 remount", e);
    return 0;
}

static void test_handover(void)
{
    char s[40], *q;
    int e;
    uint32_t handle = 0, size = 0, samples = 0, lost = 0;
    unsigned entries = 0;
    clear(T_HANDOVER);
    if (need_addon(T_HANDOVER))
        return;
    if (ui.mic) {                       /* the recording takes the mic */
        fmx_mic_stop(&io);
        ui.mic = 0;
    }
    if (fm1_write_test(T_HANDOVER))
        return;
    e = fmx_psram_reset(&io);
    if (e)
        { fail(T_HANDOVER, "PSRAM reset", e); return; }

    /* the FM-1 lets go, the RP2354 takes the card and mounts it */
    plat_sd_stop();
    fmx_card(&io, true);
    e = fmx_fs_card_wait(&io, 3000);
    if (e) {
        fail(T_HANDOVER, "RP2354 mount", e);
        hand_back(T_HANDOVER);
        return;
    }
    e = fmx_fs_list(&io, "/", &entries, 2000);
    if (e)
        { fail(T_HANDOVER, "LIST", e); goto back; }
    e = fmx_fs_load(&io, TEST_FILE, 1u << 20, &handle, &size, 5000);
    if (e)
        { fail(T_HANDOVER, "LOAD", e); goto back; }
    if (size != TEST_SIZE)
        { fail(T_HANDOVER, "LOAD size", FMX_E_RANGE); goto back; }
    for (uint32_t at = 0; at < TEST_SIZE; at += 16384u) {   /* 256 bytes every 16 KiB */
        e = fmx_mem_read(&io, handle + at, buf, 256u);
        if (e)
            { fail(T_HANDOVER, "MEM_READ", e); goto back; }
        for (uint32_t i = 0; i < 256u; i++)
            if (buf[i] != pat(at + i))
                { fail(T_HANDOVER, "PSRAM data", FMX_E_IO); goto back; }
    }
    for (uint32_t i = 0; i < 128u; i++)
        buf[i] = wpat(i);
    e = fmx_mem_write(&io, handle + WR_OFF, buf, 128u);
    if (e)
        { fail(T_HANDOVER, "MEM_WRITE", e); goto back; }
    e = fmx_mem_read(&io, handle + WR_OFF, buf, 128u);
    if (e)
        { fail(T_HANDOVER, "MEM_READ 2", e); goto back; }
    for (uint32_t i = 0; i < 128u; i++)
        if (buf[i] != wpat(i))
            { fail(T_HANDOVER, "MEM_WRITE data", FMX_E_IO); goto back; }
    e = fmx_fs_save(&io, SAVE_FILE, handle, size, 5000);
    if (e)
        { fail(T_HANDOVER, "SAVE", e); goto back; }
    e = fmx_rec_start(&io, REC_FILE, 2, 0);
    if (e)
        { fail(T_HANDOVER, "REC start", e); goto back; }
    for (uint32_t ms = 0; ms < REC_MS; ms += 100u) {
        fmx_keepalive(&io);
        h_delay(0, 100000u);
    }
    e = fmx_rec_stop(&io, &samples, &lost, 3000);
    if (e && e != FMX_E_ABORTED)
        { fail(T_HANDOVER, "REC stop", e); goto back; }

back:
    if (hand_back(T_HANDOVER) || ui.res[T_HANDOVER] == R_FAIL)
        return;

    /* from the FM-1's side: what the RP2354 wrote */
    {
        FIL f;
        FILINFO fi;
        UINT n;
        if (f_open(&f, SAVE_FILE, FA_READ) != FR_OK)
            { fail(T_HANDOVER, "FM-1 open " SAVE_FILE, FMX_E_NOT_FOUND); return; }
        if (f_size(&f) != TEST_SIZE || f_read(&f, buf, 2048u, &n) != FR_OK || n != 2048u) {
            f_close(&f);
            fail(T_HANDOVER, "FM-1 read " SAVE_FILE, FMX_E_IO);
            return;
        }
        f_close(&f);
        for (uint32_t i = 0; i < 2048u; i++)
            if (buf[i] != (i >= WR_OFF && i < WR_OFF + 128u ? wpat(i - WR_OFF) : pat(i)))
                { fail(T_HANDOVER, SAVE_FILE " data", FMX_E_IO); return; }
        if (f_stat(REC_FILE, &fi) != FR_OK)
            { fail(T_HANDOVER, "FM-1 stat " REC_FILE, FMX_E_NOT_FOUND); return; }
        if (fi.fsize != 44u + 2u * samples)
            { fail(T_HANDOVER, REC_FILE " size", FMX_E_RANGE); return; }
    }
    /* the PSRAM kept the file through the hand-back */
    e = fmx_mem_read(&io, handle, buf, 256u);
    if (e)
        { fail(T_HANDOVER, "MEM_READ after", e); return; }
    for (uint32_t i = 0; i < 256u; i++)
        if (buf[i] != pat(i))
            { fail(T_HANDOVER, "PSRAM after", FMX_E_IO); return; }

    q = put(s, "list ");
    q = put_int(q, (int32_t)entries);
    put(q, " entries, load/save/write OK");
    det(T_HANDOVER, 0, s);
    q = put(s, "rec ");
    q = put_int(q, (int32_t)samples);
    q = put(q, " samples, ");
    q = put_int(q, (int32_t)lost);
    put(q, " lost");
    det(T_HANDOVER, 1, s);
    det(T_HANDOVER, 2, "card back, files checked on the FM-1");
    result(T_HANDOVER, samples > REC_MS * 40u && !lost ? R_OK : R_INFO);
}

static void test_lease(void)
{
    fmx_id_t id;
    clear(T_LEASE);
    if (need_addon(T_LEASE))
        return;
    if (ui.mic) {
        fmx_mic_stop(&io);
        ui.mic = 0;
    }
    fmx_hold = 1;                       /* app_loop's keepalive off */
    h_delay(0, (FMX_LEASE_MS + 500u) * 1000u);
    fmx_hold = 0;
    if (fmx_id(&io, &id)) {
        det(T_LEASE, 0, "still answering after 1.5 s quiet");
        result(T_LEASE, R_FAIL);
        return;
    }
    det(T_LEASE, 0, "forgot the knock after 1.5 s quiet");
    ui.knocked = (uint8_t)fmx_open(&io, &id);
    det(T_LEASE, 1, ui.knocked ? "knocked again: OK" : "a new knock not answered");
    result(T_LEASE, ui.knocked ? R_OK : R_FAIL);
}

static void (*const T_RUN[NT])(void) = {test_id, test_led, test_mic, test_display, test_card, test_handover, test_lease};

/* ---- the platform's calls ------------------------------------------------------------------------------------ */

void app_init(void) {}
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    (void)master_q12;
    for (uint32_t i = 0; i < 2u * n; i++)
        lr[i] = 0;
}
void app_panic(void) {}

void app_loop(void)
{
    if (!ui.knocked || fmx_hold)
        return;
    if (ui.mic)
        mic_pump();                     /* each read renews the lease */
    else if (plat_ms() - fmx_last_op > FMX_KEEPALIVE_MS - 50u)
        fmx_keepalive(&io);
}

static uint32_t midi_buttons(void)      /* 60 PLAY, 62 down, 64 up */
{
    static const uint8_t NOTE[3] = {60, 62, 64}, BTN[3] = {B_PLAY, B_OCTUP, B_OCTDN};
    uint32_t pkt, down = 0;
    int port;
    while (plat_midi_in(&pkt, &port))
        if ((pkt >> 8 & 0xF0u) == 0x90u && (pkt >> 24 & 0x7Fu))
            for (int i = 0; i < 3; i++)
                if ((pkt >> 16 & 0x7Fu) == NOTE[i])
                    down |= 1u << BTN[i];
    return down;
}

static void input(void)
{
    uint32_t btn = plat_buttons(), down = (btn & ~ui.btn) | midi_buttons();
    int32_t d = plat_enc(EN_SELECT);
    ui.btn = btn;
    if (down >> B_OCTUP & 1u)
        d++;
    if (down >> B_OCTDN & 1u)
        d--;
    if (d) {
        ui.sel = (int)(((ui.sel + d) % NT + NT) % NT);
        ui.redraw = 1;
    }
    if (down >> B_PLAY & 1u) {
        app_say(T_NAME[ui.sel], "running");
        T_RUN[ui.sel]();
        ui.redraw = 1;
    }
}
void app_input_only(void) { input(); }

static void line(int32_t y, const char *t, uint16_t c, const char *right, uint16_t rc)
{
    cv_begin(240, 15, C_BLACK);
    cv_text(10, 1, &FONT_XS, t, c);
    if (right)
        cv_text(228 - text_w(&FONT_XS, right), 1, &FONT_XS, right, rc);
    cv_blit(0, (uint32_t)y);
}

static void draw_mic(void)
{
    char s[40], *q;
    int32_t w = ui.mic_peak * 220 / 32768;
    cv_begin(240, 12, C_BLACK);
    cv_rect(10, 2, w, 8, ui.mic_peak > 30000 ? C_AMB : C_HI);
    cv_blit(0, 186);
    q = put(s, "peak ");
    q = put_int(q, ui.mic_peak);
    q = put(q, "  read ");
    q = put_int(q, (int32_t)ui.mic_samples);
    q = put(q, "  lost ");
    put_int(q, (int32_t)ui.mic_lost);
    line(200, s, ui.mic_lost ? C_AMB : C_WHITE, 0, 0);
}

static void draw(void)
{
    static const char *const R[] = {"-", "OK", "FAIL", "SEE"};
    uint16_t rc[] = {C_DIM, C_HI, C_AMB, C_WHITE};
    cv_begin(240, 32, C_BLACK);
    if (plat_ms() < ui.msg_until) {
        int32_t x = cv_text(10, 6, &FONT_B, ui.msg[0], C_WHITE);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], C_HI);
    } else {
        int32_t x = cv_text(10, 6, &FONT_B, APP_NAME, C_WHITE);
        cv_text(x + 8, 10, &FONT_XS, ui.knocked ? "addon answered" : "no knock yet", ui.knocked ? C_HI : C_GRAY);
    }
    cv_blit(0, 0);
    for (int i = 0; i < NT; i++) {
        char t[24];
        put(put(t, i == ui.sel ? "> " : "   "), T_NAME[i]);
        line(34 + i * 15, t, i == ui.sel ? C_WHITE : C_GRAY, R[ui.res[i]], rc[ui.res[i]]);
    }
    for (int k = 0; k < 3; k++)
        line(140 + k * 15, ui.det[ui.sel][k], C_WHITE, 0, 0);
    if (ui.mic)
        draw_mic();
    else {
        line(186, "", C_BLACK, 0, 0);
        line(200, "", C_BLACK, 0, 0);
    }
    line(222, "SELECT / OCT-+ move   PLAY run", C_DIM, 0, 0);
}

void app_ui_init(void)
{
    fmx_hooks_init();
    lcd_fill(0, 0, 240, 240, C_BLACK);
    test_id();                          /* knock at the start: the ID test's result is there at once */
    ui.redraw = 1;
}

void app_frame(void)
{
    static uint32_t last_draw;
    uint32_t now = plat_ms();
    input();
    if ((ui.msg_until && now >= ui.msg_until) || now - last_draw > 1000u || (ui.mic && now - last_draw > 100u)) {
        if (now >= ui.msg_until)
            ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (ui.redraw) {
        ui.redraw = 0;
        last_draw = now;
        draw();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "fmx_found"))
        *got = ui.knocked;
    else if (!strcmp(what, "fmx_ran"))
        *got = ui.ran;
    else
        return 0;
    return 1;
}
#endif
