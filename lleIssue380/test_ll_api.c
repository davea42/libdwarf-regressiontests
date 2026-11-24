/*  This is ll-api.c Calling libdwarf.
    This test code is hereby placed into the PUBLIC DOMAIN
    for anyone to use for any purpose.  */

/*  Run this code against a compiled ll.c */

#include <stdio.h>
#include "libdwarf.h"

int
main(int argc, char **argv) {
    int i = 1;
    char *path = 0;
    Dwarf_Debug dbg = 0;
    Dwarf_Error err = 0;
    Dwarf_Unsigned n = 0;
    int res = 0;

    for ( ; i < argc; ++i) {
        char *arg = argv[i];
        if ( arg[0] == '-') {
            /* Skip all options */
            continue;
        }
        path = arg;
        /* Only accepting a single file */
    }
    if (!path) {
        printf("FAIL lleIssue380/test_ll_api no path given\n");
        return 1;
    }

    res = dwarf_init_path(path, 0, 0, DW_GROUPNUMBER_ANY,
        0, 0, &dbg, &err);
    if (res == DW_DLV_NO_ENTRY) {
        printf("FAIL no entry test_ll_api dwarf_init_path \n");
        return 1;
    } else if (res == DW_DLV_ERROR) {
        printf("FAIL no entry test_ll_api dwarf_init_path "
            "msg: %s\n",
            dwarf_errmsg(err));
        dwarf_dealloc_error(dbg,err);
        dwarf_finish(dbg);
        return 1;
    }
    res = dwarf_load_loclists(dbg, &n, &err);
    if (res == DW_DLV_NO_ENTRY) {
        printf("FAIL no loclists \n");
        dwarf_finish(dbg);
        return 1;
    } else if (res == DW_DLV_ERROR) {
        printf("FAIL loclists error msg: %s\n",
            dwarf_errmsg(err));
        dwarf_dealloc_error(dbg,err);
        dwarf_finish(dbg);
        return 1;
    }
    for (Dwarf_Unsigned c = 0; c < n; c++) {
        Dwarf_Unsigned ho, cnt, ooa, first, past;
        Dwarf_Small osz, esz, asz, ssz; unsigned int ver;
        res = dwarf_get_loclist_context_basics(dbg, c,
            &ho, &osz, &esz, &ver,
            &asz, &ssz, &cnt, &ooa, &first, &past, &err);
        if (res == DW_DLV_NO_ENTRY) {
            printf("FAIL no context basics \n");
            dwarf_finish(dbg);
            return 1;
        } else if (res == DW_DLV_ERROR) {
            printf("FAIL context_basics error msg: %s\n",
                dwarf_errmsg(err));
            dwarf_dealloc_error(dbg,err);
            dwarf_finish(dbg);
            return 1;
        }
        for (Dwarf_Unsigned off = first; off < past; ) {
            unsigned int len = 0, kind = 0;
            Dwarf_Unsigned o1, o2, bs = 0, eo = 0;
            Dwarf_Small *ed = 0;
            res = dwarf_get_loclist_lle(dbg, c, off,
                past, &len, &kind,
                &o1, &o2, &bs, &eo, &ed, &err);
            if (res == DW_DLV_NO_ENTRY) {
                printf("FAIL no loclist_lle at off 0x%llx \n",off);
                dwarf_finish(dbg);
                return 1;
            } else if (res == DW_DLV_ERROR) {
                printf("FAIL no loclist_lle at off 0x%llx msg: %s\n",
                    off, dwarf_errmsg(err));
                dwarf_dealloc_error(dbg,err);
                dwarf_finish(dbg);
                return 1;
            }
            if (bs) {
                printf("entry 0x%08llx kind %4u len %2u: expr_ops_offset "
                    "0x%04llx blocksize %2llu first-op 0x%02x\n",
                    (unsigned long long)off, kind, len,
                    (unsigned long long)eo,
                    (unsigned long long)bs, ed[0]);
            } else {
                /*  empty item  printf("FAIL? local item bs is zero\n"); */
            }
            off += len;
        }
    }
    dwarf_finish(dbg);
    return 0;
}
