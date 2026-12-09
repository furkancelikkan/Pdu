/* PC uzerinde calisan birim testleri: make -C firmware/test */
#include "../core/pdu_core.h"

#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static bool g_en[PDU_CH_COUNT];
static bool g_flt[PDU_CH_COUNT];
static uint16_t g_adc[PDU_CH_COUNT];
static char g_out[4096];
static size_t g_out_n;
static int g_fail, g_pass;

static void f_set_en(pdu_ch_t ch, bool on) { g_en[ch] = on; }
static bool f_read_flt(pdu_ch_t ch) { return g_flt[ch]; }
static uint16_t f_read_adc(pdu_ch_t ch) { return g_adc[ch]; }
static void f_write(const char *s, size_t n)
{
    if (g_out_n + n < sizeof g_out) {
        memcpy(g_out + g_out_n, s, n);
        g_out_n += n;
        g_out[g_out_n] = '\0';
    }
}
static const pdu_io_t k_io = {f_set_en, f_read_flt, f_read_adc, f_write};

#define CHECK(cond, ...) do { if (cond) { g_pass++; } else { g_fail++; \
    printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static pdu_t P;
static uint32_t T;

static void reset(void)
{
    pdu_ch_cfg_t cfg[PDU_CH_COUNT];
    memset(g_en, 0, sizeof g_en); memset(g_flt, 0, sizeof g_flt); memset(g_adc, 0, sizeof g_adc);
    g_out_n = 0; g_out[0] = '\0';
    T = 1000;
    pdu_default_cfg(cfg);
    pdu_init(&P, &k_io, cfg, T);
    P.tlm_period_ms = 0; /* testlerde telemetri gurultusu olmasin */
}

static uint16_t amps_to_code(pdu_ch_t ch, float a)
{
    float code = a * P.ch[ch].cfg.imon_v_per_a / 3.3f * 4095.0f;
    if (code > 4095.0f) code = 4095.0f;
    return (uint16_t)(code + 0.5f);
}

static void run_ms(uint32_t ms) { for (uint32_t i = 0; i < ms; i++) { T++; pdu_step(&P, T); } }

/* Durum degisene kadar kosar, gecen sureyi dondurur (limit asilirsa UINT32_MAX). */
static uint32_t run_until_state(pdu_ch_t ch, pdu_state_t s, uint32_t limit)
{
    for (uint32_t i = 1; i <= limit; i++) {
        T++; pdu_step(&P, T);
        if (P.ch[ch].state == s) return i;
    }
    return UINT32_MAX;
}

static void cmd(const char *s) { g_out_n = 0; g_out[0] = '\0'; pdu_command(&P, s, T); }

static void test_scaling(void)
{
    reset();
    /* CH1: 2.000 A -> 1.6796 V -> kod 2084 */
    const uint16_t c = amps_to_code(PDU_CH_1, 2.0f);
    CHECK(c == 2084, "kod=%u", c);
    const float a = pdu_adc_to_amps(&P, PDU_CH_1, c);
    CHECK(fabsf(a - 2.0f) < 0.002f, "CH1 akim=%f", a);
    /* Giris kazanci 0.3822 V/A */
    CHECK(fabsf(P.ch[PDU_CH_IN].cfg.imon_v_per_a - 0.38223f) < 1e-4f, "IN kazanc=%f", P.ch[PDU_CH_IN].cfg.imon_v_per_a);
    /* Tam olcek: CH1 ~3.93 A */
    CHECK(fabsf(pdu_adc_to_amps(&P, PDU_CH_1, 4095) - 3.929f) < 0.01f, "CH1 tam olcek");
}

static void test_boot_state(void)
{
    reset();
    CHECK(g_en[PDU_CH_IN] && P.ch[PDU_CH_IN].state == PDU_ST_ON, "giris acilista acik olmali");
    CHECK(!g_en[PDU_CH_1] && P.ch[PDU_CH_1].state == PDU_ST_OFF, "CH1 acilista kapali olmali");
}

static void test_on_off(void)
{
    reset();
    CHECK(!g_en[PDU_CH_1], "baslangicta kapali olmali");
    cmd("on ch1\r\n");
    CHECK(strcmp(g_out, "OK\r\n") == 0, "cevap '%s'", g_out);
    run_ms(1);
    CHECK(g_en[PDU_CH_1] && P.ch[PDU_CH_1].state == PDU_ST_ON, "acilmadi");
    cmd("OFF CH1");
    run_ms(1);
    CHECK(!g_en[PDU_CH_1] && P.ch[PDU_CH_1].state == PDU_ST_OFF, "kapanmadi");
}

static void test_no_trip_below_rated(void)
{
    reset();
    cmd("ON CH1");
    g_adc[PDU_CH_1] = amps_to_code(PDU_CH_1, 1.9f);
    run_ms(60000);
    CHECK(P.ch[PDU_CH_1].state == PDU_ST_ON, "1.9 A'de trip olmamali (%s)", pdu_state_name(P.ch[PDU_CH_1].state));
    CHECK(P.ch[PDU_CH_1].i2t_acc == 0.0f, "I2t birikmemeli");
}

static void test_i2t_trip_time(void)
{
    /* t = K / (I^2 - Ir^2): 3 A -> 5/(9-4) = 1.00 s; 2.5 A -> 5/2.25 = 2.22 s */
    const float cases[][2] = {{3.0f, 1000.0f}, {2.5f, 2222.0f}};
    for (size_t k = 0; k < 2; k++) {
        reset();
        cmd("ON CH1");
        run_ms(1);
        g_adc[PDU_CH_1] = amps_to_code(PDU_CH_1, cases[k][0]);
        const uint32_t t = run_until_state(PDU_CH_1, PDU_ST_TRIP_I2T, 10000);
        const float err = fabsf((float)t - cases[k][1]) / cases[k][1];
        CHECK(err < 0.02f, "%.1f A: trip %u ms, beklenen %.0f ms", cases[k][0], t, cases[k][1]);
        CHECK(!g_en[PDU_CH_1], "trip sonrasi cikis kapali olmali");
    }
}

static void test_retry_backoff_lockout(void)
{
    reset();
    cmd("ON CH1");
    run_ms(1);
    g_adc[PDU_CH_1] = amps_to_code(PDU_CH_1, 3.9f); /* surekli asiri yuk */
    uint32_t t = run_until_state(PDU_CH_1, PDU_ST_TRIP_I2T, 5000);
    CHECK(t != UINT32_MAX, "ilk trip yok");
    /* Retry gecikmeleri 1, 2, 4 s; 4. trip -> LOCKOUT */
    const uint32_t delays[3] = {1000, 2000, 4000};
    for (int r = 0; r < 3; r++) {
        t = run_until_state(PDU_CH_1, PDU_ST_ON, 10000);
        CHECK(t == delays[r], "retry %d gecikmesi %u ms, beklenen %u", r + 1, t, delays[r]);
        const pdu_state_t want = (r < 2) ? PDU_ST_TRIP_I2T : PDU_ST_LOCKOUT;
        t = run_until_state(PDU_CH_1, want, 10000);
        CHECK(t != UINT32_MAX, "retry %d sonrasi %s yok", r + 1, pdu_state_name(want));
    }
    CHECK(P.ch[PDU_CH_1].state == PDU_ST_LOCKOUT, "LOCKOUT olmali");
    CHECK(P.ch[PDU_CH_1].trips == 4, "trip sayisi %lu", (unsigned long)P.ch[PDU_CH_1].trips);
    run_ms(30000);
    CHECK(P.ch[PDU_CH_1].state == PDU_ST_LOCKOUT && !g_en[PDU_CH_1], "LOCKOUT kalici olmali");
    cmd("ON CH1");
    CHECK(strncmp(g_out, "ERR", 3) == 0, "LOCKOUT'ta ON reddedilmeli");
    g_adc[PDU_CH_1] = 0;
    cmd("RST CH1");
    cmd("ON CH1");
    run_ms(1);
    CHECK(P.ch[PDU_CH_1].state == PDU_ST_ON && g_en[PDU_CH_1], "RST+ON sonrasi acik olmali");
}

static void test_thermal_memory(void)
{
    reset();
    cmd("ON CH1");
    run_ms(1);
    g_adc[PDU_CH_1] = amps_to_code(PDU_CH_1, 3.0f);
    run_ms(600); /* ~%60 dolu */
    const uint32_t pct = pdu_i2t_percent(&P.ch[PDU_CH_1]);
    CHECK(pct > 50 && pct < 70, "I2t %%%u", pct);
    g_adc[PDU_CH_1] = amps_to_code(PDU_CH_1, 1.0f);
    run_ms(500); /* (4-1)*0.5 = 1.5 A2s sogur */
    const float acc = P.ch[PDU_CH_1].i2t_acc;
    CHECK(acc > 1.2f && acc < 1.8f, "sogumadan sonra acc=%f", acc);
    g_adc[PDU_CH_1] = amps_to_code(PDU_CH_1, 1.0f);
    run_ms(2000);
    CHECK(P.ch[PDU_CH_1].i2t_acc == 0.0f, "tamamen sogumali");
}

static void test_hw_fault_blanking(void)
{
    reset();
    cmd("ON CH1");
    g_flt[PDU_CH_1] = true; /* inrush sirasinda FLT */
    run_ms(40);
    CHECK(P.ch[PDU_CH_1].state == PDU_ST_ON, "blank suresinde trip olmamali");
    g_flt[PDU_CH_1] = false;
    run_ms(100);
    CHECK(P.ch[PDU_CH_1].state == PDU_ST_ON, "FLT kalkinca ON kalmali");
    g_flt[PDU_CH_1] = true;
    run_ms(1);
    CHECK(P.ch[PDU_CH_1].state == PDU_ST_TRIP_HW && !g_en[PDU_CH_1], "HW trip olmali");
    /* Retry: SHDN dusuk->yuksek, eFuse latch sifirlanir */
    g_flt[PDU_CH_1] = false;
    uint32_t t = run_until_state(PDU_CH_1, PDU_ST_ON, 5000);
    CHECK(t == 1000 && g_en[PDU_CH_1], "HW retry %u ms", t);
}

static void test_retry_counter_resets_after_stable(void)
{
    reset();
    cmd("ON CH1");
    run_ms(100);
    g_flt[PDU_CH_1] = true;
    run_ms(1);
    g_flt[PDU_CH_1] = false;
    run_until_state(PDU_CH_1, PDU_ST_ON, 5000);
    CHECK(P.ch[PDU_CH_1].retries == 1, "retries=%u", P.ch[PDU_CH_1].retries);
    run_ms(10001);
    CHECK(P.ch[PDU_CH_1].retries == 0, "10 s stabil sonrasi sifirlanmali");
}

static void test_channels_independent(void)
{
    reset();
    cmd("ON IN");
    cmd("ON CH1");
    run_ms(1);
    g_adc[PDU_CH_1] = amps_to_code(PDU_CH_1, 3.5f);
    run_until_state(PDU_CH_1, PDU_ST_TRIP_I2T, 5000);
    CHECK(P.ch[PDU_CH_IN].state == PDU_ST_ON && g_en[PDU_CH_IN], "CH1 tripi girisi etkilememeli");
}

static void test_commands(void)
{
    reset();
    cmd("FOO");
    CHECK(strncmp(g_out, "ERR", 3) == 0, "bilinmeyen komut: %s", g_out);
    cmd("ON CH9");
    CHECK(strncmp(g_out, "ERR", 3) == 0, "bilinmeyen kanal");
    cmd("SET CH1 IR 1.5");
    CHECK(strcmp(g_out, "OK\r\n") == 0 && fabsf(P.ch[PDU_CH_1].cfg.i_rated_a - 1.5f) < 1e-6f, "SET IR");
    cmd("SET CH1 IR 50");
    CHECK(strncmp(g_out, "ERR", 3) == 0, "aralik disi IR kabul edilmemeli");
    cmd("SET CH1 K abc");
    CHECK(strncmp(g_out, "ERR", 3) == 0, "sayi olmayan deger");
    cmd("TLM 5");
    CHECK(strncmp(g_out, "ERR", 3) == 0, "TLM < 10 ms reddedilmeli");
    cmd("TLM 100");
    CHECK(strstr(g_out, "#T,t_ms") != NULL && P.tlm_period_ms == 100, "TLM basligi");
    cmd("STAT");
    CHECK(strstr(g_out, "S,CH1,OFF") != NULL && strstr(g_out, "S,IN,ON") != NULL, "STAT: %s", g_out);
    cmd("");
    CHECK(g_out_n == 0, "bos satir sessiz olmali");
}

static void test_telemetry(void)
{
    reset();
    cmd("ON CH1");
    g_adc[PDU_CH_1] = amps_to_code(PDU_CH_1, 1.25f);
    g_adc[PDU_CH_IN] = amps_to_code(PDU_CH_IN, 1.5f);
    run_ms(50);
    P.tlm_period_ms = 100;
    g_out_n = 0; g_out[0] = '\0';
    run_ms(100);
    unsigned long t, ia, ib;
    char sa[16], sb[16];
    const int n = sscanf(g_out, "T,%lu,%lu,%lu,%15[^,],%15[^,],", &t, &ia, &ib, sa, sb);
    CHECK(n == 5, "ayristirma (%d): %s", n, g_out);
    CHECK(labs((long)ia - 1500) <= 5 && labs((long)ib - 1250) <= 5, "mA: %lu %lu", ia, ib);
    CHECK(strcmp(sa, "ON") == 0 && strcmp(sb, "ON") == 0, "durumlar %s %s", sa, sb);
}

static void test_tick_wraparound(void)
{
    reset();
    T = 0xFFFFFF00u;
    pdu_ch_cfg_t cfg[PDU_CH_COUNT];
    pdu_default_cfg(cfg);
    pdu_init(&P, &k_io, cfg, T);
    P.tlm_period_ms = 0;
    cmd("ON CH1");
    run_ms(1);
    g_adc[PDU_CH_1] = amps_to_code(PDU_CH_1, 3.0f);
    const uint32_t t = run_until_state(PDU_CH_1, PDU_ST_TRIP_I2T, 5000);
    CHECK(t > 980 && t < 1020, "tick tasmasinda trip %u ms", t);
}

int main(void)
{
    test_scaling();
    test_boot_state();
    test_on_off();
    test_no_trip_below_rated();
    test_i2t_trip_time();
    test_retry_backoff_lockout();
    test_thermal_memory();
    test_hw_fault_blanking();
    test_retry_counter_resets_after_stable();
    test_channels_independent();
    test_commands();
    test_telemetry();
    test_tick_wraparound();
    printf("%d gecti, %d kaldi\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
