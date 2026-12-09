/**
 * @file pdu_board.h
 * @brief NUCLEO-F401RE <-> PDU v1 (J3) baglantisi ve HAL surucusu.
 *
 * Pin eslemesi (UM1724 Tablo 16, NUCLEO-F401RE Arduino konnektorleri):
 *   J3-1 +3V3      -> CN6-4 +3V3
 *   J3-2 MCU_IN_EN -> D2  PA10  cikis, push-pull (yuksek = giris eFuse acik)
 *   J3-3 IN_FLT    -> D3  PB3   giris (kartta 10k pull-up; dusuk = hata)
 *   J3-4 IN_IMON   -> A0  PA0   ADC1_IN0
 *   J3-5 MCU_CH1_EN-> D4  PB5   cikis, push-pull (yuksek = CH1 acik)
 *   J3-6 CH1_FLT   -> D5  PB4   giris (kartta 10k pull-up; dusuk = hata)
 *   J3-7 CH1_IMON  -> A1  PA1   ADC1_IN1
 *   J3-8 MCU_VBUS  -> A2  PA4   ADC1_IN4 (bara / 21; 3.3 V = 69.3 V)
 *   J3-9 GND       -> CN6-6 GND
 *   J3-10 GND      -> CN6-7 GND
 * Telemetri: USART2 (PA2/PA3) -> ST-LINK sanal COM portu, 115200 8N1.
 * Not: PB3/PB4 resetten sonra JTAG pinleridir; SWD (PA13/PA14) etkilenmez.
 */
#ifndef PDU_BOARD_H
#define PDU_BOARD_H

#include "pdu_core.h"
#include "main.h"
#include "stm32f4xx_hal.h"

extern ADC_HandleTypeDef hadc1;
extern UART_HandleTypeDef huart2;

/** GPIO/ADC/UART'i baslatir, pdu_io_t dondurur. Cikislar guvenli seviyeyle baslar. */
const pdu_io_t *pdu_board_init(void);
/** UART'tan tam bir satir geldiyse kopyalar ve true dondurur. */
bool pdu_board_get_line(char *dst, size_t len);
/** Durum LED'i (LD2, PA5). */
void pdu_board_led(bool on);

#endif
