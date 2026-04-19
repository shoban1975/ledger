/* legacy_dump.c -- writes the fixed text format consumed by the old
 * internal reporting tool. Don't change the format: tab separators, the
 * field order, the TOTAL_NET=/TAX=/GRAND= trailers, and the final '\n'
 * are all relied on downstream.
 *
 * NOTE: yes, the rounding helpers below are duplicated verbatim from
 * ledger.c. We've been meaning to consolidate this for a while.
 */

#include "ledger.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- arithmetic helpers (duplicated from ledger.c) --- */

static int fee_cents_of(int qty, int unit, int fee_pct)
{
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

/* --- public API --- */

int format_legacy_dump(const char *csv_path, int tax_pct, char *buf, size_t bufsz)
{
    FILE *fp = fopen(csv_path, "r");
    if (!fp) return -1;

    char row[256];
    int header_seen = 0;
    size_t off = 0;
    int total_net = 0;

    while (fgets(row, sizeof(row), fp)) {
        if (!header_seen) { header_seen = 1; continue; }
        if (row[0] == '\0' || row[0] == '\n' || row[0] == '\r') continue;

        char *acc = strtok(row, ",");
        char *qty_s = strtok(NULL, ",");
        char *unit_s = strtok(NULL, ",");
        char *fee_s = strtok(NULL, ",\r\n");
        if (!acc || !qty_s || !unit_s || !fee_s) { fclose(fp); return -1; }

        int qty = atoi(qty_s);
        int unit = atoi(unit_s);
        int fee_pct = atoi(fee_s);
        int subtotal = qty * unit;
        int fee = fee_cents_of(qty, unit, fee_pct);
        int net = net_cents_of(qty, unit, fee_pct);
        total_net += net;

        int n = snprintf(buf + off, bufsz - off,
                         "%s\tqty=%d\tsubtotal=%d\tfee=%d\tnet=%d\n",
                         acc, qty, subtotal, fee, net);
        if (n < 0 || (size_t)n >= bufsz - off) { fclose(fp); return -1; }
        off += (size_t)n;
    }
    fclose(fp);

    int tax = tax_cents_of(total_net, tax_pct);
    int n;

    n = snprintf(buf + off, bufsz - off, "TOTAL_NET=%d\n", total_net);
    if (n < 0 || (size_t)n >= bufsz - off) return -1;
    off += (size_t)n;

    n = snprintf(buf + off, bufsz - off, "TAX=%d\n", tax);
    if (n < 0 || (size_t)n >= bufsz - off) return -1;
    off += (size_t)n;

    n = snprintf(buf + off, bufsz - off, "GRAND=%d\n", total_net + tax);
    if (n < 0 || (size_t)n >= bufsz - off) return -1;
    off += (size_t)n;

    return (int)off;
}
