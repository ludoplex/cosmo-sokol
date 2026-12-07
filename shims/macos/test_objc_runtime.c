/*
 * test_objc_runtime.c - smoke test for objc_runtime.c
 *
 * Build:  cosmocc -mcosmo -I shims/macos -o test_objc_runtime.com \
 *             shims/macos/test_objc_runtime.c shims/macos/objc_runtime.c
 * Run:    ./test_objc_runtime.com
 *
 * On macOS (Apple Silicon) it loads libobjc and Foundation, sends real messages
 * and checks the results. On every other OS objc_init() must refuse, and the test
 * passes after it checks that.
 * Exit status: 0 = pass, 1 = a check failed.
 */
#include "objc_runtime.h"
#include <cosmo.h>
#include <stdio.h>
#include <string.h>

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            return 1; \
        } \
    } while (0)

int main(void) {
    if (!IsXnu()) {
        CHECK(objc_init() == -1);
        CHECK(!objc_is_initialized());
        printf("PASS (not macOS: objc_init refused, as designed)\n");
        return 0;
    }

    CHECK(objc_init() == 0);
    CHECK(objc_is_initialized());
    CHECK(objc_init() == 0);                      /* second call is a no-op */
    CHECK(objc_load_framework("Foundation") != NULL);

    /* C string -> NSString -> C string */
    id s = objc_nsstring("cosmo-sokol");
    CHECK(s != NULL);
    const char *back = objc_cstring(s);
    CHECK(back != NULL && strcmp(back, "cosmo-sokol") == 0);

    /* an integer-returning message: [s length] */
    NSUInteger len = ((NSUInteger (*)(id, SEL))objc_msgSend_fn)(s, sel_registerName_fn("length"));
    CHECK(len == 11);

    /* a floating-point return: [[NSNumber numberWithDouble:2.5] doubleValue] */
    Class NSNumber_class = objc_getClass_fn("NSNumber");
    CHECK(NSNumber_class != NULL);
    id num = ((id (*)(id, SEL, double))objc_msgSend_fn)(
        (id)NSNumber_class, sel_registerName_fn("numberWithDouble:"), 2.5);
    CHECK(num != NULL);
    double d = ((double (*)(id, SEL))objc_msgSend_fn)(num, sel_registerName_fn("doubleValue"));
    CHECK(d == 2.5);

    /* a class made at run time, with one C method */
    Class cls = objc_create_class("CosmoSokolTestObject", "NSObject");
    CHECK(cls != NULL);
    CHECK(strcmp(sel_getName_fn(sel_registerName_fn("length")), "length") == 0);

    printf("PASS (macOS: libobjc + Foundation loaded, 4 message sends checked)\n");
    return 0;
}
