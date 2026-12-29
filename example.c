#include <stdio.h>
#include <funchook.h>

static int target_value = 42;

static int get_value(void)
{
    return target_value;
}

static int hook_get_value(void)
{
    printf("[hook] get_value() called, returning 999\n");
    return 999;
}

int main(void)
{
    funchook_t *fc = funchook_create();
    if (!fc) {
        printf("funchook_create failed\n");
        return 1;
    }

    void *orig = get_value;
    int err = funchook_prepare(fc, &orig, hook_get_value);
    if (err != 0) {
        printf("funchook_prepare failed: %s\n", funchook_error_message(fc));
        funchook_destroy(fc);
        return 1;
    }

    printf("before hook: get_value() = %d\n", get_value());

    err = funchook_install(fc, 0);
    if (err != 0) {
        printf("funchook_install failed: %s\n", funchook_error_message(fc));
        funchook_destroy(fc);
        return 1;
    }

    printf("after hook:  get_value() = %d\n", get_value());

    funchook_uninstall(fc, 0);
    printf("after uninstall: get_value() = %d\n", get_value());

    funchook_destroy(fc);
    return 0;
}
