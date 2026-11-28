/*  This is ll-api.c Calling libdwarf.
    This test code is hereby placed into the PUBLIC DOMAIN
    for anyone to use for any purpose.  */

/*  Run this code against a compiled ll.c */

#include <stdio.h>
#include <string.h> /* strcmp */
#include "dwarf.h"
#include "libdwarf.h"

static int verbose = 0;
#define TRUE 1
#define FALSE 0

static void
print_expression_overview(Dwarf_Debug dbg,
    Dwarf_Small*exprdata,
    Dwarf_Unsigned exproff,
    Dwarf_Unsigned expr_len,
    Dwarf_Half addrsize,
    Dwarf_Half offsize,
    Dwarf_Half ver,Dwarf_Error *error)
{
    Dwarf_Loc_Head_c loc_head = 0;
    Dwarf_Unsigned loc_listlen = 0;
    int res = 0;
    Dwarf_Unsigned curindex   = 0;
    Dwarf_Small     lle_value = 0;
    Dwarf_Unsigned  rawlowpc  = 0;
    Dwarf_Unsigned  rawhipc   = 0;
    Dwarf_Bool      debug_addr_unavailable = TRUE;
    Dwarf_Unsigned  lowpc_cooked = 0;
    Dwarf_Unsigned  hipc_cooked  = 0;
    Dwarf_Unsigned  locexpr_op_count  = 0;
    Dwarf_Locdesc_c locentry          = 0;
    Dwarf_Small     loclist_source    = 0;
    Dwarf_Unsigned  expression_offset = 0;
    Dwarf_Unsigned  locdesc_offset    = 0;

    res = dwarf_loclist_from_expr_c(dbg,exprdata,expr_len,addrsize,offsize,(Dwarf_Half)ver,
                   &loc_head,&loc_listlen,error);
    if ( res == DW_DLV_ERROR) {
        printf(" Unable to generate loclist: ERROR");
        return;
    } else if ( res == DW_DLV_NO_ENTRY) {
        printf(" Unable to generate loclist: NO_ENTRY");
        return;
    }
    printf("    Expr list len %lld\n",loc_listlen);
    /*  loc_listlen will aways be 1 here */
    res =    dwarf_get_locdesc_entry_d(loc_head,
        0, /* Data from 0th LocDesc, the only entry */
        &lle_value,
        &rawlowpc, &rawhipc,
        &debug_addr_unavailable,
        &lowpc_cooked, &hipc_cooked, 
        &locexpr_op_count,
        &locentry, 
        &loclist_source,
        &expression_offset,
        &locdesc_offset,
        error);
    if ( res == DW_DLV_ERROR) {
        dwarf_dealloc_loc_head_c(loc_head);
        printf(" Unable to get expressions: ERROR");
        return;
    } else if ( res == DW_DLV_NO_ENTRY) {
        dwarf_dealloc_loc_head_c(loc_head);
        printf(" Unable to get espressions: NO_ENTRY");
        return;
    }
    printf("    Number of ops : %llu\n", locexpr_op_count);
    printf("    expr offset   : 0x%llx\n", expression_offset+exproff);
    dwarf_dealloc_loc_head_c(loc_head);
}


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
        if (!strcmp(arg,"-v")) {
            ++verbose;
            continue;
        }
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
        Dwarf_Unsigned headeroffset, entryct, offofoffsarray, offfirst, offpastlast;
        Dwarf_Small offsetsz, extensionsz, addrsz,segselsz ; unsigned int ver;

        res = dwarf_get_loclist_context_basics(dbg, c,
            &headeroffset, &offsetsz, &extensionsz, &ver,
            &addrsz, &segselsz, &entryct, &offofoffsarray, &offfirst, &offpastlast, &err);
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
        printf("Context %lld header offset 0x%llx offsz %u DWver %u \n",
              c,headeroffset,offsetsz,ver);
        printf("  Addrsz %u entrycount %lld offsetarray at %llu "
             "firstle 0x%llx pastlast 0x%llx\n",
              addrsz, entryct, offofoffsarray,offfirst,offpastlast);
        for (Dwarf_Unsigned offset = offfirst; offset < offpastlast; ) {
            unsigned int len = 0, kind = 0;
            Dwarf_Unsigned o1, o2, blocksz = 0, exproff = 0;
            Dwarf_Small *exprdata = 0;
            const char *llename = "<no lle name>";

            res = dwarf_get_loclist_lle(dbg, c, offset,
                offpastlast, &len, &kind,
                &o1, &o2, &blocksz, &exproff, &exprdata, &err);
            if (res == DW_DLV_NO_ENTRY) {
                printf("FAIL no loclist_lle at off 0x%llx \n",offset);
                dwarf_finish(dbg);
                return 1;
            } else if (res == DW_DLV_ERROR) {
                printf("FAIL no loclist_lle at off 0x%llx msg: %s\n",
                    offset, dwarf_errmsg(err));
                dwarf_dealloc_error(dbg,err);
                dwarf_finish(dbg);
                return 1;
            }
            dwarf_get_LLE_name(kind,&llename);
            {
                if (kind == DW_LLE_end_of_list) {
                    if (verbose) {
                        printf("entry 0x%08llx kind %1u %-25s \n",
                            (unsigned long long)offset, kind,llename);
                    }
                } else {
                    printf("entry 0x%08llx kind %1u %-25s len %2u: expr_ops_offset "
                        "0x%04llx blocksize %2llu first-op 0x%02x\n",
                        (unsigned long long)offset, kind,llename, len,
                        (unsigned long long)exproff,
                        (unsigned long long)blocksz, exprdata?exprdata[0]:0);
                    printf("      pair value  0x%llx     0x%llx\n",o1,o2);
                    if (verbose) {
                        print_expression_overview(dbg,exprdata,exproff,blocksz,addrsz,offsetsz,ver,&err);
                    }
                }
            } 
	    offset += len;
        }
    }
    dwarf_finish(dbg);
    return 0;
}
