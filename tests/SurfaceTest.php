<?php

declare(strict_types=1);

use Mpsse\MpsseContext;
use function Mpsse\Close;
use function Mpsse\EnableBitmode;
use function Mpsse\ErrorString;
use function Mpsse\FastRead;
use function Mpsse\FastTransfer;
use function Mpsse\FastWrite;
use function Mpsse\FlushAfterRead;
use function Mpsse\GetClock;
use function Mpsse\GetDescription;
use function Mpsse\GetVid;
use function Mpsse\MPSSE;
use function Mpsse\Open;
use function Mpsse\OpenIndex;
use function Mpsse\PinHigh;
use function Mpsse\Read;
use function Mpsse\ReadBits;
use function Mpsse\SetClock;
use function Mpsse\Start;
use function Mpsse\Transfer;
use function Mpsse\Version;
use function Mpsse\Write;
use function Mpsse\WriteBits;
use function Mpsse\WritePins;
use const Mpsse\ACK;
use const Mpsse\BITBANG;
use const Mpsse\BITMODE_MPSSE;
use const Mpsse\BITMODE_RESET;
use const Mpsse\CS;
use const Mpsse\DEFAULT_PORT;
use const Mpsse\DEFAULT_TRIS;
use const Mpsse\DI;
use const Mpsse\ENABLE_ADAPTIVE_CLOCK;
use const Mpsse\GPIO;
use const Mpsse\GPIO0;
use const Mpsse\GPIOH0;
use const Mpsse\GPIOL0;
use const Mpsse\HIGH;
use const Mpsse\I2C;
use const Mpsse\IFACE_A;
use const Mpsse\IFACE_ANY;
use const Mpsse\LOW;
use const Mpsse\LSB;
use const Mpsse\MPSSE_FAIL;
use const Mpsse\MPSSE_OK;
use const Mpsse\MSB;
use const Mpsse\NACK;
use const Mpsse\ONE_HUNDRED_KHZ;
use const Mpsse\SIXTY_MHZ;
use const Mpsse\SK;
use const Mpsse\SPI0;
use const Mpsse\SPI_RW_SIZE;
use const Mpsse\STARTED;
use const Mpsse\STOPPED;
use const Mpsse\TRISTATE_IO;

function missingDevice(): MpsseContext
{
    $ctx = Open(0x0403, NO_SUCH_PRODUCT, SPI0, ONE_HUNDRED_KHZ, MSB, IFACE_A, '', '');

    expect($ctx)->toBeInstanceOf(MpsseContext::class);

    return $ctx;
}

it('registers mpsse.h values inside the Mpsse namespace', function () {
    expect(MPSSE_OK)->toBe(0)
        ->and(MPSSE_FAIL)->toBe(-1)
        ->and(MSB)->toBe(0x00)
        ->and(LSB)->toBe(0x08)
        ->and(SPI0)->toBe(1)
        ->and(I2C)->toBe(5)
        ->and(GPIO)->toBe(6)
        ->and(BITBANG)->toBe(7)
        ->and(SK)->toBe(1)
        ->and(DI)->toBe(4)
        ->and(CS)->toBe(8)
        ->and(GPIO0)->toBe(16)
        ->and(GPIOL0)->toBe(0)
        ->and(GPIOH0)->toBe(4)
        ->and(constant('Mpsse\\DO'))->toBe(2)
        ->and(ACK)->toBe(0)
        ->and(NACK)->toBe(1)
        ->and(LOW)->toBe(0)
        ->and(HIGH)->toBe(1)
        ->and(IFACE_ANY)->toBe(0)
        ->and(IFACE_A)->toBe(1)
        ->and(BITMODE_RESET)->toBe(0)
        ->and(BITMODE_MPSSE)->toBe(0x02)
        ->and(ONE_HUNDRED_KHZ)->toBe(100000)
        ->and(SIXTY_MHZ)->toBe(60000000)
        ->and(SPI_RW_SIZE)->toBe(63 * 1024)
        ->and(DEFAULT_TRIS)->toBe(SK | constant('Mpsse\\DO') | CS | GPIO0 | 32 | 64 | 128)
        ->and(DEFAULT_PORT)->toBe(SK | CS)
        ->and(ENABLE_ADAPTIVE_CLOCK)->toBe(0x96)
        ->and(TRISTATE_IO)->toBe(0x9E)
        ->and(STARTED)->toBe(0)
        ->and(STOPPED)->toBe(1)
        ->and(defined('HIGH'))->toBeFalse()
        ->and(defined('DO'))->toBeFalse()
        ->and(defined('BITMODE_RESET'))->toBeFalse()
        ->and(function_exists('Open'))->toBeFalse()
        ->and(function_exists('Mpsse\\Open'))->toBeTrue();
});

it('reports libmpsse 1.3 as the high and low nibbles', function () {
    expect(Version())->toBe((1 << 4) + 3);
});

it('creates contexts only through MPSSE(), Open() and OpenIndex()', function () {
    $ctx = missingDevice();

    expect(fn () => new MpsseContext())->toThrow(Error::class)
        ->and(fn () => clone $ctx)->toThrow(Error::class)
        ->and(fn () => serialize($ctx))->toThrow(Exception::class);
});

it('returns an unopened context when the device is not there', function () {
    $ctx = missingDevice();

    expect($ctx->open)->toBe(0)
        ->and($ctx->mode)->toBe(0)
        ->and($ctx->vid)->toBe(0)
        ->and($ctx->flushAfterRead)->toBe(0)
        ->and($ctx->description)->toBe('')
        ->and(ErrorString($ctx))->toBe('device not found')
        ->and(GetDescription($ctx))->toBe('')
        ->and(GetVid($ctx))->toBe(0)
        ->and(GetClock($ctx))->toBe(0)
        ->and(isset($ctx->endianess))->toBeTrue()
        ->and($ctx->toArray())->toHaveCount(22)
        ->and($ctx->toArray())->toHaveKeys(['description', 'endianess', 'rack'])
        ->and((array) $ctx)->toHaveKey('open')
        ->and(fn () => $ctx->open = 1)->toThrow(Error::class);

    FlushAfterRead($ctx, 1);

    expect($ctx->flushAfterRead)->toBe(1);

    $indexed = OpenIndex(0x0403, NO_SUCH_PRODUCT, SPI0, ONE_HUNDRED_KHZ, MSB, IFACE_A, '', '', 0);

    expect($indexed)->toBeInstanceOf(MpsseContext::class)
        ->and($indexed->open)->toBe(0)
        ->and(ErrorString($indexed))->toBe('device not found');
});

it('scans supported devices and returns the last unopened context', function () {
    $ctx = MPSSE(SPI0, ONE_HUNDRED_KHZ, MSB);

    expect($ctx)->toBeInstanceOf(MpsseContext::class)
        ->and($ctx->open)->toBe(0);
});

it('fails I/O on a context with no device open', function () {
    $ctx = missingDevice();
    $fast = FastRead($ctx, 2);
    $moved = FastTransfer($ctx, 'ab', 2);

    expect(Write($ctx, 'abc', 3))->toBe(MPSSE_FAIL)
        ->and(Read($ctx, 4))->toBeFalse()
        ->and(Read($ctx, 0))->toBe('')
        ->and(Transfer($ctx, 'ab', 2))->toBeFalse()
        ->and(Start($ctx))->toBe(MPSSE_FAIL)
        ->and(PinHigh($ctx, 0))->toBe(MPSSE_FAIL)
        ->and(PinHigh($ctx, 11))->toBe(MPSSE_FAIL)
        ->and(SetClock($ctx, 0))->toBe(MPSSE_FAIL)
        ->and(FastWrite($ctx, 'ab', 2))->toBe(MPSSE_FAIL)
        ->and($fast['result'])->toBe(MPSSE_FAIL)
        ->and($fast['data'])->toBe("\0\0")
        ->and($moved['result'])->toBe(MPSSE_FAIL)
        ->and($moved['data'])->toBe("\0\0");

    EnableBitmode($ctx, 1);
});

it('refuses arguments outside what the C call takes', function () {
    $ctx = missingDevice();

    expect(fn () => Open(0x10000, 1, SPI0, ONE_HUNDRED_KHZ, MSB, IFACE_A, '', ''))->toThrow(ValueError::class)
        ->and(fn () => Open(0x0403, 1, 0, ONE_HUNDRED_KHZ, MSB, IFACE_A, '', ''))->toThrow(ValueError::class)
        ->and(fn () => Open(0x0403, 1, SPI0, -1, MSB, IFACE_A, '', ''))->toThrow(ValueError::class)
        ->and(fn () => Open(0x0403, 1, SPI0, ONE_HUNDRED_KHZ, 1, IFACE_A, '', ''))->toThrow(ValueError::class)
        ->and(fn () => Open(0x0403, 1, SPI0, ONE_HUNDRED_KHZ, MSB, 9, '', ''))->toThrow(ValueError::class)
        ->and(fn () => OpenIndex(0x0403, 1, SPI0, ONE_HUNDRED_KHZ, MSB, IFACE_A, '', '', -1))->toThrow(ValueError::class)
        ->and(fn () => MPSSE(SPI0, -1, MSB))->toThrow(ValueError::class)
        ->and(fn () => Write($ctx, 'abc', 4))->toThrow(ValueError::class)
        ->and(fn () => Write($ctx, 'abc', -1))->toThrow(ValueError::class)
        ->and(fn () => Read($ctx, -1))->toThrow(ValueError::class)
        ->and(fn () => ReadBits($ctx, 0))->toThrow(ValueError::class)
        ->and(fn () => ReadBits($ctx, 9))->toThrow(ValueError::class)
        ->and(fn () => WriteBits($ctx, 0xFF, 9))->toThrow(ValueError::class)
        ->and(fn () => WriteBits($ctx, 256, 1))->toThrow(ValueError::class)
        ->and(fn () => WritePins($ctx, 256))->toThrow(ValueError::class)
        ->and(fn () => PinHigh($ctx, -1))->toThrow(ValueError::class)
        ->and(fn () => PinHigh($ctx, 12))->toThrow(ValueError::class)
        ->and(fn () => SetClock($ctx, -1))->toThrow(ValueError::class);
});

it('refuses every call on a context Close() released, and closes once', function () {
    $ctx = missingDevice();
    Close($ctx);
    Close($ctx);

    expect(fn () => Write($ctx, 'a', 1))->toThrow(Error::class, 'released by Close()')
        ->and(fn () => $ctx->open)->toThrow(Error::class)
        ->and(fn () => $ctx->toArray())->toThrow(Error::class)
        ->and(fn () => ErrorString($ctx))->toThrow(Error::class);
});
