#ifndef LEDGER_H
#define LEDGER_H

#include <stddef.h>

/* A single ledger entry, parsed from one CSV row. */
typedef struct {
    char account[16];
    int qty;
    int unit_cents;
    int fee_pct;
} ledger_entry_t;

/* Per-entry derived numbers, in integer cents. */
typedef struct {
    char account[16];
    int qty;
    int unit_cents;
    int fee_pct;
    int subtotal_cents;
    int fee_cents;
    int net_cents;
} ledger_line_t;

/* Aggregated result of processing a ledger CSV. */
typedef struct {
    ledger_line_t lines[32];
    size_t n_lines;
    int total_net_cents;
    int tax_cents;
    int grand_total_cents;
} ledger_summary_t;

/* Parse the CSV at `csv_path` and fill `out`. tax_pct is applied to total_net.
 * Returns 0 on success, non-zero on error (file not found, malformed row,
 * too many rows). */
int process_ledger(const char *csv_path, int tax_pct, ledger_summary_t *out);

/* Format the legacy plain-text dump consumed by the old reporting tool.
 * Writes at most `bufsz` bytes (including trailing '\0') into `buf`.
 * Returns the number of bytes written (excluding the '\0'), or -1 on error.
 * The output format is fixed and must remain byte-identical:
 *   <account>\tqty=<n>\tsubtotal=<c>\tfee=<c>\tnet=<c>\n  (one per line)
 *   TOTAL_NET=<c>\n
 *   TAX=<c>\n
 *   GRAND=<c>\n
 */
int format_legacy_dump(const char *csv_path, int tax_pct, char *buf, size_t bufsz);

#endif /* LEDGER_H */
