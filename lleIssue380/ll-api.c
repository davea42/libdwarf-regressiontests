/*  This is ll-api.c Calling libdwarf.
    This test code is hereby placed into the PUBLIC DOMAIN
    for anyone to use for any purpose.  */


/*  Run this code against a compiled ll.c */

#include <stdio.h>
#include "libdwarf.h"


int main(int argc, char **argv) {
    Dwarf_Debug dbg = 0; Dwarf_Error err = 0; Dwarf_Unsigned n = 0;
    if (dwarf_init_path(argv[1], 0, 0, DW_GROUPNUMBER_ANY, 
        0, 0, &dbg, &err) != DW_DLV_OK) return 1;
    if (dwarf_load_loclists(dbg, &n, &err) != DW_DLV_OK) {
        printf("no loclists\n"); return 1; 
        }
    for (Dwarf_Unsigned c = 0; c < n; c++) {
        Dwarf_Unsigned ho, cnt, ooa, first, past; 
        Dwarf_Small osz, esz, asz, ssz; unsigned int ver;
        dwarf_get_loclist_context_basics(dbg, c, &ho, &osz, &esz, &ver, 
            &asz, &ssz, &cnt, &ooa, &first, &past, &err);
        for (Dwarf_Unsigned off = first; off < past; ) {
            unsigned int len = 0, kind = 0; 
            Dwarf_Unsigned o1, o2, bs = 0, eo = 0; Dwarf_Small *ed = 0;
            if (dwarf_get_loclist_lle(dbg, c, off, past, &len, &kind, 
                 &o1, &o2, &bs, &eo, &ed, &err) != DW_DLV_OK) break;

            if (bs) { 
                printf("entry 0x%llx kind %u len %u: expr_ops_offset "
                    "0x%llx blocksize %llu first-op 0x%02x\n",
                    (unsigned long long)off, kind, len, (unsigned long long)eo,
                    (unsigned long long)bs, ed[0]); 
            }
            off += len;
        }
    }
    dwarf_finish(dbg); return 0;
}
