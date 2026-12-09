/**
 * @file pdu_core.c
 * @brief PDU v1 kanal yonetimi. Aciklama icin pdu_core.h.
 */
#include "pdu_core.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Kart sabitleri (hardware/pduv1, docs/hesaplar.md) ---------------------
 * TPS2663x IMON: 27.9 uA/A (tipik, +-%6).
 *   Giris  R4  = 13.7 kOhm -> 0.3822 V/A, ADC tam olcek ~8.6 A, ILIM ~5.0 A
 *   CH1    R11 = 30.1 kOhm -> 0.8398 V/A, ADC tam olcek ~3.9 A, ILIM ~3.0 A
 */
#define IMON_GAIN_A_PER_A 27.9e-6f
#define R_IMON_IN_OHM 13.7e3f
#define R_IMON_CH1_OHM 30.1e3f

static const char *const k_ch_name[PDU_CH_COUNT] = {"IN", "CH1"};

void pdu_default_cfg(pdu_ch_cfg_t cfg[PDU_CH_COUNT])
{
    cfg[PDU_CH_IN] = (pdu_ch_cfg_t){
        .imon_v_per_a = IMON_GAIN_A_PER_A * R_IMON_IN_OHM,
        .i_rated_a = 4.0f,  /* donanim ILIM 5.0 A'nin %80'i */
        .i2t_k_a2s = 9.0f,  /* 5 A'de (25-16)=9 -> ~1 s */
        .retry_base_ms = 1000u,
        .retry_max = 3u,
        .flt_blank_ms = 50u,
        .stable_ms = 10000u,
        .boot_on = true,  /* kart Nucleo'suz da calisir; 5 V bara girise bagli */
    };
    cfg[PDU_CH_1] = (pdu_ch_cfg_t){
        .imon_v_per_a = IMON_GAIN_A_PER_A * R_IMON_CH1_OHM,
        .i_rated_a = 2.0f,  /* donanim ILIM ~3.0 A'nin %67'si */
        .i2t_k_a2s = 5.0f,  /* 3 A'de (9-4)=5 -> ~1 s; 2.5 A'de ~2.2 s */
        .retry_base_ms = 1000u,
        .retry_max = 3u,
        .flt_blank_ms = 50u,
        .stable_ms = 10000u,
        .boot_on = false, /* SSPC: yuk kanali komutla acilir */
    };
}

const char *pdu_state_name(pdu_state_t s)
{
    switch (s) {
    case PDU_ST_OFF: return "OFF";
    case PDU_ST_ON: return "ON";
    case PDU_ST_TRIP_I2T: return "TRIP_I2T";
    case PDU_ST_TRIP_HW: return "TRIP_HW";
    case PDU_ST_LOCKOUT: return "LOCKOUT";
    default: return "?";
    }
}

const char *pdu_bus_name(pdu_bus_t b)
{
    switch (b) {
    case PDU_BUS_NORMAL: return "NORMAL";
    case PDU_BUS_LOW: return "LOW";
    case PDU_BUS_HIGH: return "HIGH";
    default: return "?";
    }
}

float pdu_adc_to_vbus(const pdu_t *p, uint16_t code)
{
    return ((float)code * p->adc_vref / PDU_ADC_FULL_SCALE) * p->bus.div;
}

float pdu_adc_to_amps(const pdu_t *p, pdu_ch_t ch, uint16_t code)
{
    const float v = ((float)code * p->adc_vref) / PDU_ADC_FULL_SCALE;
    return v / p->ch[ch].cfg.imon_v_per_a;
}

uint32_t pdu_i2t_percent(const pdu_chan_t *c)
{
    if (c->cfg.i2t_k_a2s <= 0.0f) {
        return 0u;
    }
    return (uint32_t)((c->i2t_acc / c->cfg.i2t_k_a2s) * 100.0f + 0.5f);
}

static void out(const pdu_t *p, const char *s)
{
    p->io->write(s, strlen(s));
}

static void enter(pdu_chan_t *c, pdu_state_t s, uint32_t now_ms)
{
    c->state = s;
    c->t_state_ms = now_ms;
}

/** Histerezisli siniflandirma; NORMAL'den cikislar sayilir. */
static void bus_classify(pdu_bus_mon_t *b)
{
    const pdu_bus_t prev = b->st;
    pdu_bus_t st = prev;
    if (b->v < b->lo_v) {
        st = PDU_BUS_LOW;
    } else if (b->v > b->hi_v) {
        st = PDU_BUS_HIGH;
    } else if ((prev == PDU_BUS_LOW && b->v >= b->lo_v + PDU_BUS_HYST_V) ||
               (prev == PDU_BUS_HIGH && b->v <= b->hi_v - PDU_BUS_HYST_V)) {
        st = PDU_BUS_NORMAL;
    }
    if (st != prev) {
        if (st == PDU_BUS_LOW) {
            b->n_low++;
        } else if (st == PDU_BUS_HIGH) {
            b->n_high++;
        }
        b->st = st;
    }
}

static void bus_reset_minmax(pdu_bus_mon_t *b)
{
    b->v_min = b->v;
    b->v_max = b->v;
}

static void bus_step(pdu_t *p, float dt_s)
{
    pdu_bus_mon_t *b = &p->bus;
    const float v_raw = pdu_adc_to_vbus(p, p->io->read_vbus());
    const float dt_ms = dt_s * 1000.0f;
    b->v += (dt_ms / (PDU_I_FILTER_TAU_MS + dt_ms)) * (v_raw - b->v);
    if (b->v < b->v_min) {
        b->v_min = b->v;
    }
    if (b->v > b->v_max) {
        b->v_max = b->v;
    }
    bus_classify(b);
}

void pdu_init(pdu_t *p, const pdu_io_t *io, const pdu_ch_cfg_t cfg[PDU_CH_COUNT], uint32_t now_ms)
{
    memset(p, 0, sizeof(*p));
    p->io = io;
    p->last_ms = now_ms;
    p->tlm_period_ms = 100u;
    p->tlm_last_ms = now_ms;
    p->adc_vref = PDU_ADC_VREF_DEFAULT;
    p->bus.div = PDU_VBUS_DIV_DEFAULT;
    p->bus.lo_v = PDU_BUS_LO_V;
    p->bus.hi_v = PDU_BUS_HI_V;
    p->bus.v = pdu_adc_to_vbus(p, io->read_vbus());
    p->bus.st = (p->bus.v < p->bus.lo_v) ? PDU_BUS_LOW
              : (p->bus.v > p->bus.hi_v) ? PDU_BUS_HIGH : PDU_BUS_NORMAL; /* acilis sayilmaz */
    bus_reset_minmax(&p->bus);
    for (int i = 0; i < PDU_CH_COUNT; i++) {
        p->ch[i].cfg = cfg[i];
        enter(&p->ch[i], cfg[i].boot_on ? PDU_ST_ON : PDU_ST_OFF, now_ms);
        p->ch[i].en = cfg[i].boot_on;
        io->set_en((pdu_ch_t)i, cfg[i].boot_on);
    }
}

/** Trip: retry hakki varsa TRIP_x, yoksa LOCKOUT. */
static void trip(pdu_chan_t *c, pdu_state_t why, uint32_t now_ms)
{
    c->trips++;
    enter(c, (c->retries >= c->cfg.retry_max) ? PDU_ST_LOCKOUT : why, now_ms);
}

static uint32_t retry_delay_ms(const pdu_chan_t *c)
{
    const uint8_t sh = (c->retries > 10u) ? 10u : c->retries;
    return c->cfg.retry_base_ms << sh;
}

static void step_channel(pdu_t *p, pdu_ch_t id, uint32_t now_ms, float dt_s)
{
    pdu_chan_t *c = &p->ch[id];
    const pdu_io_t *io = p->io;

    /* Olcum + 1. derece filtre */
    const float i_raw = pdu_adc_to_amps(p, id, io->read_adc(id));
    const float dt_ms = dt_s * 1000.0f;
    const float a = dt_ms / (PDU_I_FILTER_TAU_MS + dt_ms);
    c->i_a += a * (i_raw - c->i_a);
    c->flt = io->read_flt(id);

    /* Termal hafizali I2t: Ir ustunde birikir, altinda soguyarak azalir. */
    const float ir = c->cfg.i_rated_a;
    c->i2t_acc += (c->i_a * c->i_a - ir * ir) * dt_s;
    if (c->i2t_acc < 0.0f) {
        c->i2t_acc = 0.0f;
    }

    const uint32_t in_state = now_ms - c->t_state_ms;
    switch (c->state) {
    case PDU_ST_ON:
        if (c->flt && in_state >= c->cfg.flt_blank_ms) {
            trip(c, PDU_ST_TRIP_HW, now_ms);
        } else if (c->cfg.i2t_k_a2s > 0.0f && c->i2t_acc >= c->cfg.i2t_k_a2s) {
            trip(c, PDU_ST_TRIP_I2T, now_ms);
        } else if (c->retries > 0u && in_state >= c->cfg.stable_ms) {
            c->retries = 0u; /* uzun sure sorunsuz: sayaci sifirla */
        }
        break;
    case PDU_ST_TRIP_I2T:
    case PDU_ST_TRIP_HW:
        if (in_state >= retry_delay_ms(c)) {
            c->retries++;
            enter(c, PDU_ST_ON, now_ms);
        }
        break;
    case PDU_ST_OFF:
    case PDU_ST_LOCKOUT:
    default:
        break;
    }

    /* Cikis: yalnizca ON durumunda acik. TRIP->ON gecisinde SHDN dusuk->yuksek
     * oldugundan eFuse latch'i de sifirlanir. */
    const bool en = (c->state == PDU_ST_ON);
    if (en != c->en) {
        c->en = en;
        io->set_en(id, en);
    }
}

void pdu_step(pdu_t *p, uint32_t now_ms)
{
    const uint32_t dms = now_ms - p->last_ms; /* uint32 tasmasina dayanikli */
    p->last_ms = now_ms;
    const float dt_s = (float)(dms > 100u ? 100u : dms) * 1e-3f; /* takilmalara karsi sinir */
    if (dms == 0u) {
        return;
    }
    bus_step(p, dt_s);
    for (int i = 0; i < PDU_CH_COUNT; i++) {
        step_channel(p, (pdu_ch_t)i, now_ms, dt_s);
    }
    if (p->tlm_period_ms != 0u && (now_ms - p->tlm_last_ms) >= p->tlm_period_ms) {
        char buf[160];
        p->tlm_last_ms = now_ms;
        const size_t n = pdu_format_telemetry(p, now_ms, buf, sizeof buf);
        p->io->write(buf, n);
    }
}

size_t pdu_format_telemetry(const pdu_t *p, uint32_t now_ms, char *buf, size_t len)
{
    const pdu_chan_t *a = &p->ch[PDU_CH_IN];
    const pdu_chan_t *b = &p->ch[PDU_CH_1];
    const int n = snprintf(buf, len, "T,%lu,%ld,%ld,%s,%s,%lu,%lu,%d,%d,%lu,%lu,%ld,%s\r\n",
                           (unsigned long)now_ms,
                           (long)(a->i_a * 1000.0f + 0.5f), (long)(b->i_a * 1000.0f + 0.5f),
                           pdu_state_name(a->state), pdu_state_name(b->state),
                           (unsigned long)pdu_i2t_percent(a), (unsigned long)pdu_i2t_percent(b),
                           a->flt ? 1 : 0, b->flt ? 1 : 0,
                           (unsigned long)a->trips, (unsigned long)b->trips,
                           (long)(p->bus.v * 1000.0f + 0.5f), pdu_bus_name(p->bus.st));
    if (n < 0) {
        return 0u;
    }
    return ((size_t)n < len) ? (size_t)n : len - 1u;
}

/* ---- Komut ayristirici ---------------------------------------------------- */

static int parse_ch(const char *tok)
{
    if (tok == NULL) {
        return -1;
    }
    for (int i = 0; i < PDU_CH_COUNT; i++) {
        if (strcmp(tok, k_ch_name[i]) == 0) {
            return i;
        }
    }
    return -1;
}

static void print_status(const pdu_t *p)
{
    char buf[160];
    for (int i = 0; i < PDU_CH_COUNT; i++) {
        const pdu_chan_t *c = &p->ch[i];
        snprintf(buf, sizeof buf,
                 "S,%s,%s,I=%ldmA,I2T=%lu%%,FLT=%d,TRIPS=%lu,RETRY=%u/%u,IR=%ldmA,K=%ldmA2s\r\n",
                 k_ch_name[i], pdu_state_name(c->state), (long)(c->i_a * 1000.0f + 0.5f),
                 (unsigned long)pdu_i2t_percent(c), c->flt ? 1 : 0, (unsigned long)c->trips,
                 (unsigned)c->retries, (unsigned)c->cfg.retry_max,
                 (long)(c->cfg.i_rated_a * 1000.0f + 0.5f), (long)(c->cfg.i2t_k_a2s * 1000.0f + 0.5f));
        out(p, buf);
    }
}

void pdu_command(pdu_t *p, const char *line, uint32_t now_ms)
{
    char s[64];
    size_t n = 0;
    for (; line[n] != '\0' && n < sizeof s - 1u; n++) {
        s[n] = (char)toupper((unsigned char)line[n]);
    }
    s[n] = '\0';

    char *save = NULL;
    const char *cmd = strtok_r(s, " \t\r\n", &save);
    const char *a1 = strtok_r(NULL, " \t\r\n", &save);
    const char *a2 = strtok_r(NULL, " \t\r\n", &save);
    const char *a3 = strtok_r(NULL, " \t\r\n", &save);

    if (cmd == NULL) {
        return;
    }
    if (strcmp(cmd, "HELP") == 0) {
        out(p, "ON|OFF|RST <IN|CH1>; STAT; TLM <ms|0>; SET <IN|CH1> <IR|K|RETRY|BASE> <deger>; "
               "BUS [RST]; CAL <volt>\r\n");
        return;
    }
    if (strcmp(cmd, "STAT") == 0) {
        print_status(p);
        out(p, "OK\r\n");
        return;
    }
    if (strcmp(cmd, "TLM") == 0) {
        char *end = NULL;
        const long v = (a1 != NULL) ? strtol(a1, &end, 10) : -1;
        if (a1 == NULL || *end != '\0' || v < 0 || (v > 0 && v < 10) || v > 60000) {
            out(p, "ERR TLM 0 veya 10..60000\r\n");
            return;
        }
        p->tlm_period_ms = (uint32_t)v;
        out(p, "#T,t_ms,in_mA,ch1_mA,in_st,ch1_st,in_i2t_pct,ch1_i2t_pct,in_flt,ch1_flt,in_trips,ch1_trips,"
               "vbus_mV,bus\r\n");
        out(p, "OK\r\n");
        return;
    }

    if (strcmp(cmd, "BUS") == 0) {
        pdu_bus_mon_t *b = &p->bus;
        if (a1 != NULL && strcmp(a1, "RST") == 0) {
            bus_reset_minmax(b);
            b->n_low = 0u;
            b->n_high = 0u;
        } else if (a1 != NULL) {
            out(p, "ERR BUS [RST]\r\n");
            return;
        }
        char buf[128];
        snprintf(buf, sizeof buf, "B,%s,V=%ldmV,MIN=%ldmV,MAX=%ldmV,N_LOW=%lu,N_HIGH=%lu,DIV=%ld\r\n",
                 pdu_bus_name(b->st), (long)(b->v * 1000.0f + 0.5f), (long)(b->v_min * 1000.0f + 0.5f),
                 (long)(b->v_max * 1000.0f + 0.5f), (unsigned long)b->n_low, (unsigned long)b->n_high,
                 (long)(b->div * 1000.0f + 0.5f));
        out(p, buf);
        out(p, "OK\r\n");
        return;
    }
    if (strcmp(cmd, "CAL") == 0) {
        /* Multimetreyle olculen gercek bara gerilimi verilir; bolucu orani buna gore duzeltilir. */
        char *end = NULL;
        const float v = (a1 != NULL) ? strtof(a1, &end) : -1.0f;
        if (a1 == NULL || *end != '\0' || !(v >= 5.0f && v <= 60.0f) || p->bus.v < 1.0f) {
            out(p, "ERR CAL <5..60 V>, bara enerjili olmali\r\n");
            return;
        }
        const float k = v / p->bus.v;
        if (k < 0.9f || k > 1.1f) {
            out(p, "ERR CAL duzeltme >%10, kablolama/bolucuyu kontrol et\r\n");
            return;
        }
        p->bus.div *= k;
        p->bus.v = v;
        bus_reset_minmax(&p->bus);
        out(p, "OK\r\n");
        return;
    }

    const int ch = parse_ch(a1);
    if (ch < 0) {
        out(p, "ERR kanal (IN|CH1)\r\n");
        return;
    }
    pdu_chan_t *c = &p->ch[ch];

    if (strcmp(cmd, "ON") == 0) {
        if (c->state == PDU_ST_LOCKOUT) {
            out(p, "ERR LOCKOUT, once RST\r\n");
            return;
        }
        if (c->state == PDU_ST_OFF) {
            c->retries = 0u;
            enter(c, PDU_ST_ON, now_ms);
        }
        out(p, "OK\r\n");
    } else if (strcmp(cmd, "OFF") == 0) {
        c->retries = 0u;
        enter(c, PDU_ST_OFF, now_ms);
        out(p, "OK\r\n");
    } else if (strcmp(cmd, "RST") == 0) {
        c->retries = 0u;
        c->i2t_acc = 0.0f;
        enter(c, PDU_ST_OFF, now_ms);
        out(p, "OK\r\n");
    } else if (strcmp(cmd, "SET") == 0) {
        char *end = NULL;
        const float v = (a3 != NULL) ? strtof(a3, &end) : -1.0f;
        if (a2 == NULL || a3 == NULL || *end != '\0' || !(v >= 0.0f)) {
            out(p, "ERR SET <kanal> <IR|K|RETRY|BASE> <deger>\r\n");
            return;
        }
        if (strcmp(a2, "IR") == 0 && v > 0.0f && v <= 10.0f) {
            c->cfg.i_rated_a = v;
        } else if (strcmp(a2, "K") == 0 && v <= 1000.0f) {
            c->cfg.i2t_k_a2s = v; /* 0 = I2t kapali */
        } else if (strcmp(a2, "RETRY") == 0 && v <= 10.0f) {
            c->cfg.retry_max = (uint8_t)v;
        } else if (strcmp(a2, "BASE") == 0 && v >= 10.0f && v <= 60000.0f) {
            c->cfg.retry_base_ms = (uint32_t)v;
        } else {
            out(p, "ERR parametre/aralik\r\n");
            return;
        }
        out(p, "OK\r\n");
    } else {
        out(p, "ERR komut, HELP\r\n");
    }
}
