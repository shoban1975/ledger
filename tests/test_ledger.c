/* Behavior tests for the ledger library. These are off-limits during the
 * refactor: do not edit, do not delete. They lock the externally-visible
 * behavior that must stay unchanged.
 */

#include "ledger.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define FIXTURE "tests/fixtures/sample.csv"

static void test_process_ledger_full_output(void)
{
    ledger_summary_t s;
    int rc = process_ledger(FIXTURE, 7, &s);
    assert(rc == 0);
    assert(s.n_lines == 3);

    /* A1: 3 * 750 = 2250; fee = (2250 * 11 + 50) / 100 = 248; net = 2002 */
    assert(strcmp(s.lines[0].account, "A1") == 0);
    assert(s.lines[0].subtotal_cents == 2250);
    assert(s.lines[0].fee_cents == 248);
    assert(s.lines[0].net_cents == 2002);

    /* B2: 3 * 1200 = 3600; fee = (3600 * 5 + 50) / 100 = 180; net = 3420 */
    assert(strcmp(s.lines[1].account, "B2") == 0);
    assert(s.lines[1].subtotal_cents == 3600);
    assert(s.lines[1].fee_cents == 180);
    assert(s.lines[1].net_cents == 3420);

    /* C3: 2 * 2499 = 4998; fee = (4998 * 13 + 50) / 100 = 650; net = 4348 */
    assert(strcmp(s.lines[2].account, "C3") == 0);
    assert(s.lines[2].subtotal_cents == 4998);
    assert(s.lines[2].fee_cents == 650);
    assert(s.lines[2].net_cents == 4348);

    /* totals: 2002 + 3420 + 4348 = 9770; tax = (9770 * 7 + 50) / 100 = 684 */
    assert(s.total_net_cents == 9770);
    assert(s.tax_cents == 684);
    assert(s.grand_total_cents == 10454);
}

static void test_legacy_dump_byte_identical(void)
{
    char buf[1024];
    int n = format_legacy_dump(FIXTURE, 7, buf, sizeof(buf));
    assert(n > 0);

    const char *expected =
        "A1\tqty=3\tsubtotal=2250\tfee=248\tnet=2002\n"
        "B2\tqty=3\tsubtotal=3600\tfee=180\tnet=3420\n"
        "C3\tqty=2\tsubtotal=4998\tfee=650\tnet=4348\n"
        "TOTAL_NET=9770\n"
        "TAX=684\n"
        "GRAND=10454\n";
    size_t elen = strlen(expected);
    assert((size_t)n == elen);
    assert(memcmp(buf, expected, elen) == 0);
}

static void test_tax_is_half_up(void)
{
    ledger_summary_t s;

    /* 0% -> 0 */
    assert(process_ledger(FIXTURE, 0, &s) == 0);
    assert(s.total_net_cents == 9770);
    assert(s.tax_cents == 0);
    assert(s.grand_total_cents == 9770);

    /* 1% -> (9770 * 1 + 50) / 100 = 9820 / 100 = 98 */
    assert(process_ledger(FIXTURE, 1, &s) == 0);
    assert(s.tax_cents == 98);
    assert(s.grand_total_cents == 9868);

    /* 50% -> (9770 * 50 + 50) / 100 = 488550 / 100 = 4885 */
    assert(process_ledger(FIXTURE, 50, &s) == 0);
    assert(s.tax_cents == 4885);
    assert(s.grand_total_cents == 14655);
}

int main(void)
{
    test_process_ledger_full_output();
    test_legacy_dump_byte_identical();
    test_tax_is_half_up();
    printf("ALL TESTS PASSED (3 / 3)\n");
    return 0;
}
