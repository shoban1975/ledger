/* Tiny CLI: prints the legacy dump for a CSV file.
 * Usage: ledger_run <csv-path> <tax-pct>
 */

#include "ledger.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s <csv> <tax_pct>\n", argv[0]);
        return 2;
    }
    char buf[4096];
    int n = format_legacy_dump(argv[1], atoi(argv[2]), buf, sizeof(buf));
    if (n < 0) { fprintf(stderr, "error formatting dump\n"); return 1; }
    fwrite(buf, 1, (size_t)n, stdout);
    return 0;
}
