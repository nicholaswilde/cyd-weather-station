#include <unity.h>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>
#include <string>

#include "../mocks/mocks.cpp"
#include "../../src/time_utils.cpp"

void setUp(void) {
    settings.setTimezone("UTC");
}

void tearDown(void) {
    settings.setTimezone("UTC");
}

static std::string readTimeUtilsSource() {
    const char* candidates[] = {
        "src/time_utils.cpp",
        "../../src/time_utils.cpp",
    };
    for (const char* path : candidates) {
        std::ifstream ifs(path);
        if (ifs.is_open()) {
            std::ostringstream oss;
            oss << ifs.rdbuf();
            return oss.str();
        }
    }

    std::string file_path(__FILE__);
    const std::string suffix = "tests/test_time_utils/test_time_utils.cpp";
    size_t pos = file_path.rfind(suffix);
    if (pos != std::string::npos) {
        std::ifstream ifs(file_path.substr(0, pos) + "src/time_utils.cpp");
        if (ifs.is_open()) {
            std::ostringstream oss;
            oss << ifs.rdbuf();
            return oss.str();
        }
    }
    return "";
}

void test_asia_vladivostok_offset_and_local_time(void) {
    settings.setTimezone("Asia/Vladivostok");

    // 2026-06-15 16:30:00 UTC -> 2026-06-16 02:30:00 +10 (Asia/Vladivostok)
    const time_t utc_ts = 1781541000;
    TEST_ASSERT_EQUAL_INT32(36000L, getTimezoneOffsetSeconds(utc_ts));

    char date_str[16] = {};
    int local_hour = -1;
    TEST_ASSERT_TRUE(getLocalDateStringFromTimestamp(utc_ts, date_str, sizeof(date_str), &local_hour));
    TEST_ASSERT_EQUAL_STRING("2026-06-16", date_str);
    TEST_ASSERT_EQUAL_INT(2, local_hour);

    char today[16] = {};
    char tomorrow[16] = {};
    TEST_ASSERT_TRUE(getLocalDateStrings(today, sizeof(today), tomorrow, sizeof(tomorrow), utc_ts));
    TEST_ASSERT_EQUAL_STRING("2026-06-16", today);
    TEST_ASSERT_EQUAL_STRING("2026-06-17", tomorrow);

    struct tm info = {};
    time_t before = time(nullptr);
    TEST_ASSERT_TRUE(getLocalTimeWrapper(&info));
    time_t after = time(nullptr);

    time_t expected_before_ts = before + 36000L;
    time_t expected_after_ts = after + 36000L;
    struct tm tm_before = {};
    struct tm tm_after = {};
    gmtime_r(&expected_before_ts, &tm_before);
    gmtime_r(&expected_after_ts, &tm_after);

    bool matches_before = (info.tm_year == tm_before.tm_year &&
                           info.tm_mon == tm_before.tm_mon &&
                           info.tm_mday == tm_before.tm_mday &&
                           info.tm_hour == tm_before.tm_hour &&
                           info.tm_min == tm_before.tm_min);
    bool matches_after = (info.tm_year == tm_after.tm_year &&
                          info.tm_mon == tm_after.tm_mon &&
                          info.tm_mday == tm_after.tm_mday &&
                          info.tm_hour == tm_after.tm_hour &&
                          info.tm_min == tm_after.tm_min);
    TEST_ASSERT_TRUE(matches_before || matches_after);
}

void test_extended_only_timezones(void) {
    const time_t utc_ts = 1781541000;

    settings.setTimezone("Europe/Istanbul");
    TEST_ASSERT_EQUAL_INT32(10800L, getTimezoneOffsetSeconds(utc_ts));

    settings.setTimezone("Asia/Yakutsk");
    TEST_ASSERT_EQUAL_INT32(32400L, getTimezoneOffsetSeconds(utc_ts));

    settings.setTimezone("UTC");
    TEST_ASSERT_EQUAL_INT32(0L, getTimezoneOffsetSeconds(utc_ts));
}

void test_parse_utc_dt_txt(void) {
    TEST_ASSERT_EQUAL_INT64(1781541000, parseUtcDtTxt("2026-06-15 16:30:00"));
}

void test_firmware_uses_extended_zone_manager(void) {
    std::string src = readTimeUtilsSource();
    TEST_ASSERT_FALSE(src.empty());
    TEST_ASSERT_TRUE(src.find("ExtendedZoneProcessorCache") != std::string::npos);
    TEST_ASSERT_TRUE(src.find("ExtendedZoneManager") != std::string::npos);
    TEST_ASSERT_TRUE(src.find("zonedbx::kZoneAndLinkRegistrySize") != std::string::npos);
    TEST_ASSERT_TRUE(src.find("zonedbx::kZoneAndLinkRegistry") != std::string::npos);
    TEST_ASSERT_TRUE(src.find("BasicZoneManager") == std::string::npos);
    TEST_ASSERT_TRUE(src.find("zonedb::") == std::string::npos);
}

int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_asia_vladivostok_offset_and_local_time);
    RUN_TEST(test_extended_only_timezones);
    RUN_TEST(test_parse_utc_dt_txt);
    RUN_TEST(test_firmware_uses_extended_zone_manager);
    return UNITY_END();
}
