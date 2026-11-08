/*  This test code is hereby placed in the public domain
    by permission of the author, HaiND (Nguyen Dinh Hai) */

#include <fcntl.h> /* O_RDONLY */
#include <stdio.h>
#include <unistd.h> /* close() */
#include "dwarf.h"
#include "libdwarf.h"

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


int main(int argc, char **argv)
{
    int fd = -1;
    Dwarf_Debug dbg = 0;
    Dwarf_Error err = 0;
    char *path = "defaultpath";
    Dwarf_Unsigned secoff = 0;
    Dwarf_Unsigned next = 0;


    path = getpath(argc,argv);
    if (!path) {
        printf("FAIL: test_debugaddr cannot find path\n");
        return 1;
    }
    fd = open(path, O_RDONLY);
    if (fd < 0) {
        printf("FAIL: test_debugaddr cannot open %s for read\n",path);
        return 1;
    }
    if (dwarf_init_b(fd, DW_GROUPNUMBER_ANY, 0, 0, &dbg, &err) !=
        DW_DLV_OK) {
        return 1;
    }
    for (;;) {
        Dwarf_Debug_Addr_Table tab = 0;
        Dwarf_Unsigned len = 0, addr_base = 0, entry_count = 0;
        Dwarf_Half ver = 0;
        Dwarf_Small addr_size = 0;

        int r = dwarf_debug_addr_table(dbg, secoff, &tab, &len, &ver,
            &addr_size, &addr_base, &entry_count, &next, &err);
        if (r != DW_DLV_OK) {
            break;
        }
        for (Dwarf_Unsigned i = 0; i < entry_count; ++i) {
            Dwarf_Unsigned a = 0;
            if (dwarf_debug_addr_by_index(tab, i, &a, &err) !=
                DW_DLV_OK) {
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
    return 0;
}
