/**
 * @file main.c
 * @brief PDU v1 telemetri/kontrol firmware'i, NUCLEO-F401RE.
 *
 * 1 ms adimli dongu: pdu_step() IMON'u okur, I2t'yi gunceller, durum makinesini
 * isletir, 100 ms'de bir CSV telemetri basar. UART'tan gelen satirlar komut olarak islenir.
 */
#include "main.h"
#include "pdu_board.h"
#include "pdu_core.h"

static pdu_t s_pdu;

static void SystemClock_Config(void)
{
    /* HSI 16 MHz -> PLL: /16 * 336 / 4 = 84 MHz SYSCLK; APB1 42 MHz, APB2 84 MHz */
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM = 16u;
    osc.PLL.PLLN = 336u;
    osc.PLL.PLLP = RCC_PLLP_DIV4;
    osc.PLL.PLLQ = 7u;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        Error_Handler();
    }
    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) {
        Error_Handler();
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    const pdu_io_t *io = pdu_board_init();

    pdu_ch_cfg_t cfg[PDU_CH_COUNT];
    pdu_default_cfg(cfg);
    pdu_init(&s_pdu, io, cfg, HAL_GetTick());
    static const char banner[] = "\r\nPDU v1 fw hazir. HELP yazin.\r\n";
    io->write(banner, sizeof banner - 1u);
    pdu_command(&s_pdu, "TLM 100", HAL_GetTick()); /* CSV basligi */

    uint32_t last = HAL_GetTick();
    char line[64];
    for (;;) {
        const uint32_t now = HAL_GetTick();
        if (now != last) {
            last = now;
            pdu_step(&s_pdu, now);
            pdu_board_led(((now / 500u) & 1u) != 0u); /* 1 Hz kalp atisi */
        }
        if (pdu_board_get_line(line, sizeof line)) {
            pdu_command(&s_pdu, line, now);
        }
    }
}

void Error_Handler(void)
{
    __disable_irq();
    /* Guvenli durum: CH1 kapali. Giris eFuse'u SHDN pull-up ile kendi basina calisir. */
    GPIOB->BSRR = (uint32_t)GPIO_PIN_5 << 16u;
    for (;;) {
    }
}
