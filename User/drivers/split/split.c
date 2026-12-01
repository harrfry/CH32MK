#include "split.h"
#include "ch32v20x.h"
#include "config.h"
#include <stdio.h>
#include <stdbool.h>
#include "split_side.h"
#include "gpio.h"
#include <string.h>

volatile key_packet_t rx_buffer[SPLIT_BUFFER_SIZE] = {0};
volatile key_packet_t tx_packet = {0};
volatile uint16_t rx_read_ptr = 0;
volatile key_packet_t tx_ring_buffer[SPLIT_BUFFER_SIZE] = {0};
volatile uint8_t tx_head = 0;
volatile uint8_t tx_tail = 0;

#ifdef SPLIT_TRANSPORT_SOFT_SERIAL
#ifndef SOFT_SERIAL_PIN
    #error "Soft serial requires SOFT_SERIAL_PIN to be defined"
#endif

const pin_t soft_serial_pin = SOFT_SERIAL_PIN;

#ifndef SOFT_SERIAL_BAUD
// pushing the baud any higher than this and things get weird and unreliable
#define SOFT_SERIAL_BAUD 57600 
#endif

#define SOFT_TICKS_PER_BIT  (SystemCoreClock / SOFT_SERIAL_BAUD)

static uint32_t soft_exti_line;
volatile bool soft_mode = 0; // 0 = RX / Idle, 1 = TX Active

volatile uint16_t soft_rx_write_ptr = 0;
volatile uint8_t soft_rx_state = 0; // 0=idle, 1=start, 2=data, 3=stop
volatile uint32_t soft_rx_word = 0;
volatile uint8_t soft_rx_bit_idx = 0;

volatile uint32_t soft_tx_word = 0;
volatile uint8_t soft_tx_bit_idx = 0;

static IRQn_Type soft_get_exti_irqn(uint8_t pin_idx) {
    if(pin_idx == 0) return EXTI0_IRQn;
    if(pin_idx == 1) return EXTI1_IRQn;
    if(pin_idx == 2) return EXTI2_IRQn;
    if(pin_idx == 3) return EXTI3_IRQn;
    if(pin_idx == 4) return EXTI4_IRQn;
    if(pin_idx <= 9) return EXTI9_5_IRQn;
    return EXTI15_10_IRQn;
}

static uint8_t soft_get_port_src(GPIO_TypeDef *port) {
    if (port == GPIOA) return GPIO_PortSourceGPIOA;
    if (port == GPIOB) return GPIO_PortSourceGPIOB;
    if (port == GPIOC) return GPIO_PortSourceGPIOC;
    return GPIO_PortSourceGPIOD;
}

#endif

void split_transport_init(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    //NVIC_InitTypeDef NVIC_InitStructure = {0};

    // Enable Clocks
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);

#ifdef TRANSPORT_USART2
    USART_InitTypeDef USART_InitStructure = {0};
    DMA_InitTypeDef DMA_InitStructure = {0};
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    // USART2 Pins: PA2 (TX), PA3 (RX)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    /*
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    */
    // USART Configuration
    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART2, &USART_InitStructure);

    /* // not needed
    // NVIC for IDLE Line Interrupt
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    */

    // --- DMA TX (Channel 7) ---
    DMA_DeInit(DMA1_Channel7);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)(&USART2->DATAR);
    DMA_InitStructure.DMA_MemoryBaseAddr     = (uint32_t)(&tx_packet);
    DMA_InitStructure.DMA_DIR                = DMA_DIR_PeripheralDST;
    DMA_InitStructure.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc          = DMA_MemoryInc_Enable; // must be enabled as the struct is 4 bytes long
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode               = DMA_Mode_Normal;
    DMA_InitStructure.DMA_Priority           = DMA_Priority_Medium;
    DMA_InitStructure.DMA_M2M                = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel7, &DMA_InitStructure);

    // --- DMA RX (Channel 6 - Circular) ---
    DMA_DeInit(DMA1_Channel6);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)(&USART2->DATAR);
    DMA_InitStructure.DMA_MemoryBaseAddr     = (uint32_t)rx_buffer;
    DMA_InitStructure.DMA_DIR                = DMA_DIR_PeripheralSRC;
    DMA_InitStructure.DMA_BufferSize         = SPLIT_BUFFER_SIZE * sizeof(key_packet_t);
    DMA_InitStructure.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc          = DMA_MemoryInc_Enable; // Enabled for ring buffer
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode               = DMA_Mode_Circular;
    DMA_InitStructure.DMA_Priority           = DMA_Priority_High;
    DMA_InitStructure.DMA_M2M                = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel6, &DMA_InitStructure);

    USART_DMACmd(USART2, USART_DMAReq_Tx | USART_DMAReq_Rx, ENABLE);
    DMA_Cmd(DMA1_Channel6, ENABLE);
    USART_HalfDuplexCmd(USART2, ENABLE);
    
    USART_Cmd(USART2, ENABLE);

#elif defined(TRANSPORT_USART1)
    USART_InitTypeDef USART_InitStructure = {0};
    DMA_InitTypeDef DMA_InitStructure = {0};
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

    // USART1 Pins: PA9 (TX), PA10 (RX)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // USART Configuration
    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &USART_InitStructure);

    /* not needed
    // NVIC for IDLE Line Interrupt
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    */

    // --- DMA TX (Channel 4) ---
    DMA_DeInit(DMA1_Channel4);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)(&USART1->DATAR);
    DMA_InitStructure.DMA_MemoryBaseAddr     = (uint32_t)(&tx_packet);
    DMA_InitStructure.DMA_DIR                = DMA_DIR_PeripheralDST;
    DMA_InitStructure.DMA_BufferSize         = sizeof(key_packet_t);
    DMA_InitStructure.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc          = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode               = DMA_Mode_Normal;
    DMA_InitStructure.DMA_Priority           = DMA_Priority_Medium;
    DMA_InitStructure.DMA_M2M                = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel4, &DMA_InitStructure);

    // --- DMA RX (Channel 5 - Circular) ---
    DMA_DeInit(DMA1_Channel5);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)(&USART1->DATAR);
    DMA_InitStructure.DMA_MemoryBaseAddr     = (uint32_t)rx_buffer;
    DMA_InitStructure.DMA_DIR                = DMA_DIR_PeripheralSRC;
    DMA_InitStructure.DMA_BufferSize         = SPLIT_BUFFER_SIZE * sizeof(key_packet_t);
    DMA_InitStructure.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc          = DMA_MemoryInc_Enable; // Enabled for ring buffer
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode               = DMA_Mode_Circular;
    DMA_InitStructure.DMA_Priority           = DMA_Priority_High;
    DMA_InitStructure.DMA_M2M                = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel5, &DMA_InitStructure);

    USART_DMACmd(USART1, USART_DMAReq_Tx | USART_DMAReq_Rx, ENABLE);
    DMA_Cmd(DMA1_Channel5, ENABLE);
    
    USART_Cmd(USART1, ENABLE);
#endif

#ifdef SPLIT_TRANSPORT_SOFT_SERIAL
// enable timer 2 to serve as both RX and TX timer

    uint8_t port_src = soft_get_port_src(soft_serial_pin.PORT);
    uint8_t pin_src = (uint8_t)__builtin_ctz(soft_serial_pin.PIN);
    soft_exti_line = (soft_serial_pin.PIN != 0) ? (uint32_t)soft_serial_pin.PIN : 0;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    GPIO_EnableClock(soft_serial_pin.PORT);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    GPIO_SetBits(soft_serial_pin.PORT, soft_serial_pin.PIN);
    GPIO_InitStructure.GPIO_Pin = soft_serial_pin.PIN;
    if(is_master()) {
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    } else {
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    }
    
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(soft_serial_pin.PORT, &GPIO_InitStructure);

    GPIO_EXTILineConfig(port_src, pin_src);

    EXTI_InitTypeDef EXTI_InitStructure = {0};
    EXTI_InitStructure.EXTI_Line = soft_exti_line;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);


    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure = {0};
    TIM_TimeBaseInitStructure.TIM_Period = SOFT_TICKS_PER_BIT - 1;
    TIM_TimeBaseInitStructure.TIM_Prescaler = 0;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);

    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);


    NVIC_InitTypeDef NVIC_InitStructure = {0};
    NVIC_InitStructure.NVIC_IRQChannel = soft_get_exti_irqn(pin_src);
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

#endif
}


uint16_t usart_rx_available(void) {
    uint16_t rx_write_ptr = 0;
    #ifdef TRANSPORT_USART2
    uint16_t current_byte_idx = (SPLIT_BUFFER_SIZE * sizeof(key_packet_t)) - DMA_GetCurrDataCounter(DMA1_Channel6);
    rx_write_ptr = current_byte_idx / sizeof(key_packet_t);

    #endif
    #ifdef TRANSPORT_USART1
    uint16_t current_byte_idx = (SPLIT_BUFFER_SIZE * sizeof(key_packet_t)) - DMA_GetCurrDataCounter(DMA1_Channel5);
    rx_write_ptr = current_byte_idx / sizeof(key_packet_t);
    #endif
    #ifdef SPLIT_TRANSPORT_SOFT_SERIAL
    rx_write_ptr = soft_rx_write_ptr;
    #endif
    if(rx_write_ptr >= rx_read_ptr) {
        return rx_write_ptr - rx_read_ptr;
    } else {
        return (SPLIT_BUFFER_SIZE - rx_read_ptr) + rx_write_ptr;
    }
    
}

key_packet_t usart_rx_read(void) {
    if(usart_rx_available() == 0) return (key_packet_t){.row = 0, .col = 0, .state = 3, .checksum = 0};
    key_packet_t packet = rx_buffer[rx_read_ptr];

    rx_read_ptr = (rx_read_ptr + 1) % SPLIT_BUFFER_SIZE;

    return packet;
}

void usart_tx_send(uint8_t row, uint8_t col, uint8_t state) {
    uint8_t next_head = (tx_head + 1) % SPLIT_BUFFER_SIZE;
    if(next_head == tx_tail) {
        return;
    }

    tx_ring_buffer[tx_head].state = state;
    tx_ring_buffer[tx_head].row = row;
    tx_ring_buffer[tx_head].col = col;
    tx_ring_buffer[tx_head].checksum = state ^ row ^ col;
    tx_head = next_head;
}

void process_tx_queue(void) {
    #ifdef TRANSPORT_USART2
    if(DMA_GetCurrDataCounter(DMA1_Channel7) == 0) {
        if(tx_head != tx_tail) {
            DMA_Cmd(DMA1_Channel7, DISABLE);
            tx_packet = tx_ring_buffer[tx_tail];
            tx_tail = (tx_tail + 1) % SPLIT_BUFFER_SIZE;

            DMA_SetCurrDataCounter(DMA1_Channel7, sizeof(key_packet_t));
            DMA1_Channel7->MADDR = (uint32_t)&tx_packet;
            DMA_Cmd(DMA1_Channel7, ENABLE);
        }
    }
    #endif
    #ifdef TRANSPORT_USART1
    if(DMA_GetCurrDataCounter(DMA1_Channel4) == 0) {
        if(tx_head != tx_tail) {
            DMA_Cmd(DMA1_Channel4, DISABLE);
            tx_packet = tx_ring_buffer[tx_tail];
            tx_tail = (tx_tail + 1) % SPLIT_BUFFER_SIZE;

            DMA_SetCurrDataCounter(DMA1_Channel4, sizeof(key_packet_t));
            DMA1_Channel4->MADDR = (uint32_t)&tx_packet;
            DMA_Cmd(DMA1_Channel4, ENABLE);
        }
    }
    #endif
    #ifdef SPLIT_TRANSPORT_SOFT_SERIAL
    if(soft_mode == 0 && soft_rx_state == 0 && tx_head != tx_tail) {
        tx_packet = tx_ring_buffer[tx_tail];
        tx_tail = (tx_tail + 1) % SPLIT_BUFFER_SIZE;

        uint32_t packed = 0;
        memcpy(&packed, (const void*)&tx_packet, sizeof(uint32_t));

        __disable_irq();
        EXTI->INTENR &= ~soft_exti_line;
        soft_tx_word = packed;
        soft_mode = 1;

        soft_tx_bit_idx = 0;

        TIM_SetCounter(TIM2, 0);
        TIM_SetAutoreload(TIM2, SOFT_TICKS_PER_BIT - 1);
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
        TIM_Cmd(TIM2, ENABLE);
        __enable_irq();
    }
    #endif
    return;
}

void split_housekeeping_task(volatile bool matrix_debounced[MATRIX_ROWS][MATRIX_COLS], bool is_master) {
    if(is_master) {
        key_packet_t packet = usart_rx_read();
        if(packet.state == 3) return;
        uint8_t checksum = packet.row ^ packet.col ^ packet.state;
        if(packet.checksum == checksum) {
            matrix_debounced[packet.row + remote_row_offset][packet.col + remote_col_offset] = (packet.state == 1);
        }
        
    } else {
        process_tx_queue();
    }
}

void slave_process_matrix(volatile bool matrix_debounced[MATRIX_ROWS][MATRIX_COLS], bool matrix_previous[MATRIX_ROWS][MATRIX_COLS]) {
    for(uint8_t r = 0; r < MATRIX_ROWS_PER_HALF; r++) {
        uint8_t ridx = r + local_row_offset;

        for(uint8_t c = 0; c < MATRIX_COLS_PER_HALF; c++) {
            uint8_t cidx = c + local_col_offset;
            if(matrix_debounced[ridx][cidx] != matrix_previous[ridx][cidx]) {
                usart_tx_send(r, c, matrix_debounced[ridx][cidx] ? 1U : 0U);
                matrix_previous[ridx][cidx] = matrix_debounced[ridx][cidx];
            }

        }

    }
}


#ifdef SPLIT_TRANSPORT_SOFT_SERIAL


void TIM2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void TIM2_IRQHandler(void) {
    if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);

        // TX Mode 34 BIT Frame 32 bits + START and STOP bit

        if(soft_mode == 1) {
            if(soft_tx_bit_idx == 0) {
                // this is the start bit, which must be pulled low to trigger the falling
                // interrupt on the receiver
                GPIO_ResetBits(soft_serial_pin.PORT, soft_serial_pin.PIN);
            } else if (soft_tx_bit_idx <= 32) {
                // 32 Data Bits LSB first

                if((soft_tx_word >> (soft_tx_bit_idx - 1) & 1UL)) {
                    // if 1, then set high
                    GPIO_SetBits(soft_serial_pin.PORT, soft_serial_pin.PIN);
                } else {
                    GPIO_ResetBits(soft_serial_pin.PORT, soft_serial_pin.PIN);
                }

            } else if (soft_tx_bit_idx == 33) {
                // this is the stop bit, which must be pulled high
                GPIO_SetBits(soft_serial_pin.PORT, soft_serial_pin.PIN);
            } else {
                TIM_Cmd(TIM2, DISABLE);
                soft_mode = 0;
                EXTI_ClearITPendingBit(soft_exti_line);
                EXTI->INTENR |= soft_exti_line;
                return;
            }
            soft_tx_bit_idx++;
            return;
        }


        // RX Mode - 34 bit frame
        uint8_t pin = GPIO_ReadInputDataBit(soft_serial_pin.PORT, soft_serial_pin.PIN);

        if(soft_rx_state == 1) {
            if(pin == Bit_RESET) {
                TIM_SetAutoreload(TIM2, SOFT_TICKS_PER_BIT - 1);
                soft_rx_state = 2;
            } else {
                TIM_Cmd(TIM2, DISABLE);
                soft_rx_state = 0;
                EXTI_ClearITPendingBit(soft_exti_line);
                EXTI->INTENR |= soft_exti_line;
            }
        } else if (soft_rx_state == 2) {
            if(pin == Bit_SET) {
                soft_rx_word |= (1UL << soft_rx_bit_idx);
            }
            soft_rx_bit_idx++;
            if(soft_rx_bit_idx >= 32) {
                soft_rx_state = 3;
            }
        } else if (soft_rx_state == 3) {
            if(pin == Bit_SET) {
                uint16_t next_write = (soft_rx_write_ptr + 1) % SPLIT_BUFFER_SIZE;
                if(next_write != rx_read_ptr) {
                    key_packet_t packet;
                    uint32_t word_copy = soft_rx_word;
                    memcpy(&packet, &word_copy, sizeof(key_packet_t));
                    rx_buffer[soft_rx_write_ptr] = packet;
                    soft_rx_write_ptr = next_write;
                }
            }

            TIM_Cmd(TIM2, DISABLE);
            soft_rx_state = 0;
            EXTI_ClearITPendingBit(soft_exti_line);
            EXTI->INTENR |= soft_exti_line;
        }
    }
}


static inline void soft_serial_exti_handler(void) {
    if (EXTI_GetITStatus(soft_exti_line) != RESET) {
        EXTI_ClearITPendingBit(soft_exti_line);
        EXTI->INTENR &= ~soft_exti_line;

        soft_rx_state   = 1;
        soft_rx_word    = 0;
        soft_rx_bit_idx = 0;

        TIM_SetCounter(TIM2, 0);
        TIM_SetAutoreload(TIM2, (SOFT_TICKS_PER_BIT / 2));
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
        TIM_Cmd(TIM2, ENABLE);
    }
}



void EXTI0_IRQHandler(void)     __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI1_IRQHandler(void)     __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI2_IRQHandler(void)     __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI3_IRQHandler(void)     __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI4_IRQHandler(void)     __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI9_5_IRQHandler(void)   __attribute__((interrupt("WCH-Interrupt-fast")));
void EXTI15_10_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

void EXTI0_IRQHandler(void)     { soft_serial_exti_handler(); }
void EXTI1_IRQHandler(void)     { soft_serial_exti_handler(); }
void EXTI2_IRQHandler(void)     { soft_serial_exti_handler(); }
void EXTI3_IRQHandler(void)     { soft_serial_exti_handler(); }
void EXTI4_IRQHandler(void)     { soft_serial_exti_handler(); }
void EXTI9_5_IRQHandler(void)   { soft_serial_exti_handler(); }
void EXTI15_10_IRQHandler(void) { soft_serial_exti_handler(); }
#endif


