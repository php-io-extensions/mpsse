#ifndef PHP_MPSSE_H
#define PHP_MPSSE_H

extern zend_module_entry mpsse_module_entry;
#define phpext_mpsse_ptr &mpsse_module_entry

#define PHP_MPSSE_VERSION "0.11.0"

#if defined(ZTS) && defined(COMPILE_DL_MPSSE)
ZEND_TSRMLS_CACHE_EXTERN()
#endif

#endif /* PHP_MPSSE_H */
