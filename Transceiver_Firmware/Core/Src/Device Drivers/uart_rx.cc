#include "uart_rx.h"
#include <string.h>

namespace {

constexpr int kMaxInstances = 4;
UartRx* g_instances[kMaxInstances] = {nullptr, nullptr, nullptr, nullptr};

} // namespace

UartRx::UartRx(UART_HandleTypeDef* huart) : huart_(huart)
{
    for (int i = 0; i < kMaxInstances; ++i) {
        if (g_instances[i] == nullptr) {
            g_instances[i] = this;
            break;
        }
    }
}

void UartRx::start()
{
    restart();
}

uint16_t UartRx::read(uint8_t* dst, uint16_t max_size)
{
    if (!ready_) return 0;

    uint8_t idx = rx_idx_ ^ 1; // finished chunk is in the buffer not being filled
    uint16_t n = size_[idx];
    if (n > max_size) n = max_size;
    memcpy(dst, buf_[idx], n);

    ready_ = false; // buffer is free again
    return n;
}

// Tell the HAL to receive into the current buffer until the line goes quiet
void UartRx::restart()
{
    HAL_UARTEx_ReceiveToIdle_IT(huart_, buf_[rx_idx_], UART_RX_BUF_SIZE);
}

// Interrupt
void UartRx::on_event(uint16_t size)
{
    if (size > 0 && !ready_) {
        size_[rx_idx_] = size;
        rx_idx_ = static_cast<uint8_t>(rx_idx_ ^ 1); // fill the other buffer next
        ready_ = true; // set last
    }
    restart();
}

void UartRx::dispatch_event(UART_HandleTypeDef* huart, uint16_t size)
{
    for (int i = 0; i < kMaxInstances; ++i) {
        UartRx* self = g_instances[i];
        if (self != nullptr && self->huart_ == huart) {
            self->on_event(size);
            return;
        }
    }
}

extern "C" void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef* huart, uint16_t size)
{
    UartRx::dispatch_event(huart, size);
}