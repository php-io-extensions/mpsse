<?php

/**
 * @generate-class-entries
 */

namespace Mpsse {

    /**
     * A libmpsse context (struct mpsse_context). MPSSE(), Open() and OpenIndex() create one;
     * Close() or garbage collection releases it. Reading these properties reads the struct live.
     * endianess keeps libmpsse's spelling.
     *
     * @property-read string $description
     * @property-read int $mode
     * @property-read int $status
     * @property-read int $flushAfterRead   flush_after_read
     * @property-read int $vid
     * @property-read int $pid
     * @property-read int $clock
     * @property-read int $xsize
     * @property-read int $open
     * @property-read int $endianess
     * @property-read int $tris
     * @property-read int $pstart
     * @property-read int $pstop
     * @property-read int $pidle
     * @property-read int $gpioh
     * @property-read int $trish
     * @property-read int $bitbang
     * @property-read int $tx
     * @property-read int $rx
     * @property-read int $txrx
     * @property-read int $tack
     * @property-read int $rack
     * @strict-properties
     * @not-serializable
     */
    final class MpsseContext
    {
        private function __construct() {}

        public function toArray(): array {}
    }

    /**
     * @var int
     * @cvalue MPSSE_OK
     */
    const MPSSE_OK = UNKNOWN;

    /**
     * @var int
     * @cvalue MPSSE_FAIL
     */
    const MPSSE_FAIL = UNKNOWN;

    /**
     * @var int
     * @cvalue MSB
     */
    const MSB = UNKNOWN;

    /**
     * @var int
     * @cvalue LSB
     */
    const LSB = UNKNOWN;

    /**
     * @var int
     * @cvalue CHUNK_SIZE
     */
    const CHUNK_SIZE = UNKNOWN;

    /**
     * @var int
     * @cvalue SPI_RW_SIZE
     */
    const SPI_RW_SIZE = UNKNOWN;

    /**
     * @var int
     * @cvalue SPI_TRANSFER_SIZE
     */
    const SPI_TRANSFER_SIZE = UNKNOWN;

    /**
     * @var int
     * @cvalue I2C_TRANSFER_SIZE
     */
    const I2C_TRANSFER_SIZE = UNKNOWN;

    /**
     * @var int
     * @cvalue LATENCY_MS
     */
    const LATENCY_MS = UNKNOWN;

    /**
     * @var int
     * @cvalue TIMEOUT_DIVISOR
     */
    const TIMEOUT_DIVISOR = UNKNOWN;

    /**
     * @var int
     * @cvalue USB_TIMEOUT
     */
    const USB_TIMEOUT = UNKNOWN;

    /**
     * @var int
     * @cvalue SETUP_DELAY
     */
    const SETUP_DELAY = UNKNOWN;

    /**
     * @var int
     * @cvalue BITMODE_RESET
     */
    const BITMODE_RESET = UNKNOWN;

    /**
     * @var int
     * @cvalue BITMODE_MPSSE
     */
    const BITMODE_MPSSE = UNKNOWN;

    /**
     * @var int
     * @cvalue CMD_SIZE
     */
    const CMD_SIZE = UNKNOWN;

    /**
     * @var int
     * @cvalue MAX_SETUP_COMMANDS
     */
    const MAX_SETUP_COMMANDS = UNKNOWN;

    /**
     * @var int
     * @cvalue SS_TX_COUNT
     */
    const SS_TX_COUNT = UNKNOWN;

    /**
     * @var int
     * @cvalue LOW
     */
    const LOW = UNKNOWN;

    /**
     * @var int
     * @cvalue HIGH
     */
    const HIGH = UNKNOWN;

    /**
     * @var int
     * @cvalue NUM_GPIOL_PINS
     */
    const NUM_GPIOL_PINS = UNKNOWN;

    /**
     * @var int
     * @cvalue NUM_GPIO_PINS
     */
    const NUM_GPIO_PINS = UNKNOWN;

    /**
     * @var int
     * @cvalue DEFAULT_TRIS
     */
    const DEFAULT_TRIS = UNKNOWN;

    /**
     * @var int
     * @cvalue DEFAULT_PORT
     */
    const DEFAULT_PORT = UNKNOWN;

    /* enum interface */

    /**
     * @var int
     * @cvalue IFACE_ANY
     */
    const IFACE_ANY = UNKNOWN;

    /**
     * @var int
     * @cvalue IFACE_A
     */
    const IFACE_A = UNKNOWN;

    /**
     * @var int
     * @cvalue IFACE_B
     */
    const IFACE_B = UNKNOWN;

    /**
     * @var int
     * @cvalue IFACE_C
     */
    const IFACE_C = UNKNOWN;

    /**
     * @var int
     * @cvalue IFACE_D
     */
    const IFACE_D = UNKNOWN;

    /* enum clock_rates */

    /**
     * @var int
     * @cvalue ONE_HUNDRED_KHZ
     */
    const ONE_HUNDRED_KHZ = UNKNOWN;

    /**
     * @var int
     * @cvalue FOUR_HUNDRED_KHZ
     */
    const FOUR_HUNDRED_KHZ = UNKNOWN;

    /**
     * @var int
     * @cvalue ONE_MHZ
     */
    const ONE_MHZ = UNKNOWN;

    /**
     * @var int
     * @cvalue TWO_MHZ
     */
    const TWO_MHZ = UNKNOWN;

    /**
     * @var int
     * @cvalue FIVE_MHZ
     */
    const FIVE_MHZ = UNKNOWN;

    /**
     * @var int
     * @cvalue SIX_MHZ
     */
    const SIX_MHZ = UNKNOWN;

    /**
     * @var int
     * @cvalue TEN_MHZ
     */
    const TEN_MHZ = UNKNOWN;

    /**
     * @var int
     * @cvalue TWELVE_MHZ
     */
    const TWELVE_MHZ = UNKNOWN;

    /**
     * @var int
     * @cvalue FIFTEEN_MHZ
     */
    const FIFTEEN_MHZ = UNKNOWN;

    /**
     * @var int
     * @cvalue THIRTY_MHZ
     */
    const THIRTY_MHZ = UNKNOWN;

    /**
     * @var int
     * @cvalue SIXTY_MHZ
     */
    const SIXTY_MHZ = UNKNOWN;

    /* enum modes */

    /**
     * @var int
     * @cvalue SPI0
     */
    const SPI0 = UNKNOWN;

    /**
     * @var int
     * @cvalue SPI1
     */
    const SPI1 = UNKNOWN;

    /**
     * @var int
     * @cvalue SPI2
     */
    const SPI2 = UNKNOWN;

    /**
     * @var int
     * @cvalue SPI3
     */
    const SPI3 = UNKNOWN;

    /**
     * @var int
     * @cvalue I2C
     */
    const I2C = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIO
     */
    const GPIO = UNKNOWN;

    /**
     * @var int
     * @cvalue BITBANG
     */
    const BITBANG = UNKNOWN;

    /* enum pins */

    /**
     * @var int
     * @cvalue SK
     */
    const SK = UNKNOWN;

    /**
     * @var int
     * @cvalue DI
     */
    const DI = UNKNOWN;

    /**
     * DO is the MPSSE data-out pin mask (2). PHP cannot parse a constant named DO
     * (`do` is a keyword), so mpsse.c registers Mpsse\DO. Read it with constant('Mpsse\DO').
     *
     * @var int
     * @cvalue CS
     */
    const CS = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIO0
     */
    const GPIO0 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIO1
     */
    const GPIO1 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIO2
     */
    const GPIO2 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIO3
     */
    const GPIO3 = UNKNOWN;

    /* enum gpio_pins */

    /**
     * @var int
     * @cvalue GPIOL0
     */
    const GPIOL0 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOL1
     */
    const GPIOL1 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOL2
     */
    const GPIOL2 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOL3
     */
    const GPIOL3 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOH0
     */
    const GPIOH0 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOH1
     */
    const GPIOH1 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOH2
     */
    const GPIOH2 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOH3
     */
    const GPIOH3 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOH4
     */
    const GPIOH4 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOH5
     */
    const GPIOH5 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOH6
     */
    const GPIOH6 = UNKNOWN;

    /**
     * @var int
     * @cvalue GPIOH7
     */
    const GPIOH7 = UNKNOWN;

    /* enum i2c_ack */

    /**
     * @var int
     * @cvalue ACK
     */
    const ACK = UNKNOWN;

    /**
     * @var int
     * @cvalue NACK
     */
    const NACK = UNKNOWN;

    /* enum mpsse_commands */

    /**
     * @var int
     * @cvalue INVALID_COMMAND
     */
    const INVALID_COMMAND = UNKNOWN;

    /**
     * @var int
     * @cvalue ENABLE_ADAPTIVE_CLOCK
     */
    const ENABLE_ADAPTIVE_CLOCK = UNKNOWN;

    /**
     * @var int
     * @cvalue DISABLE_ADAPTIVE_CLOCK
     */
    const DISABLE_ADAPTIVE_CLOCK = UNKNOWN;

    /**
     * @var int
     * @cvalue ENABLE_3_PHASE_CLOCK
     */
    const ENABLE_3_PHASE_CLOCK = UNKNOWN;

    /**
     * @var int
     * @cvalue DISABLE_3_PHASE_CLOCK
     */
    const DISABLE_3_PHASE_CLOCK = UNKNOWN;

    /**
     * @var int
     * @cvalue TCK_X5
     */
    const TCK_X5 = UNKNOWN;

    /**
     * @var int
     * @cvalue TCK_D5
     */
    const TCK_D5 = UNKNOWN;

    /**
     * @var int
     * @cvalue CLOCK_N_CYCLES
     */
    const CLOCK_N_CYCLES = UNKNOWN;

    /**
     * @var int
     * @cvalue CLOCK_N8_CYCLES
     */
    const CLOCK_N8_CYCLES = UNKNOWN;

    /**
     * @var int
     * @cvalue PULSE_CLOCK_IO_HIGH
     */
    const PULSE_CLOCK_IO_HIGH = UNKNOWN;

    /**
     * @var int
     * @cvalue PULSE_CLOCK_IO_LOW
     */
    const PULSE_CLOCK_IO_LOW = UNKNOWN;

    /**
     * @var int
     * @cvalue CLOCK_N8_CYCLES_IO_HIGH
     */
    const CLOCK_N8_CYCLES_IO_HIGH = UNKNOWN;

    /**
     * @var int
     * @cvalue CLOCK_N8_CYCLES_IO_LOW
     */
    const CLOCK_N8_CYCLES_IO_LOW = UNKNOWN;

    /**
     * @var int
     * @cvalue TRISTATE_IO
     */
    const TRISTATE_IO = UNKNOWN;

    /* enum low_bits_status */

    /**
     * @var int
     * @cvalue STARTED
     */
    const STARTED = UNKNOWN;

    /**
     * @var int
     * @cvalue STOPPED
     */
    const STOPPED = UNKNOWN;

    /* Context */

    function MPSSE(int $mode, int $freq, int $endianess): ?MpsseContext {}

    function Open(int $vid, int $pid, int $mode, int $freq, int $endianess, int $interface, string $description, string $serial): ?MpsseContext {}

    function OpenIndex(int $vid, int $pid, int $mode, int $freq, int $endianess, int $interface, string $description, string $serial, int $index): ?MpsseContext {}

    function Close(MpsseContext $mpsse): void {}

    function ErrorString(MpsseContext $mpsse): string {}

    function SetMode(MpsseContext $mpsse, int $endianess): int {}

    function EnableBitmode(MpsseContext $mpsse, int $tf): void {}

    function SetClock(MpsseContext $mpsse, int $freq): int {}

    function GetClock(MpsseContext $mpsse): int {}

    function GetVid(MpsseContext $mpsse): int {}

    function GetPid(MpsseContext $mpsse): int {}

    function GetDescription(MpsseContext $mpsse): string {}

    function SetLoopback(MpsseContext $mpsse, int $enable): int {}

    function SetCSIdle(MpsseContext $mpsse, int $idle): void {}

    function Start(MpsseContext $mpsse): int {}

    function Stop(MpsseContext $mpsse): int {}

    function Write(MpsseContext $mpsse, string $data, int $size): int {}

    function Read(MpsseContext $mpsse, int $size): string|false {}

    function Transfer(MpsseContext $mpsse, string $data, int $size): string|false {}

    function GetAck(MpsseContext $mpsse): int {}

    function SetAck(MpsseContext $mpsse, int $ack): void {}

    function SendAcks(MpsseContext $mpsse): void {}

    function SendNacks(MpsseContext $mpsse): void {}

    function FlushAfterRead(MpsseContext $mpsse, int $tf): void {}

    function PinHigh(MpsseContext $mpsse, int $pin): int {}

    function PinLow(MpsseContext $mpsse, int $pin): int {}

    function SetDirection(MpsseContext $mpsse, int $direction): int {}

    function WriteBits(MpsseContext $mpsse, int $bits, int $size): int {}

    function ReadBits(MpsseContext $mpsse, int $size): int {}

    function WritePins(MpsseContext $mpsse, int $data): int {}

    function ReadPins(MpsseContext $mpsse): int {}

    function PinState(MpsseContext $mpsse, int $pin, int $state): int {}

    function Tristate(MpsseContext $mpsse): int {}

    function Version(): int {}

    function FastWrite(MpsseContext $mpsse, string $data, int $size): int {}

    /**
     * FastRead writes into a caller buffer and returns MPSSE_OK or MPSSE_FAIL.
     * The bytes come back with the code. Upstream shares one global buffer across every context.
     *
     * @return array{result: int, data: string}
     */
    function FastRead(MpsseContext $mpsse, int $size): array {}

    /**
     * FastTransfer writes wdata and reads the same number of bytes back.
     * Upstream 1.3 compares the pointer from build_block_buffer() to MPSSE_OK and then writes fast_rw_buf, so an open SPI context leaks that block and does not send wdata. The binding calls it as it is.
     *
     * @return array{result: int, data: string}
     */
    function FastTransfer(MpsseContext $mpsse, string $wdata, int $size): array {}
}
