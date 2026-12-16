#include "unity.h"

#if CONFIG_IDF_TARGET_LINUX
#include <stdlib.h>
#endif

void app_main(void)
{
#if CONFIG_IDF_TARGET_LINUX
    UNITY_BEGIN();
    unity_run_all_tests();
    exit(UNITY_END());
#else
    unity_run_menu();
#endif
}
