#pragma once

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/core/time.h"
#include "esphome/components/spi/spi.h"
#include "esphome/components/display/display.h"

namespace esphome::digitus16 {

class Digitus16Display;

using digitus16_writer_t = display::DisplayWriter<Digitus16Display>;

// Digitus16 is a 16-segment RGB LED display (17.78 mm x 27.94 mm) built from
// SK9822 addressable LEDs. Multiple digits are chained as a single SK9822 strip
// and driven over SPI (CLK + MOSI, no CS).
//
// Segment naming and layout:
//
//   a a a b b b
//  h k   m   n c
//  h  k  m  n  c
//  h   k m n   c
//   u u u p p p
//  g   t s r   d
//  g  t  s  r  d
//  g t   s   r d
//   f f f e e e
//
// Physical wiring order (SK9822 chain): E-F-D-R-S-T-G-P-U-C-N-M-K-H-B-A
// Font bit order (LSB = a): a-b-c-d-e-f-g-h-k-m-n-p-r-s-t-u
class Digitus16Display : public PollingComponent,
                         public spi::SPIDevice<spi::BIT_ORDER_MSB_FIRST, spi::CLOCK_POLARITY_LOW,
                                               spi::CLOCK_PHASE_LEADING, spi::DATA_RATE_4MHZ> {
 public:
  explicit Digitus16Display(uint8_t num_digits);

  void setup() override;
  void update() override;
  void dump_config() override;
  float get_setup_priority() const override;

  // Set a single character at the given digit position.
  // Position 0 is the first digit in the SPI chain.
  void set_char(uint8_t pos, char ch);

  // Set the global foreground color (used for lit segments).
  // Also applies to all per-digit fg colors immediately.
  void set_fg_color(uint8_t r, uint8_t g, uint8_t b);

  // Set the global background color (used for unlit segments).
  // Also applies to all per-digit bg colors immediately.
  void set_bg_color(uint8_t r, uint8_t g, uint8_t b);

  // Override the foreground color for a single digit.
  void set_digit_fg_color(uint8_t pos, uint8_t r, uint8_t g, uint8_t b);

  // Override the background color for a single digit.
  void set_digit_bg_color(uint8_t pos, uint8_t r, uint8_t g, uint8_t b);

  // SK9822 brightness level (0–31). Values above 15 reduce LED lifetime.
  void set_brightness(uint8_t brightness);

  // Reverse the SPI output order so that position 0 maps to the last digit in
  // the physical SK9822 chain (i.e. the leftmost digit when the chain enters
  // from the right, as on the blonkenclick board).
  void set_reverse(bool reverse) { this->reverse_ = reverse; }

  /// Print a string starting at digit position pos.
  /// Returns the number of characters written.
  uint8_t print(uint8_t pos, const char *str);
  /// Print a string starting at digit position 0.
  uint8_t print(const char *str);

  /// Evaluate the printf-format and print the result at the given position.
  uint8_t printf(uint8_t pos, const char *format, ...) __attribute__((format(printf, 3, 4)));
  /// Evaluate the printf-format and print the result at position 0.
  uint8_t printf(const char *format, ...) __attribute__((format(printf, 2, 3)));

  /// Evaluate the strftime-format and print the result at the given position.
  uint8_t strftime(uint8_t pos, const char *format, ESPTime time) __attribute__((format(strftime, 3, 0)));
  /// Evaluate the strftime-format and print the result at position 0.
  uint8_t strftime(const char *format, ESPTime time) __attribute__((format(strftime, 2, 0)));

  void set_writer(digitus16_writer_t &&writer);

 protected:
  void display_();
  void clear_();

  // Convert an ASCII character to a 16-bit bitmask in physical wiring order.
  static uint16_t char_to_wiring_bits_(char ch);

  struct Color {
    uint8_t r;
    uint8_t g;
    uint8_t b;
  };

  struct DigitState {
    uint16_t segments;  // bitmask in physical SK9822 wiring order
    Color fg_color;
    Color bg_color;
  };

  uint8_t num_digits_;
  uint8_t brightness_{2};
  bool reverse_{false};
  Color global_fg_{20, 20, 20};  // dim white default
  Color global_bg_{0, 0, 0};     // off default

  DigitState *digits_{nullptr};
  digitus16_writer_t writer_{};
};

}  // namespace esphome::digitus16
