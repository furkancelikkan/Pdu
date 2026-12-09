/**
 * @file pdu_board.c
 * @brief PDU v1 icin STM32F401 HAL surucusu (pdu_io_t uygulamasi).
 */
#include "pdu_board.h"

#include <string.h>

ADC_HandleTypeDef hadc1;
UART_HandleTypeDef huart2;

typedef struct {
    GPIO_TypeDef *en_port;
    uint16_t en_pin;
    GPIO_TypeDef *flt_port;
    uint16_t flt_pin;
    uint32_t adc_ch;
} ch_pins_t;

static const ch_pins_t k_pins[PDU_CH_COUNT] = {
    [PDU_CH_IN] = {GPIOA, GPIO_PIN_10, GPIOB, GPIO_PIN_3, ADC_CHANNEL_0},
    [PDU_CH_1] = {GPIOB, GPIO_PIN_5, GPIOB, GPIO_PIN_4, ADC_CHANNEL_1},
};

/* ---- UART alim: kesme ile tek bayt, satir tamponu ---- */
static uint8_t s_rx_byte;
static char s_line[64];
static volatile size_t s_line_len;
static volatile bool s_line_ready;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        const char c = (char)s_rx_byte;
        if (!s_line_ready) {
            if (c == '\n' || c == '\r') {
                if (s_line_len > 0u) {
                    s_line[s_line_len] = '\0';
                    s_line_ready = true;
                }
            } else if (s_line_len < sizeof s_line - 1u) {
                s_line[s_line_len++] = c;
            }
        }
        (void)HAL_UART_Receive_IT(&huart2, &s_rx_byte, 1u);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        (void)HAL_UART_Receive_IT(&huart2, &s_rx_byte, 1u); /* ORE vb. sonrasi yeniden kur */
    }
}

bool pdu_board_get_line(char *dst, size_t len)
{
    if (!s_line_ready) {
        return false;
    }
    strncpy(dst, s_line, len - 1u);
    dst[len - 1u] = '\0';
    s_line_len = 0u;
    s_line_ready = false;
    return true;
}

/* ---- pdu_io_t ---- */
static void io_set_en(pdu_ch_t ch, bool on)
{
    HAL_GPIO_WritePin(k_pins[ch].en_port, k_pins[ch].en_pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static bool io_read_flt(pdu_ch_t ch)
{
    return HAL_GPIO_ReadPin(k_pins[ch].flt_port, k_pins[ch].flt_pin) == GPIO_PIN_RESET;
}

/* Tek kanal, 4x asiri ornekleme. Tum analog girislerde 10 nF filtre kondansatoru var
 * (IMON: 1k/10 nF, VBUS: 9.5k/10 nF); ornekleme kapasitesi (~4 pF) bu kondansatorden
 * beslendiginden 84 cevrim yeterli. */
static uint16_t adc_read(uint32_t channel)
{
    ADC_ChannelConfTypeDef c = {0};
    c.Channel = channel;
    c.Rank = 1u;
    c.SamplingTime = ADC_SAMPLETIME_84CYCLES;
    if (HAL_ADC_ConfigChannel(&hadc1, &c) != HAL_OK) {
        return 0u;
    }
    uint32_t sum = 0u;
    for (int i = 0; i < 4; i++) { /* 4x asiri ornekleme */
        (void)HAL_ADC_Start(&hadc1);
        if (HAL_ADC_PollForConversion(&hadc1, 1u) == HAL_OK) {
            sum += HAL_ADC_GetValue(&hadc1);
        }
    }
    (void)HAL_ADC_Stop(&hadc1);
    return (uint16_t)(sum / 4u);
}

static uint16_t io_read_adc(pdu_ch_t ch)
{
    return adc_read(k_pins[ch].adc_ch);
}

/* J3-8 MCU_VBUS -> A2 PA4 ADC1_IN4 */
static uint16_t io_read_vbus(void)
{
    return adc_read(ADC_CHANNEL_4);
}

static void io_write(const char *s, size_t n)
{
    (void)HAL_UART_Transmit(&huart2, (const uint8_t *)s, (uint16_t)n, 50u);
}

static const pdu_io_t k_io = {io_set_en, io_read_flt, io_read_adc, io_read_vbus, io_write};

void pdu_board_led(bool on)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void gpio_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* Cikislari yapilandirmadan once guvenli seviyeye cek: giris acik, CH1 kapali.
     * (Kartta SHDN dahili pull-up'a sahip; Nucleo resetteyken eFuse'lar acik kalir.) */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);

    GPIO_InitTypeDef g = {0};
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Pin = GPIO_PIN_10 | GPIO_PIN_5; /* PA10 IN_EN, PA5 LD2 */
    HAL_GPIO_Init(GPIOA, &g);
    g.Pin = GPIO_PIN_5; /* PB5 CH1_EN */
    HAL_GPIO_Init(GPIOB, &g);

    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLUP; /* kartta 10k var; dahili pull-up kablo kopuklugunda "hata yok" demez, */
    g.Pin = GPIO_PIN_3 | GPIO_PIN_4; /* ...ama FLT'yi yanlislikla aktif de gostermez. */
    HAL_GPIO_Init(GPIOB, &g);

    g.Mode = GPIO_MODE_ANALOG;
    g.Pull = GPIO_NOPULL;
    g.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_4; /* PA0/PA1 IMON, PA4 VBUS */
    HAL_GPIO_Init(GPIOA, &g);
}

static void adc_init(void)
{
    __HAL_RCC_ADC1_CLK_ENABLE();
    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4; /* 42 MHz / 4 = 10.5 MHz <= 36 MHz */
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode = DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1u;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) {
        Error_Handler();
    }
}

static void uart_init(void)
{
    __HAL_RCC_USART2_CLK_ENABLE();
    GPIO_InitTypeDef g = {0};
    g.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &g);

    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200u;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK) {
        Error_Handler();
    }
    HAL_NVIC_SetPriority(USART2_IRQn, 5u, 0u);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
    (void)HAL_UART_Receive_IT(&huart2, &s_rx_byte, 1u);
}

const pdu_io_t *pdu_board_init(void)
{
    gpio_init();
    adc_init();
    uart_init();
    return &k_io;
}
