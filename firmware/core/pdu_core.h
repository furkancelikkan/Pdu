/**
 * @file pdu_core.h
 * @brief PDU v1 kanal yonetimi: I2t koruma, durum makinesi, telemetri, komut ayristirici.
 *
 * Donanimdan bagimsiz (saf C99). Donanim erisimi pdu_io_t uzerinden enjekte edilir,
 * boylece ayni kod hem STM32 uzerinde hem de PC'de birim testleriyle calisir.
 *
 * Koruma katmanlari (hizlidan yavasa):
 *   1) eFuse donanim akim siniri (TPS26631 ILIM) + 25.5 ms hata zamanlayicisi -> FLT, latch.
 *   2) Bu modul: yazilim I2t (asiri yuk), termal hafiza ile. Donanim sinirinin altindaki
 *      surekli asiri yukleri yakalar; SSPC davranisi.
 *   3) Yeniden deneme (retry) + geri cekilme (backoff) + kilitlenme (lockout).
 */
#ifndef PDU_CORE_H
#define PDU_CORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Kanallar. IN = giris eFuse (U1), CH1 = 28 V cikis eFuse (U3). */
typedef enum { PDU_CH_IN = 0, PDU_CH_1 = 1, PDU_CH_COUNT = 2 } pdu_ch_t;

typedef enum {
    PDU_ST_OFF = 0,  /**< Komutla kapali. */
    PDU_ST_ON,       /**< Acik, normal calisma. */
    PDU_ST_TRIP_I2T, /**< Yazilim I2t ile acildi, retry bekliyor. */
    PDU_ST_TRIP_HW,  /**< eFuse FLT bildirdi, retry bekliyor. */
    PDU_ST_LOCKOUT   /**< Retry hakki bitti; RST komutu gerekir. */
} pdu_state_t;

/** Kanal parametreleri (calisma aninda SET komutuyla degistirilebilir). */
typedef struct {
    float imon_v_per_a;      /**< IMON kazanci [V/A] = 27.9 uA/A * R_IMON. */
    float i_rated_a;         /**< Nominal akim; altinda I2t birikmez. */
    float i2t_k_a2s;         /**< Trip esigi: integral(I^2 - Ir^2) dt [A^2 s]. */
    uint32_t retry_base_ms;  /**< Ilk retry gecikmesi; her denemede 2 katina cikar. */
    uint8_t retry_max;       /**< Lockout oncesi azami retry sayisi. */
    uint32_t flt_blank_ms;   /**< Acilistan sonra FLT'nin yok sayildigi sure (inrush). */
    uint32_t stable_ms;      /**< Bu kadar sorunsuz calisinca retry sayaci sifirlanir. */
    bool boot_on;            /**< Acilista kanal acik mi (giris: evet, CH1: hayir). */
} pdu_ch_cfg_t;

/** Donanim soyutlamasi. Tum fonksiyonlar zorunlu. */
typedef struct {
    void (*set_en)(pdu_ch_t ch, bool on);  /**< true: eFuse SHDN yuksek (acik). */
    bool (*read_flt)(pdu_ch_t ch);         /**< true: FLT aktif (pin dusuk). */
    uint16_t (*read_adc)(pdu_ch_t ch);     /**< 12 bit IMON olcumu. */
    void (*write)(const char *s, size_t n);/**< UART cikisi. */
} pdu_io_t;

typedef struct {
    pdu_ch_cfg_t cfg;
    pdu_state_t state;
    float i_a;            /**< Filtreli akim [A]. */
    float i2t_acc;        /**< Biriken I2t [A^2 s]. */
    uint8_t retries;
    uint32_t t_state_ms;  /**< Mevcut duruma giris zamani. */
    uint32_t trips;       /**< Toplam trip sayisi (I2t + HW). */
    bool flt;
    bool en;
} pdu_chan_t;

typedef struct {
    const pdu_io_t *io;
    pdu_chan_t ch[PDU_CH_COUNT];
    uint32_t last_ms;
    uint32_t tlm_period_ms;  /**< 0 = telemetri kapali. */
    uint32_t tlm_last_ms;
    float adc_vref;
} pdu_t;

/** ADC tam olcek ve referans. NUCLEO-F401RE: VDDA = 3.3 V, 12 bit. */
#define PDU_ADC_FULL_SCALE 4095.0f
#define PDU_ADC_VREF_DEFAULT 3.3f
/** Akim filtresi zaman sabiti (1. derece IIR). */
#define PDU_I_FILTER_TAU_MS 2.0f

/** Varsayilan konfigurasyon (kart degerleriyle, bkz. docs/hesaplar.md). */
void pdu_default_cfg(pdu_ch_cfg_t cfg[PDU_CH_COUNT]);

void pdu_init(pdu_t *p, const pdu_io_t *io, const pdu_ch_cfg_t cfg[PDU_CH_COUNT], uint32_t now_ms);

/** Her 1 ms cagrilir (zamanlama toleransli: gercek dt kullanilir). */
void pdu_step(pdu_t *p, uint32_t now_ms);

/** Tek satir komut isler (sonunda \r/\n olabilir). Cevabi io->write ile yazar. */
void pdu_command(pdu_t *p, const char *line, uint32_t now_ms);

/** Telemetri satirini olusturur. Donus: yazilan karakter sayisi. */
size_t pdu_format_telemetry(const pdu_t *p, uint32_t now_ms, char *buf, size_t len);

/** Yardimcilar (test edilebilirlik icin disari acik). */
float pdu_adc_to_amps(const pdu_t *p, pdu_ch_t ch, uint16_t code);
const char *pdu_state_name(pdu_state_t s);
/** I2t dolulugu yuzde olarak (0..100+). */
uint32_t pdu_i2t_percent(const pdu_chan_t *c);

#ifdef __cplusplus
}
#endif
#endif /* PDU_CORE_H */
