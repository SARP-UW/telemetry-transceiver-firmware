#ifndef TELEMETRY_APP_UART_RX_H_
#define TELEMETRY_APP_UART_RX_H_
#include <stdint.h>
#include "stm32f4xx_hal.h"
#define UART_RX_BUF_SIZE 256

// Receives bytes from one UART (interrupts only) and gives them to the main loop in chunks. Chunk ends when the line goes quiet
//
// Double buffer. The interrupt fills one while the main loop reads the other. If the main loop has not read the last chunk yet, the new chunk is dropped
//
// CubeMX enables the UART and its global interrupt

class UartRx {
public:
    UartRx(UART_HandleTypeDef* huart);

    // Start receiving, call once (after CubeMX UART init)
    void start();

    // In main loop, copies a finished chunk into dst
    // Returns the number of bytes copied (or 0 if no chunk is ready)
    uint16_t read(uint8_t* dst, uint16_t max_size);

    static void dispatch_event(UART_HandleTypeDef* huart, uint16_t size);

private:
    void on_event(uint16_t size);
    void restart();

    UART_HandleTypeDef* huart_;

    uint8_t buf_[2][UART_RX_BUF_SIZE];
    volatile uint16_t size_[2];
    volatile uint8_t rx_idx_; // buffer being filled (the other one holds a finished chunk)
    volatile bool ready_; // true while a finished chunk is waiting
};

#endif // TELEMETRY_APP_UART_RX_H_