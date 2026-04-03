#include "digitus16.h"

#include <cstdio>
#include <cstring>

#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome::digitus16 {

static const char *const TAG = "digitus16";

// Font bit order (bit 0 = segment a, bit 15 = segment u):
//   Segments: a  b  c  d  e  f  g  h  k  m  n  p  r  s  t  u
//   Bits:     0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15
//
// Values for printable ASCII characters 0x20 (' ') through 0x7E ('~').
// Based on the digitus16 reference font from the standalone Python package.
constexpr uint16_t DIGITUS16_ASCII_TO_RAW[95] PROGMEM = {
    0b0000000000000000,  // ' ', ord 0x20
    0b0000000000001100,  // '!', ord 0x21
    0b0000001000000100,  // '"', ord 0x22
    0b1010101000111100,  // '#', ord 0x23
    0b1010101010111011,  // '$', ord 0x24
    0b1110111010011001,  // '%', ord 0x25
    0b1001001101110001,  // '&', ord 0x26
    0b0000001000000000,  // '\'', ord 0x27
    0b0001010000000000,  // '(', ord 0x28
    0b0100000100000000,  // ')', ord 0x29
    0b1111111100000000,  // '*', ord 0x2A
    0b1010101000000000,  // '+', ord 0x2B
    0b0100000000000000,  // ',', ord 0x2C
    0b1000100000000000,  // '-', ord 0x2D
    0b0000000000100000,  // '.', ord 0x2E
    0b0100010000000000,  // '/', ord 0x2F
    0b0100010011111111,  // '0', ord 0x30
    0b0000010000001100,  // '1', ord 0x31
    0b1000100001110111,  // '2', ord 0x32
    0b0000100000111111,  // '3', ord 0x33
    0b1000100010001100,  // '4', ord 0x34
    0b1001000010110011,  // '5', ord 0x35
    0b1000100011111011,  // '6', ord 0x36
    0b0000000000001111,  // '7', ord 0x37
    0b1000100011111111,  // '8', ord 0x38
    0b1000100010111111,  // '9', ord 0x39
    0b0010001000000000,  // ':', ord 0x3A
    0b0100001000000000,  // ';', ord 0x3B
    0b1001010000000000,  // '<', ord 0x3C
    0b1000100000110000,  // '=', ord 0x3D
    0b0100100100000000,  // '>', ord 0x3E
    0b0010100000000111,  // '?', ord 0x3F
    0b0000101011110111,  // '@', ord 0x40
    0b1000100011001111,  // 'A', ord 0x41
    0b0010101000111111,  // 'B', ord 0x42
    0b0000000011110011,  // 'C', ord 0x43
    0b0010001000111111,  // 'D', ord 0x44
    0b1000000011110011,  // 'E', ord 0x45
    0b1000000011000011,  // 'F', ord 0x46
    0b0000100011111011,  // 'G', ord 0x47
    0b1000100011001100,  // 'H', ord 0x48
    0b0010001000110011,  // 'I', ord 0x49
    0b0000000001111100,  // 'J', ord 0x4A
    0b1001010011000000,  // 'K', ord 0x4B
    0b0000000011110000,  // 'L', ord 0x4C
    0b0000010111001100,  // 'M', ord 0x4D
    0b0001000111001100,  // 'N', ord 0x4E
    0b0000000011111111,  // 'O', ord 0x4F
    0b1000100011000111,  // 'P', ord 0x50
    0b0001000011111111,  // 'Q', ord 0x51
    0b1001100011000111,  // 'R', ord 0x52
    0b1000100010111011,  // 'S', ord 0x53
    0b0010001000000011,  // 'T', ord 0x54
    0b0000000011111100,  // 'U', ord 0x55
    0b0100010011000000,  // 'V', ord 0x56
    0b0101000011001100,  // 'W', ord 0x57
    0b0101010100000000,  // 'X', ord 0x58
    0b1000100010111100,  // 'Y', ord 0x59
    0b0100010000110011,  // 'Z', ord 0x5A
    0b0010001000010010,  // '[', ord 0x5B
    0b0001000100000000,  // '\\', ord 0x5C
    0b0010001000100001,  // ']', ord 0x5D
    0b0101000000000000,  // '^', ord 0x5E
    0b0000000000110000,  // '_', ord 0x5F
    0b0000000100000000,  // '`', ord 0x60
    0b1010000001110000,  // 'a', ord 0x61
    0b1010000011100000,  // 'b', ord 0x62
    0b1000000001100000,  // 'c', ord 0x63
    0b0010100000011100,  // 'd', ord 0x64
    0b1100000001100000,  // 'e', ord 0x65
    0b1010101000000010,  // 'f', ord 0x66
    0b1010001010100001,  // 'g', ord 0x67
    0b1010000011000000,  // 'h', ord 0x68
    0b0010000000000000,  // 'i', ord 0x69
    0b0010001001100000,  // 'j', ord 0x6A
    0b0011011000000000,  // 'k', ord 0x6B
    0b0000000011000000,  // 'l', ord 0x6C
    0b1010100001001000,  // 'm', ord 0x6D
    0b1010000001000000,  // 'n', ord 0x6E
    0b1010000001100000,  // 'o', ord 0x6F
    0b1000001011000001,  // 'p', ord 0x70
    0b1010001010000001,  // 'q', ord 0x71
    0b1000000001000000,  // 'r', ord 0x72
    0b1010000010100001,  // 's', ord 0x73
    0b1000000011100000,  // 't', ord 0x74
    0b0010000001100000,  // 'u', ord 0x75
    0b0100000001000000,  // 'v', ord 0x76
    0b0101000001001000,  // 'w', ord 0x77
    0b0101010100000000,  // 'x', ord 0x78
    0b0000101000011100,  // 'y', ord 0x79
    0b1100000000100000,  // 'z', ord 0x7A
    0b1010001000010010,  // '{', ord 0x7B
    0b0010001000000000,  // '|', ord 0x7C
    0b0010101000100001,  // '}', ord 0x7D
    0b1100110000000000,  // '~', ord 0x7E
};

// Mapping from font bit position to physical LED index in wiring order.
//
// Font order:  a  b  c  d  e  f  g  h  k  m  n  p  r  s  t  u
// Font bit:    0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15
//
// Wiring order (physical LED index 0–15):
//   index:     0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15
//   segment:   e  f  d  r  s  t  g  p  u  c  n  m  k  h  b  a
//
// So for font bit i, the LED physical index is FONT_TO_LED[i].
constexpr uint8_t DIGITUS16_FONT_TO_LED[16] = {
    15,  // bit 0 (a) → LED 15
    14,  // bit 1 (b) → LED 14
    9,   // bit 2 (c) → LED 9
    2,   // bit 3 (d) → LED 2
    0,   // bit 4 (e) → LED 0
    1,   // bit 5 (f) → LED 1
    6,   // bit 6 (g) → LED 6
    13,  // bit 7 (h) → LED 13
    12,  // bit 8 (k) → LED 12
    11,  // bit 9 (m) → LED 11
    10,  // bit 10 (n) → LED 10
    7,   // bit 11 (p) → LED 7
    3,   // bit 12 (r) → LED 3
    4,   // bit 13 (s) → LED 4
    5,   // bit 14 (t) → LED 5
    8,   // bit 15 (u) → LED 8
};

// -- Digitus16Display implementation --

Digitus16Display::Digitus16Display(uint8_t num_digits) : num_digits_(num_digits) {}

float Digitus16Display::get_setup_priority() const { return setup_priority::PROCESSOR; }

void Digitus16Display::setup() {
  this->spi_setup();

  this->digits_ = new DigitState[this->num_digits_];  // NOLINT(cppcoreguidelines-owning-memory)
  for (uint8_t i = 0; i < this->num_digits_; i++) {
    this->digits_[i].segments = 0;
    this->digits_[i].fg_color = this->global_fg_;
    this->digits_[i].bg_color = this->global_bg_;
  }
}

void Digitus16Display::dump_config() {
  ESP_LOGCONFIG(TAG,
                "Digitus16:\n"
                "  Number of Digits: %u\n"
                "  Brightness: %u\n"
                "  Reverse: %s",
                this->num_digits_, this->brightness_, YESNO(this->reverse_));
  LOG_UPDATE_INTERVAL(this);
}

void Digitus16Display::update() {
  this->clear_();
  if (this->writer_.has_value())
    (*this->writer_)(*this);
  this->display_();
}

void Digitus16Display::clear_() {
  for (uint8_t i = 0; i < this->num_digits_; i++)
    this->digits_[i].segments = 0;
}

void Digitus16Display::display_() {
  this->enable();

  // SK9822 start frame: 4 bytes of 0x00
  const uint8_t start_frame[4] = {0x00, 0x00, 0x00, 0x00};
  this->write_array(start_frame, 4);

  // LED frames: 4 bytes per LED (brightness byte, blue, green, red)
  // When reverse_ is set the digits are sent in descending index order so that
  // logical position 0 maps to the last SK9822 in the chain (physically the
  // leftmost digit when the chain enters from the right).
  uint8_t led_frame[4];
  led_frame[0] = 0xE0 | this->brightness_;  // 0b11100000 | 5-bit brightness
  for (uint8_t d = 0; d < this->num_digits_; d++) {
    const uint8_t phys = this->reverse_ ? (this->num_digits_ - 1 - d) : d;
    for (uint8_t i = 0; i < 16; i++) {
      const bool seg_on = (this->digits_[phys].segments >> i) & 1;
      const Color &c = seg_on ? this->digits_[phys].fg_color : this->digits_[phys].bg_color;
      led_frame[1] = c.b;  // SK9822 byte order within frame: B, G, R
      led_frame[2] = c.g;
      led_frame[3] = c.r;
      this->write_array(led_frame, 4);
    }
  }

  // SK9822 end frame: needs at least ceil(num_leds / 2) clock pulses, i.e.
  // ceil(num_digits * 16 / 16) = num_digits bytes. Use at least 4 bytes.
  const uint8_t end_bytes = this->num_digits_ < 4 ? 4 : this->num_digits_;
  for (uint8_t i = 0; i < end_bytes; i++)
    this->write_byte(0xFF);

  this->disable();
}

uint16_t Digitus16Display::char_to_wiring_bits_(char ch) {
  if (ch < ' ' || ch > '~')
    return 0;
  const uint16_t font_bits = progmem_read_uint16(&DIGITUS16_ASCII_TO_RAW[static_cast<uint8_t>(ch) - ' ']);
  uint16_t wiring_bits = 0;
  for (uint8_t i = 0; i < 16; i++) {
    if (font_bits & (1u << i))
      wiring_bits |= (1u << DIGITUS16_FONT_TO_LED[i]);
  }
  return wiring_bits;
}

void Digitus16Display::set_char(uint8_t pos, char ch) {
  if (pos >= this->num_digits_)
    return;
  this->digits_[pos].segments = this->char_to_wiring_bits_(ch);
  if (ch < ' ' || ch > '~')
    ESP_LOGW(TAG, "Character '%c' (0x%02X) has no digitus16 representation", ch, static_cast<uint8_t>(ch));
}

uint8_t Digitus16Display::print(uint8_t start_pos, const char *str) {
  uint8_t pos = start_pos;
  for (; *str != '\0'; str++) {
    if (pos >= this->num_digits_) {
      ESP_LOGE(TAG, "String is too long for the display!");
      break;
    }
    if (*str < ' ' || *str > '~')
      ESP_LOGW(TAG, "Character '%c' (0x%02X) has no digitus16 representation", *str, static_cast<uint8_t>(*str));
    this->digits_[pos].segments = this->char_to_wiring_bits_(*str);
    pos++;
  }
  return pos - start_pos;
}

uint8_t Digitus16Display::print(const char *str) { return this->print(0, str); }

uint8_t Digitus16Display::printf(uint8_t pos, const char *format, ...) {
  va_list arg;
  va_start(arg, format);
  char buffer[64];
  int ret = vsnprintf(buffer, sizeof(buffer), format, arg);
  va_end(arg);
  if (ret > 0)
    return this->print(pos, buffer);
  return 0;
}

uint8_t Digitus16Display::printf(const char *format, ...) {
  va_list arg;
  va_start(arg, format);
  char buffer[64];
  int ret = vsnprintf(buffer, sizeof(buffer), format, arg);
  va_end(arg);
  if (ret > 0)
    return this->print(buffer);
  return 0;
}

uint8_t Digitus16Display::strftime(uint8_t pos, const char *format, ESPTime time) {
  char buffer[64];
  size_t ret = time.strftime(buffer, sizeof(buffer), format);
  if (ret > 0)
    return this->print(pos, buffer);
  return 0;
}

uint8_t Digitus16Display::strftime(const char *format, ESPTime time) { return this->strftime(0, format, time); }

void Digitus16Display::set_writer(digitus16_writer_t &&writer) { this->writer_ = std::move(writer); }

void Digitus16Display::set_brightness(uint8_t brightness) {
  if (brightness > 31) {
    ESP_LOGW(TAG, "Brightness %u out of range, clamping to 31", brightness);
    brightness = 31;
  }
  if (brightness > 15)
    ESP_LOGW(TAG, "Brightness %u > 15 reduces LED lifetime", brightness);
  this->brightness_ = brightness;
}

void Digitus16Display::set_fg_color(uint8_t r, uint8_t g, uint8_t b) {
  this->global_fg_ = {r, g, b};
  if (this->digits_ == nullptr)
    return;
  for (uint8_t i = 0; i < this->num_digits_; i++)
    this->digits_[i].fg_color = this->global_fg_;
}

void Digitus16Display::set_bg_color(uint8_t r, uint8_t g, uint8_t b) {
  this->global_bg_ = {r, g, b};
  if (this->digits_ == nullptr)
    return;
  for (uint8_t i = 0; i < this->num_digits_; i++)
    this->digits_[i].bg_color = this->global_bg_;
}

void Digitus16Display::set_digit_fg_color(uint8_t pos, uint8_t r, uint8_t g, uint8_t b) {
  if (pos >= this->num_digits_)
    return;
  this->digits_[pos].fg_color = {r, g, b};
}

void Digitus16Display::set_digit_bg_color(uint8_t pos, uint8_t r, uint8_t g, uint8_t b) {
  if (pos >= this->num_digits_)
    return;
  this->digits_[pos].bg_color = {r, g, b};
}

}  // namespace esphome::digitus16
