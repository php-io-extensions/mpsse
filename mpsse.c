/*
 * mpsse: libmpsse 1.3 bindings. One PHP function per public libmpsse call, under
 * libmpsse's name, in the Mpsse namespace (the C names are unprefixed: Open, Read,
 * Write). Mpsse\MpsseContext owns the struct mpsse_context pointer. Every numeric
 * macro and enum member in mpsse.h is a Mpsse\ constant. Mpsse\DO is registered
 * here because `do` is a PHP keyword and the stub cannot spell it.
 *
 * libmpsse's own sources are compiled into this module (libmpsse/). The library is
 * not packaged for Homebrew, Debian or Ubuntu, and its makefile exports Open, Close,
 * Read and Write. -fvisibility=hidden keeps those symbols inside this module.
 * libftdi1 and libusb come from the system.
 *
 * Guards, each one a place libmpsse 1.3 would crash, leak or truncate from PHP:
 * - A context Close() already freed is never passed back in. Close() again does nothing.
 * - Close() skips ftdi_deinit() when open is 0, which leaks the libusb context Open()
 *   created. mpsse_release() deinits that context first.
 * - MPSSE() Close()s every failed attempt the same way. This function walks
 *   supported_devices with Open() and mpsse_release() instead of calling MPSSE().
 * - Read() and Transfer() malloc the buffer. It is copied into a PHP string and freed.
 * - ReadBits() indexes rdata[size - 1] and InternalRead() mallocs `size`. size must be 1..8.
 *   WriteBits() silently clamps size > 8. size must be 0..8.
 * - PinHigh(), PinLow() and PinState() shift by `pin`. A negative pin is undefined. pin is 0..11.
 * - FastWrite(), FastRead() and FastTransfer() share the global fast_rw_buf. A mutex
 *   covers the three calls.
 * - FastTransfer() is called unchanged. Upstream compares build_block_buffer()'s pointer
 *   to MPSSE_OK and then writes fast_rw_buf, so an open SPI context leaks and does not
 *   send wdata.
 */

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "php.h"
#include "ext/standard/info.h"
#include "Zend/zend_exceptions.h"
#include "php_mpsse.h"

#include <limits.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libmpsse/mpsse.h"
#include "mpsse_arginfo.h"

extern struct vid_pid supported_devices[];

static zend_class_entry *mpsse_context_ce;
static zend_object_handlers mpsse_context_handlers;
static pthread_mutex_t mpsse_fast_mutex = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
	struct mpsse_context *ctx; /* NULL once Close() released it */
	zend_object std;
} mpsse_context_obj;

#define MPSSE_FROM(obj) ((mpsse_context_obj *) ((char *) (obj) - XtOffsetOf(mpsse_context_obj, std)))
#define MPSSE_CTX_ARG(obj) Z_PARAM_OBJ_OF_CLASS(obj, mpsse_context_ce)

/* {{{ release */

/* Close() frees the struct. When open is 0 and ftdi_init() succeeded, it skips ftdi_deinit(). */
static void mpsse_release(struct mpsse_context *mpsse)
{
	if (!mpsse->open && mpsse->ftdi.usb_ctx != NULL) {
		ftdi_deinit(&mpsse->ftdi);
	}
	Close(mpsse);
}

/* }}} */

/* {{{ objects */

static zend_object *mpsse_context_create(zend_class_entry *ce)
{
	mpsse_context_obj *c = zend_object_alloc(sizeof(mpsse_context_obj), ce);

	zend_object_std_init(&c->std, ce);
	c->std.handlers = &mpsse_context_handlers;
	return &c->std;
}

static void mpsse_context_free(zend_object *obj)
{
	mpsse_context_obj *c = MPSSE_FROM(obj);

	if (c->ctx) {
		mpsse_release(c->ctx);
		c->ctx = NULL;
	}
	zend_object_std_dtor(obj);
}

static struct mpsse_context *mpsse_ctx_of(zend_object *obj)
{
	mpsse_context_obj *c = MPSSE_FROM(obj);

	if (UNEXPECTED(c->ctx == NULL)) {
		zend_throw_error(NULL, "This MpsseContext was released by Close()");
		return NULL;
	}
	return c->ctx;
}

static void mpsse_return_context(zval *return_value, struct mpsse_context *ctx)
{
	if (ctx == NULL) {
		ZVAL_NULL(return_value);
		return;
	}
	object_init_ex(return_value, mpsse_context_ce);
	MPSSE_FROM(Z_OBJ_P(return_value))->ctx = ctx;
}

/* }}} */

/* {{{ arguments */

static bool mpsse_in_range(zend_long value, zend_long low, zend_long high, uint32_t argnum)
{
	if (value < low || value > high) {
		zend_argument_value_error(argnum, "must be between " ZEND_LONG_FMT " and " ZEND_LONG_FMT, low, high);
		return false;
	}
	return true;
}

static bool mpsse_mode_ok(zend_long mode, uint32_t argnum)
{
	switch (mode) {
		case SPI0:
		case SPI1:
		case SPI2:
		case SPI3:
		case I2C:
		case GPIO:
		case BITBANG:
			return true;
		default:
			zend_argument_value_error(argnum, "must be SPI0, SPI1, SPI2, SPI3, I2C, GPIO, or BITBANG");
			return false;
	}
}

static bool mpsse_endian_ok(zend_long endianess, uint32_t argnum)
{
	if (endianess != MSB && endianess != LSB) {
		zend_argument_value_error(argnum, "must be MSB or LSB");
		return false;
	}
	return true;
}

static bool mpsse_iface_ok(zend_long iface, uint32_t argnum)
{
	if (iface != IFACE_ANY && iface != IFACE_A && iface != IFACE_B && iface != IFACE_C && iface != IFACE_D) {
		zend_argument_value_error(argnum, "must be IFACE_ANY, IFACE_A, IFACE_B, IFACE_C, or IFACE_D");
		return false;
	}
	return true;
}

/* "" is NULL to Open() and OpenIndex(): match any description or serial. */
static const char *mpsse_optional_str(zend_string *s)
{
	return ZSTR_LEN(s) > 0 ? ZSTR_VAL(s) : NULL;
}

static bool mpsse_data_size(zend_long size, zend_string *data, uint32_t argnum)
{
	if (size < 0 || size > INT_MAX || (size_t) size > ZSTR_LEN(data)) {
		zend_argument_value_error(argnum, "must be between 0 and the length of the data");
		return false;
	}
	return true;
}

static void mpsse_return_buffer(zval *return_value, char *buf, zend_long size)
{
	if (buf == NULL) {
		if (size == 0) {
			ZVAL_EMPTY_STRING(return_value);
		} else {
			ZVAL_FALSE(return_value);
		}
		return;
	}
	ZVAL_STRINGL(return_value, buf, (size_t) size);
	free(buf);
}

static void mpsse_return_fast(zval *return_value, int result, const char *data, zend_long size)
{
	zval bytes;

	array_init_size(return_value, 2);
	add_assoc_long(return_value, "result", result);
	if (size > 0) {
		ZVAL_STRINGL(&bytes, data, (size_t) size);
	} else {
		ZVAL_EMPTY_STRING(&bytes);
	}
	add_assoc_zval(return_value, "data", &bytes);
}

#define MPSSE_RANGE_OR_THROW(value, low, high, argnum) \
	if (!mpsse_in_range((value), (low), (high), (argnum))) { \
		RETURN_THROWS(); \
	}

#define MPSSE_CTX_OR_THROW(ctx, obj) \
	struct mpsse_context *ctx = mpsse_ctx_of(obj); \
	if (ctx == NULL) { \
		RETURN_THROWS(); \
	}

/* }}} */

/* {{{ live read-only properties */

static const char *const mpsse_context_fields[] = {
	"description", "mode", "status", "flushAfterRead", "vid", "pid", "clock", "xsize", "open",
	"endianess", "tris", "pstart", "pstop", "pidle", "gpioh", "trish", "bitbang", "tx", "rx",
	"txrx", "tack", "rack",
};

static int mpsse_field_index(const zend_string *name)
{
	for (size_t i = 0; i < sizeof(mpsse_context_fields) / sizeof(*mpsse_context_fields); i++) {
		if (zend_string_equals_cstr(name, mpsse_context_fields[i], strlen(mpsse_context_fields[i]))) {
			return (int) i;
		}
	}
	return -1;
}

static void mpsse_context_field(struct mpsse_context *ctx, int i, zval *rv)
{
	switch (i) {
		case 0: ZVAL_STRING(rv, ctx->description ? ctx->description : ""); break;
		case 1: ZVAL_LONG(rv, ctx->mode); break;
		case 2: ZVAL_LONG(rv, ctx->status); break;
		case 3: ZVAL_LONG(rv, ctx->flush_after_read); break;
		case 4: ZVAL_LONG(rv, ctx->vid); break;
		case 5: ZVAL_LONG(rv, ctx->pid); break;
		case 6: ZVAL_LONG(rv, ctx->clock); break;
		case 7: ZVAL_LONG(rv, ctx->xsize); break;
		case 8: ZVAL_LONG(rv, ctx->open); break;
		case 9: ZVAL_LONG(rv, ctx->endianess); break;
		case 10: ZVAL_LONG(rv, ctx->tris); break;
		case 11: ZVAL_LONG(rv, ctx->pstart); break;
		case 12: ZVAL_LONG(rv, ctx->pstop); break;
		case 13: ZVAL_LONG(rv, ctx->pidle); break;
		case 14: ZVAL_LONG(rv, ctx->gpioh); break;
		case 15: ZVAL_LONG(rv, ctx->trish); break;
		case 16: ZVAL_LONG(rv, ctx->bitbang); break;
		case 17: ZVAL_LONG(rv, ctx->tx); break;
		case 18: ZVAL_LONG(rv, ctx->rx); break;
		case 19: ZVAL_LONG(rv, ctx->txrx); break;
		case 20: ZVAL_LONG(rv, ctx->tack); break;
		default: ZVAL_LONG(rv, ctx->rack); break;
	}
}

static bool mpsse_read_field(zend_object *obj, int i, zval *rv)
{
	struct mpsse_context *ctx = MPSSE_FROM(obj)->ctx;

	if (ctx == NULL) {
		zend_throw_error(NULL, "This MpsseContext was released by Close()");
		return false;
	}
	mpsse_context_field(ctx, i, rv);
	return true;
}

static zval *mpsse_read_property(zend_object *obj, zend_string *name, int type, void **cache_slot, zval *rv)
{
	int i = mpsse_field_index(name);

	if (i >= 0) {
		if (type == BP_VAR_W || type == BP_VAR_RW) {
			zend_throw_error(NULL, "Cannot modify read-only property %s::$%s", ZSTR_VAL(obj->ce->name), ZSTR_VAL(name));
			return &EG(uninitialized_zval);
		}
		return mpsse_read_field(obj, i, rv) ? rv : &EG(uninitialized_zval);
	}
	return zend_std_read_property(obj, name, type, cache_slot, rv);
}

static zval *mpsse_write_property(zend_object *obj, zend_string *name, zval *value, void **cache_slot)
{
	zend_throw_error(NULL, "Cannot modify read-only property %s::$%s", ZSTR_VAL(obj->ce->name), ZSTR_VAL(name));
	return &EG(error_zval);
}

static zval *mpsse_get_property_ptr_ptr(zend_object *obj, zend_string *name, int type, void **cache_slot)
{
	return NULL;
}

static int mpsse_has_property(zend_object *obj, zend_string *name, int check_empty, void **cache_slot)
{
	int i = mpsse_field_index(name);
	zval rv;
	int result;

	if (i < 0) {
		return zend_std_has_property(obj, name, check_empty, cache_slot);
	}
	if (check_empty == ZEND_PROPERTY_EXISTS) {
		return 1;
	}
	if (!mpsse_read_field(obj, i, &rv)) {
		return 0;
	}
	result = check_empty == ZEND_PROPERTY_NOT_EMPTY ? zend_is_true(&rv) : 1;
	zval_ptr_dtor(&rv);
	return result;
}

static void mpsse_unset_property(zend_object *obj, zend_string *name, void **cache_slot)
{
	zend_throw_error(NULL, "Cannot unset read-only property %s::$%s", ZSTR_VAL(obj->ce->name), ZSTR_VAL(name));
}

static void mpsse_fields_array(zend_object *obj, zval *out)
{
	int count = (int) (sizeof(mpsse_context_fields) / sizeof(*mpsse_context_fields));

	array_init_size(out, (uint32_t) count);
	if (MPSSE_FROM(obj)->ctx == NULL) {
		return;
	}
	for (int i = 0; i < count; i++) {
		zval v;

		mpsse_context_field(MPSSE_FROM(obj)->ctx, i, &v);
		add_assoc_zval(out, mpsse_context_fields[i], &v);
	}
}

static HashTable *mpsse_get_properties_for(zend_object *obj, zend_prop_purpose purpose)
{
	zval props;

	switch (purpose) {
		case ZEND_PROP_PURPOSE_DEBUG:
		case ZEND_PROP_PURPOSE_ARRAY_CAST:
		case ZEND_PROP_PURPOSE_VAR_EXPORT:
		case ZEND_PROP_PURPOSE_JSON:
			mpsse_fields_array(obj, &props);
			return Z_ARR(props);
		default:
			return zend_std_get_properties_for(obj, purpose);
	}
}

static void mpsse_live_handlers(zend_object_handlers *h)
{
	h->read_property = mpsse_read_property;
	h->write_property = mpsse_write_property;
	h->get_property_ptr_ptr = mpsse_get_property_ptr_ptr;
	h->has_property = mpsse_has_property;
	h->unset_property = mpsse_unset_property;
	h->get_properties_for = mpsse_get_properties_for;
}

/* }}} */

/* {{{ opening */

static bool mpsse_open_args(zend_long vid, zend_long pid, zend_long mode, zend_long freq, zend_long endianess, zend_long iface, zend_long index, bool with_index)
{
	if (!mpsse_in_range(vid, 0, 0xFFFF, 1) || !mpsse_in_range(pid, 0, 0xFFFF, 2) || !mpsse_mode_ok(mode, 3)
		|| !mpsse_in_range(freq, 0, INT_MAX, 4) || !mpsse_endian_ok(endianess, 5) || !mpsse_iface_ok(iface, 6)) {
		return false;
	}
	if (with_index && !mpsse_in_range(index, 0, INT_MAX, 9)) {
		return false;
	}
	return true;
}

/*
 * Same scan as MPSSE(): the first supported device that opens, otherwise the last
 * context Open() returned. Failed attempts are released without leaking libusb.
 */
static struct mpsse_context *mpsse_open_supported(enum modes mode, int freq, int endianess)
{
	struct mpsse_context *mpsse = NULL;

	for (int i = 0; supported_devices[i].vid != 0; i++) {
		mpsse = Open(supported_devices[i].vid, supported_devices[i].pid, mode, freq, endianess, IFACE_A, NULL, NULL);
		if (mpsse != NULL) {
			if (mpsse->open) {
				mpsse->description = supported_devices[i].description;
				break;
			}
			if (supported_devices[i + 1].vid != 0) {
				mpsse_release(mpsse);
				mpsse = NULL;
			}
		}
	}
	return mpsse;
}

ZEND_FUNCTION(Mpsse_MPSSE)
{
	zend_long mode, freq, endianess;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		Z_PARAM_LONG(mode)
		Z_PARAM_LONG(freq)
		Z_PARAM_LONG(endianess)
	ZEND_PARSE_PARAMETERS_END();

	if (!mpsse_mode_ok(mode, 1) || !mpsse_in_range(freq, 0, INT_MAX, 2) || !mpsse_endian_ok(endianess, 3)) {
		RETURN_THROWS();
	}
	mpsse_return_context(return_value, mpsse_open_supported((enum modes) mode, (int) freq, (int) endianess));
}

ZEND_FUNCTION(Mpsse_Open)
{
	zend_long vid, pid, mode, freq, endianess, iface;
	zend_string *description, *serial;

	ZEND_PARSE_PARAMETERS_START(8, 8)
		Z_PARAM_LONG(vid)
		Z_PARAM_LONG(pid)
		Z_PARAM_LONG(mode)
		Z_PARAM_LONG(freq)
		Z_PARAM_LONG(endianess)
		Z_PARAM_LONG(iface)
		Z_PARAM_STR(description)
		Z_PARAM_STR(serial)
	ZEND_PARSE_PARAMETERS_END();

	if (!mpsse_open_args(vid, pid, mode, freq, endianess, iface, 0, false)) {
		RETURN_THROWS();
	}
	mpsse_return_context(return_value, Open(
		(int) vid, (int) pid, (enum modes) mode, (int) freq, (int) endianess, (int) iface,
		mpsse_optional_str(description), mpsse_optional_str(serial)
	));
}

ZEND_FUNCTION(Mpsse_OpenIndex)
{
	zend_long vid, pid, mode, freq, endianess, iface, index;
	zend_string *description, *serial;

	ZEND_PARSE_PARAMETERS_START(9, 9)
		Z_PARAM_LONG(vid)
		Z_PARAM_LONG(pid)
		Z_PARAM_LONG(mode)
		Z_PARAM_LONG(freq)
		Z_PARAM_LONG(endianess)
		Z_PARAM_LONG(iface)
		Z_PARAM_STR(description)
		Z_PARAM_STR(serial)
		Z_PARAM_LONG(index)
	ZEND_PARSE_PARAMETERS_END();

	if (!mpsse_open_args(vid, pid, mode, freq, endianess, iface, index, true)) {
		RETURN_THROWS();
	}
	mpsse_return_context(return_value, OpenIndex(
		(int) vid, (int) pid, (enum modes) mode, (int) freq, (int) endianess, (int) iface,
		mpsse_optional_str(description), mpsse_optional_str(serial), (int) index
	));
}

/* Releasing a context Close() already released is a no-op. */
ZEND_FUNCTION(Mpsse_Close)
{
	zend_object *obj;
	mpsse_context_obj *c;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();

	c = MPSSE_FROM(obj);
	if (c->ctx) {
		mpsse_release(c->ctx);
		c->ctx = NULL;
	}
}

/* }}} */

/* {{{ calls */

ZEND_FUNCTION(Mpsse_ErrorString)
{
	zend_object *obj;
	const char *error;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)

	error = ErrorString(ctx);
	RETURN_STRING(error ? error : "");
}

ZEND_FUNCTION(Mpsse_SetMode)
{
	zend_object *obj;
	zend_long endianess;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(endianess)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	if (!mpsse_endian_ok(endianess, 2)) {
		RETURN_THROWS();
	}
	RETURN_LONG(SetMode(ctx, (int) endianess));
}

ZEND_FUNCTION(Mpsse_EnableBitmode)
{
	zend_object *obj;
	zend_long tf;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(tf)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(tf, INT_MIN, INT_MAX, 2)
	EnableBitmode(ctx, (int) tf);
}

ZEND_FUNCTION(Mpsse_SetClock)
{
	zend_object *obj;
	zend_long freq;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(freq)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(freq, 0, UINT32_MAX, 2)
	RETURN_LONG(SetClock(ctx, (uint32_t) freq));
}

ZEND_FUNCTION(Mpsse_GetClock)
{
	zend_object *obj;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	RETURN_LONG(GetClock(ctx));
}

ZEND_FUNCTION(Mpsse_GetVid)
{
	zend_object *obj;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	RETURN_LONG(GetVid(ctx));
}

ZEND_FUNCTION(Mpsse_GetPid)
{
	zend_object *obj;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	RETURN_LONG(GetPid(ctx));
}

ZEND_FUNCTION(Mpsse_GetDescription)
{
	zend_object *obj;
	const char *description;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	description = GetDescription(ctx);
	RETURN_STRING(description ? description : "");
}

ZEND_FUNCTION(Mpsse_SetLoopback)
{
	zend_object *obj;
	zend_long enable;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(enable)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(enable, INT_MIN, INT_MAX, 2)
	RETURN_LONG(SetLoopback(ctx, (int) enable));
}

ZEND_FUNCTION(Mpsse_SetCSIdle)
{
	zend_object *obj;
	zend_long idle;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(idle)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(idle, INT_MIN, INT_MAX, 2)
	SetCSIdle(ctx, (int) idle);
}

ZEND_FUNCTION(Mpsse_Start)
{
	zend_object *obj;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	RETURN_LONG(Start(ctx));
}

ZEND_FUNCTION(Mpsse_Stop)
{
	zend_object *obj;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	RETURN_LONG(Stop(ctx));
}

ZEND_FUNCTION(Mpsse_Write)
{
	zend_object *obj;
	zend_string *data;
	zend_long size;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_STR(data)
		Z_PARAM_LONG(size)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	if (!mpsse_data_size(size, data, 3)) {
		RETURN_THROWS();
	}
	RETURN_LONG(Write(ctx, ZSTR_VAL(data), (int) size));
}

ZEND_FUNCTION(Mpsse_Read)
{
	zend_object *obj;
	zend_long size;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(size)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(size, 0, INT_MAX, 2)
	mpsse_return_buffer(return_value, Read(ctx, (int) size), size);
}

ZEND_FUNCTION(Mpsse_Transfer)
{
	zend_object *obj;
	zend_string *data;
	zend_long size;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_STR(data)
		Z_PARAM_LONG(size)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	if (!mpsse_data_size(size, data, 3)) {
		RETURN_THROWS();
	}
	mpsse_return_buffer(return_value, Transfer(ctx, ZSTR_VAL(data), (int) size), size);
}

ZEND_FUNCTION(Mpsse_GetAck)
{
	zend_object *obj;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	RETURN_LONG(GetAck(ctx));
}

ZEND_FUNCTION(Mpsse_SetAck)
{
	zend_object *obj;
	zend_long ack;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(ack)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(ack, INT_MIN, INT_MAX, 2)
	SetAck(ctx, (int) ack);
}

ZEND_FUNCTION(Mpsse_SendAcks)
{
	zend_object *obj;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	SendAcks(ctx);
}

ZEND_FUNCTION(Mpsse_SendNacks)
{
	zend_object *obj;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	SendNacks(ctx);
}

ZEND_FUNCTION(Mpsse_FlushAfterRead)
{
	zend_object *obj;
	zend_long tf;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(tf)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(tf, INT_MIN, INT_MAX, 2)
	FlushAfterRead(ctx, (int) tf);
}

ZEND_FUNCTION(Mpsse_PinHigh)
{
	zend_object *obj;
	zend_long pin;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(pin)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(pin, 0, NUM_GPIO_PINS - 1, 2)
	RETURN_LONG(PinHigh(ctx, (int) pin));
}

ZEND_FUNCTION(Mpsse_PinLow)
{
	zend_object *obj;
	zend_long pin;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(pin)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(pin, 0, NUM_GPIO_PINS - 1, 2)
	RETURN_LONG(PinLow(ctx, (int) pin));
}

ZEND_FUNCTION(Mpsse_SetDirection)
{
	zend_object *obj;
	zend_long direction;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(direction)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(direction, 0, UINT8_MAX, 2)
	RETURN_LONG(SetDirection(ctx, (uint8_t) direction));
}

ZEND_FUNCTION(Mpsse_WriteBits)
{
	zend_object *obj;
	zend_long bits, size;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(bits)
		Z_PARAM_LONG(size)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	if (!mpsse_in_range(bits, 0, UINT8_MAX, 2) || !mpsse_in_range(size, 0, 8, 3)) {
		RETURN_THROWS();
	}
	RETURN_LONG(WriteBits(ctx, (char) (unsigned char) bits, (int) size));
}

ZEND_FUNCTION(Mpsse_ReadBits)
{
	zend_object *obj;
	zend_long size;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(size)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(size, 1, 8, 2)
	RETURN_LONG((unsigned char) ReadBits(ctx, (int) size));
}

ZEND_FUNCTION(Mpsse_WritePins)
{
	zend_object *obj;
	zend_long data;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(data)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(data, 0, UINT8_MAX, 2)
	RETURN_LONG(WritePins(ctx, (uint8_t) data));
}

ZEND_FUNCTION(Mpsse_ReadPins)
{
	zend_object *obj;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	RETURN_LONG(ReadPins(ctx));
}

ZEND_FUNCTION(Mpsse_PinState)
{
	zend_object *obj;
	zend_long pin, state;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(pin)
		Z_PARAM_LONG(state)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	if (!mpsse_in_range(pin, 0, NUM_GPIO_PINS - 1, 2) || !mpsse_in_range(state, INT_MIN, INT_MAX, 3)) {
		RETURN_THROWS();
	}
	RETURN_LONG(PinState(ctx, (int) pin, (int) state));
}

ZEND_FUNCTION(Mpsse_Tristate)
{
	zend_object *obj;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		MPSSE_CTX_ARG(obj)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	RETURN_LONG(Tristate(ctx));
}

ZEND_FUNCTION(Mpsse_Version)
{
	ZEND_PARSE_PARAMETERS_NONE();
	RETURN_LONG((unsigned char) Version());
}

ZEND_FUNCTION(Mpsse_FastWrite)
{
	zend_object *obj;
	zend_string *data;
	zend_long size;
	int result;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_STR(data)
		Z_PARAM_LONG(size)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	if (!mpsse_data_size(size, data, 3)) {
		RETURN_THROWS();
	}
	pthread_mutex_lock(&mpsse_fast_mutex);
	result = FastWrite(ctx, ZSTR_VAL(data), (int) size);
	pthread_mutex_unlock(&mpsse_fast_mutex);
	RETURN_LONG(result);
}

ZEND_FUNCTION(Mpsse_FastRead)
{
	zend_object *obj;
	zend_long size;
	char *data = NULL;
	char unused = 0;
	int result;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_LONG(size)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	MPSSE_RANGE_OR_THROW(size, 0, INT_MAX, 2)

	if (size > 0) {
		data = emalloc((size_t) size);
		memset(data, 0, (size_t) size);
	}
	pthread_mutex_lock(&mpsse_fast_mutex);
	result = FastRead(ctx, size > 0 ? data : &unused, (int) size);
	pthread_mutex_unlock(&mpsse_fast_mutex);
	mpsse_return_fast(return_value, result, data != NULL ? data : "", size);
	if (data != NULL) {
		efree(data);
	}
}

ZEND_FUNCTION(Mpsse_FastTransfer)
{
	zend_object *obj;
	zend_string *wdata;
	zend_long size;
	char *rdata = NULL;
	char unused = 0;
	int result;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		MPSSE_CTX_ARG(obj)
		Z_PARAM_STR(wdata)
		Z_PARAM_LONG(size)
	ZEND_PARSE_PARAMETERS_END();
	MPSSE_CTX_OR_THROW(ctx, obj)
	if (!mpsse_data_size(size, wdata, 3)) {
		RETURN_THROWS();
	}

	if (size > 0) {
		rdata = emalloc((size_t) size);
		memset(rdata, 0, (size_t) size);
	}
	pthread_mutex_lock(&mpsse_fast_mutex);
	result = FastTransfer(ctx, ZSTR_VAL(wdata), size > 0 ? rdata : &unused, (int) size);
	pthread_mutex_unlock(&mpsse_fast_mutex);
	mpsse_return_fast(return_value, result, rdata != NULL ? rdata : "", size);
	if (rdata != NULL) {
		efree(rdata);
	}
}

/* }}} */

/* {{{ class */

ZEND_METHOD(Mpsse_MpsseContext, __construct) {}

ZEND_METHOD(Mpsse_MpsseContext, toArray)
{
	ZEND_PARSE_PARAMETERS_NONE();

	if (MPSSE_FROM(Z_OBJ_P(ZEND_THIS))->ctx == NULL) {
		zend_throw_error(NULL, "This MpsseContext was released by Close()");
		RETURN_THROWS();
	}
	mpsse_fields_array(Z_OBJ_P(ZEND_THIS), return_value);
}

/* }}} */

static void mpsse_module_startup(int module_number)
{
	register_mpsse_symbols(module_number);
	/* `do` is a PHP keyword, so the stub cannot declare this pin mask. */
	REGISTER_LONG_CONSTANT("Mpsse\\DO", DO, CONST_PERSISTENT);
}

PHP_MINIT_FUNCTION(mpsse)
{
#if defined(COMPILE_DL_MPSSE) && defined(ZTS)
	ZEND_TSRMLS_CACHE_UPDATE();
#endif
	mpsse_module_startup(module_number);

	mpsse_context_ce = register_class_Mpsse_MpsseContext();
	mpsse_context_ce->create_object = mpsse_context_create;
	memcpy(&mpsse_context_handlers, &std_object_handlers, sizeof(zend_object_handlers));
	mpsse_context_handlers.offset = XtOffsetOf(mpsse_context_obj, std);
	mpsse_context_handlers.free_obj = mpsse_context_free;
	mpsse_context_handlers.clone_obj = NULL;
	mpsse_live_handlers(&mpsse_context_handlers);

	return SUCCESS;
}

PHP_RINIT_FUNCTION(mpsse)
{
#if defined(COMPILE_DL_MPSSE) && defined(ZTS)
	ZEND_TSRMLS_CACHE_UPDATE();
#endif
	return SUCCESS;
}

PHP_MINFO_FUNCTION(mpsse)
{
	struct ftdi_version_info library = ftdi_get_library_version();
	unsigned char version = (unsigned char) Version();
	char libmpsse_version[16];

	snprintf(libmpsse_version, sizeof(libmpsse_version), "%u.%u", (unsigned) (version >> 4), (unsigned) (version & 0x0F));

	php_info_print_table_start();
	php_info_print_table_row(2, "mpsse support", "enabled");
	php_info_print_table_row(2, "Version", PHP_MPSSE_VERSION);
	php_info_print_table_row(2, "libmpsse", libmpsse_version);
	php_info_print_table_row(2, "libftdi1", library.version_str ? library.version_str : "");
	php_info_print_table_end();
}

zend_module_entry mpsse_module_entry = {
	STANDARD_MODULE_HEADER,
	"mpsse",
	ext_functions,
	PHP_MINIT(mpsse),
	NULL,
	PHP_RINIT(mpsse),
	NULL,
	PHP_MINFO(mpsse),
	PHP_MPSSE_VERSION,
	STANDARD_MODULE_PROPERTIES
};

#ifdef COMPILE_DL_MPSSE
# ifdef ZTS
ZEND_TSRMLS_CACHE_DEFINE()
# endif
ZEND_GET_MODULE(mpsse)
#endif
