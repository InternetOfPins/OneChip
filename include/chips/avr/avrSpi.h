#pragma once
#include <stdint.h>
#include <avr/io.h>
#include <hapi/hapi.h>
#include <oneBus/spi.h>
#include <chips/avr/avrChipAlias.h>

namespace hw::avr {

  // PORTB bit of each SPI pin
  template<uint8_t Ss, uint8_t Mosi, uint8_t Miso, uint8_t Sck>
  struct AvrSpiPins { static constexpr uint8_t ss = Ss, mosi = Mosi, miso = Miso, sck = Sck; };

  namespace mega     { using SpiPins = AvrSpiPins<2,3,4,5>; }
  namespace mega2560 { using SpiPins = AvrSpiPins<0,2,3,1>; }
  namespace mega1284 { using SpiPins = AvrSpiPins<4,5,6,7>; }

  // HAPI hardware core — AVR SPI master on the chip's fixed pins (Pins: the target's by default).
  // SS is set as output so the MSTR bit stays armed; per-device chip-select
  // is the layer above (ChipSelect<>). Mode 0-3 (CPOL/CPHA). MSBFirst: DORD bit.
  template<uint32_t CpuHz = 16000000UL, uint8_t Mode = 0, bool MSBFirst = true,
           typename Pins = chip::SpiPins>
  struct AvrSpiCore {
    template<typename O>
    struct Part : O {
      using Base = O;

      static void spi_init(uint32_t speed) {
        DDRB  |=  (1<<Pins::mosi)|(1<<Pins::sck)|(1<<Pins::ss);
        DDRB  &= ~(1<<Pins::miso);
        PORTB |=  (1<<Pins::ss);                   // SS idle high

        uint8_t spcr = (1<<SPE)|(1<<MSTR);
        if (!MSBFirst)    spcr |= (1<<DORD);
        if (Mode & 2)     spcr |= (1<<CPOL);
        if (Mode & 1)     spcr |= (1<<CPHA);

        uint8_t spsr = 0;
        // smallest divider that still delivers ≤ speed
        if      (speed >= CpuHz / 2)   { spsr = (1<<SPI2X); }
        else if (speed >= CpuHz / 4)   { }
        else if (speed >= CpuHz / 8)   { spsr = (1<<SPI2X); spcr |= (1<<SPR0); }
        else if (speed >= CpuHz / 16)  { spcr |= (1<<SPR0); }
        else if (speed >= CpuHz / 32)  { spsr = (1<<SPI2X); spcr |= (1<<SPR1); }
        else if (speed >= CpuHz / 64)  { spcr |= (1<<SPR1); }
        else                           { spcr |= (1<<SPR1)|(1<<SPR0); }  // CpuHz/128

        SPCR = spcr;
        SPSR = spsr;
      }

      [[nodiscard]] static uint8_t spi_transfer(uint8_t b) {
        SPDR = b;
        while (!(SPSR & (1<<SPIF)));
        return SPDR;
      }

      static void begin() { Base::begin(); }
    };
  };

  // ── Backward-compat standalone driver ────────────────────────────────────
  // Use hw::avr::mega::Spi<> from OneBus/spi.h for new code.
  struct AvrSpiMaster {
    static void begin() {
      DDRB  |= (1<<chip::SpiPins::mosi)|(1<<chip::SpiPins::sck)|(1<<chip::SpiPins::ss);
      PORTB |= (1<<chip::SpiPins::ss);
      SPCR   = (1<<SPE)|(1<<MSTR);
      SPSR  |= (1<<SPI2X);                    // FOSC/2
    }
    [[nodiscard]] static uint8_t transfer(uint8_t b) {
      SPDR = b;
      while (!(SPSR & (1<<SPIF)));
      return SPDR;
    }
    static void transfer(const uint8_t* buf, uint16_t len) {
      while (len--) { SPDR = *buf++; while (!(SPSR & (1<<SPIF))); }
    }
    static void fill(uint8_t b, uint16_t count) {
      while (count--) { SPDR = b; while (!(SPSR & (1<<SPIF))); }
    }
  };

  namespace mega {
    using SpiMaster = AvrSpiMaster;

    template<uint32_t Speed = 4000000UL, uint8_t Mode = 0,
             bool MSBFirst = true, uint32_t CpuHz = 16000000UL>
    using Spi = hapi::APIOf<oneBus::SpiAPI, oneBus::SpiMaster<Speed>,
                            AvrSpiCore<CpuHz, Mode, MSBFirst, SpiPins>>;
  }

  namespace mega2560 {
    template<uint32_t Speed = 4000000UL, uint8_t Mode = 0,
             bool MSBFirst = true, uint32_t CpuHz = 16000000UL>
    using Spi = hapi::APIOf<oneBus::SpiAPI, oneBus::SpiMaster<Speed>,
                            AvrSpiCore<CpuHz, Mode, MSBFirst, SpiPins>>;
  }

  namespace mega1284 {
    template<uint32_t Speed = 4000000UL, uint8_t Mode = 0,
             bool MSBFirst = true, uint32_t CpuHz = 16000000UL>
    using Spi = hapi::APIOf<oneBus::SpiAPI, oneBus::SpiMaster<Speed>,
                            AvrSpiCore<CpuHz, Mode, MSBFirst, SpiPins>>;
  }

} // hw::avr
