#include <unity.h>
#include "ema_filter.h"

void setUp(void) {}
void tearDown(void) {}

void test_ema_initializes_with_first_sample(void)
{
    EmaFilter filter;
    filter.alpha = 0.25f;

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 42.0f, filter.update(42.0f));
}

void test_ema_applies_alpha_0_25(void)
{
    EmaFilter filter;
    filter.alpha = 0.25f;

    filter.update(100.0f);
    // 0.25 * 60 + 0.75 * 100 = 15 + 75 = 90.0
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 90.0f, filter.update(60.0f));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_ema_initializes_with_first_sample);
    RUN_TEST(test_ema_applies_alpha_0_25);
    return UNITY_END();
}
