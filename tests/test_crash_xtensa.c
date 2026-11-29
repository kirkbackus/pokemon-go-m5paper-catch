#define CONFIG_IDF_TARGET_ARCH_XTENSA 1
#include "../components/pgpemu/src/crash_report.c"
#include <assert.h>
#include <stdio.h>

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
int main(void) {
    core_dump_check_result = ESP_OK;
    core_dump_stub_summary.exc_pc = 0x42012345;
    core_dump_stub_summary.ex_info.exc_cause = 28;
    core_dump_stub_summary.ex_info.exc_vaddr = 0xDEADBEEF;
    core_dump_stub_summary.ex_info.exc_a[0] = 0x82034567;
    core_dump_stub_summary.ex_info.exc_a[1] = 0x3FC98765;
    core_dump_stub_summary.exc_bt_info.depth = 2;
    core_dump_stub_summary.exc_bt_info.bt[0] = 0x42012345;
    core_dump_stub_summary.exc_bt_info.bt[1] = 0x42034567;
    crash_report_init();
    uint8_t out[CRASH_REPORT_MAX_LEN];
    assert(crash_report_encode(out, sizeof(out)) == CRASH_REPORT_FIXED_LEN + 8);
    assert(le32(out + 1) == 28 && le32(out + 5) == 0xDEADBEEF);
    assert(le32(out + 9) == 0x42012345 && le32(out + 13) == 0x82034567 && le32(out + 17) == 0x3FC98765);
    assert(out[46] == 2 && le32(out + 47) == 0x42012345 && le32(out + 51) == 0x42034567);
    core_dump_stub_summary.exc_bt_info.depth = 99;
    crash_report_init();
    assert(crash_report_encode(out, sizeof(out)) == CRASH_REPORT_MAX_LEN);
    assert(out[46] == CRASH_REPORT_MAX_PCS);
    puts("Xtensa crash-register mapping and backtrace bounds passed");
}
