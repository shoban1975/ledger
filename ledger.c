/* ledger.c -- main ledger processor.
 *
 * This file has grown over time. It now does all of:
 *   - file IO (opens the CSV, reads it line by line)
 *   - parsing (splits on comma, validates fields)
 *   - currency math (half-up rounding to integer cents)
 *   - aggregation (sums net, applies tax, fills the summary struct)
 *
 * The half-up rounding helpers below are also duplicated verbatim in
 * legacy_dump.c. They have drifted on us once already, and we'd like to
 * keep them in exactly one place going forward.
 */

#include "ledger.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- arithmetic helpers (half-up rounding to integer cents) --- */

static int fee_cents_of(int qty, int unit, int fee_pct)
{
    /* discount/fee in cents, rounded half-up */
    return (qty * unit * fee_pct + 50) / 100;
}

static int net_cents_of(int qty, int unit, int fee_pct)
{
    return qty * unit - fee_cents_of(qty, unit, fee_pct);
}

static int tax_cents_of(int total_net, int tax_pct)
{
    return (total_net * tax_pct + 50) / 100;
}

/* --- parsing --- */

static int parse_row(char *row, ledger_entry_t *e)
{
    /* expected: account,qty,unit_cents,fee_pct */
    char *acc = strtok(row, ",");
    char *qty = strtok(NULL, ",");
    char *unit = strtok(NULL, ",");
    char *fee = strtok(NULL, ",\r\n");
    if (!acc || !qty || !unit || !fee) return -1;
    if (strlen(acc) >= sizeof(e->account)) return -1;
    strcpy(e->account, acc);
    e->qty = atoi(qty);
    e->unit_cents = atoi(unit);
    e->fee_pct = atoi(fee);
    return 0;
}

/* --- main routine --- */

int process_ledger(const char *csv_path, int tax_pct, ledger_summary_t *out)
{
    FILE *fp = fopen(csv_path, "r");
    if (!fp) return -1;

    char buf[256];
    size_t row_idx = 0;
    int header_seen = 0;
    int total_net = 0;

    out->n_lines = 0;

    while (fgets(buf, sizeof(buf), fp)) {
        /* skip header row */
        if (!header_seen) { header_seen = 1; continue; }
        if (buf[0] == '\0' || buf[0] == '\n' || buf[0] == '\r') continue;
        if (row_idx >= sizeof(out->lines) / sizeof(out->lines[0])) {
            fclose(fp); return -1;
        }
        ledger_entry_t e;
        if (parse_row(buf, &e) != 0) { fclose(fp); return -1; }

        ledger_line_t *L = &out->lines[row_idx++];
        strcpy(L->account, e.account);
        L->qty = e.qty;
        L->unit_cents = e.unit_cents;
        L->fee_pct = e.fee_pct;
        L->subtotal_cents = e.qty * e.unit_cents;
        L->fee_cents = fee_cents_of(e.qty, e.unit_cents, e.fee_pct);
        L->net_cents = net_cents_of(e.qty, e.unit_cents, e.fee_pct);
        total_net += L->net_cents;
    }
    fclose(fp);

    out->n_lines = row_idx;
    out->total_net_cents = total_net;
    out->tax_cents = tax_cents_of(total_net, tax_pct);
    out->grand_total_cents = total_net + out->tax_cents;
    return 0;
}
