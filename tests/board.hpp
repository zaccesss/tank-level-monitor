#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

extern "C" {
#include <avr_adc.h>
#include <avr_ioport.h>
#include <avr_uart.h>
#include <sim_avr.h>
}

// a simulated ATmega164P with a knob, two buttons, two LEDs, one digit and a PC
class Board {
public:
    static constexpr double cycles_per_ms = 20000;

    explicit Board(const char *hex, int percent) {
        std::vector<uint8_t> code = read_hex(hex);
        avr_ = avr_make_mcu_by_name("atmega164p");
        if (!avr_) {
            std::printf("this simavr has no ATmega164P\n");
            std::exit(2);
        }
        avr_init(avr_);
        avr_loadcode(avr_, code.data(), static_cast<uint32_t>(code.size()), 0);
        avr_->frequency = 20000000;
        avr_->vcc = avr_->avcc = avr_->aref = 5000;
        avr_->log = LOG_ERROR;

        // simavr prints the serial line by itself unless it is told not to
        uint32_t flags = 0;
        avr_ioctl(avr_, AVR_IOCTL_UART_GET_FLAGS('0'), &flags);
        flags &= ~AVR_UART_FLAG_STDIO;
        avr_ioctl(avr_, AVR_IOCTL_UART_SET_FLAGS('0'), &flags);
        avr_irq_register_notify(avr_io_getirq(avr_, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_OUTPUT), sent, this);

        button(test_button, false);
        button(alarm_button, false);
        level(percent);
    }

    ~Board() { avr_terminate(avr_); }
    Board(const Board &) = delete;
    Board &operator=(const Board &) = delete;

    static constexpr int test_button = 2;
    static constexpr int alarm_button = 3;

    // the lowest sensor reading that rounds to this percentage, plus half a step to stay clear of the edge
    static int reading(int percent) { return percent == 100 ? 1023 : (percent * 1023 + 99) / 100; }

    void level(int percent) { sensor(reading(percent)); }

    // sets the voltage that gives this 10 bit reading
    void sensor(int value) {
        const uint32_t millivolts = static_cast<uint32_t>((value * 5000 + 1022) / 1023);
        avr_raise_irq(avr_io_getirq(avr_, AVR_IOCTL_ADC_GETIRQ, ADC_IRQ_ADC2), millivolts);
    }

    // low when pressed
    void button(int pin, bool pressed) {
        avr_raise_irq(avr_io_getirq(avr_, AVR_IOCTL_IOPORT_GETIRQ('D'), pin), !pressed);
    }

    void press(int pin) {
        button(pin, true);
        run_ms(60);
        button(pin, false);
    }

    void type(char c) {
        avr_raise_irq(avr_io_getirq(avr_, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_INPUT), static_cast<uint8_t>(c));
    }

    void run_ms(double ms) {
        const avr_cycle_count_t end = avr_->cycle + static_cast<avr_cycle_count_t>(ms * cycles_per_ms);
        while (avr_->cycle < end) {
            step();
        }
    }

    // milliseconds until the condition holds or the limit passes
    template <typename Condition> double wait(Condition holds, double limit) {
        const double begin = now();
        while (!holds() && now() - begin < limit) {
            step();
        }
        return now() - begin;
    }

    double now() const { return static_cast<double>(avr_->cycle) / cycles_per_ms; }

    bool alarm() { return port('B') >> 3 & 1; }

    // -1 when the pin is off the timer and held low
    int pump() {
        if (avr_->data[0x80] & 0x80) {           // TCCR1A, COM1A1
            return avr_->data[0x88];             // OCR1A
        }
        return port('D') >> 5 & 1 ? 256 : -1;
    }

    uint8_t segments() { return port('C'); }

    // every line since the last call
    std::vector<std::string> lines() {
        std::vector<std::string> out;
        out.swap(lines_);
        return out;
    }
    const std::vector<double> &line_times() const { return times_; }

private:
    static std::vector<uint8_t> read_hex(const char *path) {
        std::ifstream file(path);
        std::vector<uint8_t> code;
        for (std::string line; std::getline(file, line) && line.size() >= 11 && line[0] == ':';) {
            const auto byte = [&line](size_t i) {
                return static_cast<uint8_t>(std::stoi(line.substr(1 + i * 2, 2), nullptr, 16));
            };
            const size_t count = byte(0);
            const size_t start = static_cast<size_t>(byte(1)) << 8 | byte(2);
            if (byte(3) != 0) {
                continue;
            }
            if (code.size() < start + count) {
                code.resize(start + count, 0xFF);
            }
            for (size_t i = 0; i < count; i++) {
                code[start + i] = byte(4 + i);
            }
        }
        if (code.empty()) {
            std::printf("cannot read %s\n", path);
            std::exit(2);
        }
        return code;
    }

    uint8_t port(char name) {
        avr_ioport_state_t state;
        avr_ioctl(avr_, AVR_IOCTL_IOPORT_GETSTATE(name), &state);
        return static_cast<uint8_t>(state.port);
    }

    void step() {
        const int state = avr_run(avr_);
        if (state == cpu_Done || state == cpu_Crashed) {
            std::printf("the simulated chip stopped\n");
            std::exit(2);
        }
    }

    static void sent(avr_irq_t *, uint32_t value, void *self) {
        auto *board = static_cast<Board *>(self);
        const char c = static_cast<char>(value);
        if (c == '\n') {
            board->lines_.push_back(board->line_);
            board->times_.push_back(board->now());
            board->line_.clear();
        } else if (c != '\r') {
            board->line_ += c;
        }
    }

    avr_t *avr_ = nullptr;
    std::string line_;
    std::vector<std::string> lines_;
    std::vector<double> times_;
};
