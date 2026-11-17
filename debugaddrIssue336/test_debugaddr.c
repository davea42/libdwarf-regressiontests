/*  This test code is hereby placed in the public domain
    by permission of the author, HaiND (Nguyen Dinh Hai) */

#include <fcntl.h> /* O_RDONLY */
#include <stdio.h>
#include <unistd.h> /* close() */
#include "dwarf.h"
#include "libdwarf.h"
#ifdef _WIN32
#ifdef HAVE_STDAFX_H
#include "stdafx.h"
#endif /* HAVE_STDAFX_H */
#include <io.h> /* lseek() off_t ssize_t */
#endif /* _WIN32 */

#ifdef HAVE_UNISTD_H
#include <unistd.h> /* close() */
#endif /* HAVE_UNISTD_H */

#ifdef _WIN64
#ifdef lseek /* defined in msys2 in an io.h */
#undef lseek
#endif /* lseek */
#define lseek _lseeki64
#endif /* _WIN64 */
#ifndef O_BINARY /* Windows msys2 has and requires O_BINARY */
#define O_BINARY 0
#endif /* O_BINARY */


/*  The test harness sometimes adds simple arguments
    and here we must ignore them. */
char *
getpath(int argc, char **argv)
{
    int i = 1;

    for ( ; i < argc; ++i) 
    {
         char *a = argv[i];

         if (a[0] == '-'){
             continue;
         }
         return a;
    }
    return NULL;
}

static void
stopping(int dlv,const char *loc)
{
    switch(dlv) {
    case DW_DLV_NO_ENTRY:
        printf("test_debugaddr got DW_DLV_NO_ENTRY, ending loop %s\n",loc);
        break;
    case DW_DLV_ERROR:
        printf("test_debugaddr got DW_DLV_ERROR, ending loop %s\n",loc);
        break;
    }
    
}


int main(int argc, char **argv)
{
    int fd = -1;
    Dwarf_Debug dbg = 0;
    Dwarf_Error err = 0;
    char *path = "defaultpath";
    Dwarf_Unsigned secoff = 0;
    Dwarf_Unsigned next = 0;
    int r = DW_DLV_OK;


    path = getpath(argc,argv);
    if (!path) {
        printf("FAIL: test_debugaddr cannot find path\n");
        return 1;
    }
    fd = open(path, O_RDONLY|O_BINARY);
    if (fd < 0) {
        printf("FAIL: test_debugaddr cannot open %s for read\n",path);
        return 1;
    }
    r = dwarf_init_b(fd, DW_GROUPNUMBER_ANY, 0, 0, &dbg, &err);
    if (r != DW_DLV_OK) {
        stopping(r,"at dwarf_init_b, FAIL.");
        return 1;
    }
    for (;;) {
        Dwarf_Debug_Addr_Table tab = 0;
        Dwarf_Unsigned len = 0, addr_base = 0, entry_count = 0;
        Dwarf_Half ver = 0;
        Dwarf_Small addr_size = 0;

        r = dwarf_debug_addr_table(dbg, secoff, &tab, &len, &ver,
            &addr_size, &addr_base, &entry_count, &next, &err);
        if (r != DW_DLV_OK) {
            stopping(r,"at dwarf_debug_addr_table");
            break;
        }
        for (Dwarf_Unsigned i = 0; i < entry_count; ++i) {
            Dwarf_Unsigned a = 0;

            r = dwarf_debug_addr_by_index(tab, i, &a, &err);
            if (r != DW_DLV_OK) {
                stopping(r,"at dwarf_debug_addr_by_index");
                break;
            }
            printf("table_offset 0x%llx index %llu addr 0x%llx\n",
                (unsigned long long)secoff,
                (unsigned long long)i,
                (unsigned long long)a);
        }
        dwarf_dealloc_debug_addr_table(tab);
        secoff = next;
    }
    dwarf_finish(dbg);
    close(fd);
    printf("DONE test_debugaddr\n");
    return DW_DLV_OK;
}
