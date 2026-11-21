/*  This test code is hereby placed into the PUBLIC DOMAIN
    for anyone to use for any purpose.
    by David Anderson
*/

#include <config.h>

#include <stddef.h> /* size_t */
#include <stdio.h>  /* printf() */
#include <stdlib.h> /* exit() */
#include <string.h> /* memcpy() memset() */

#ifdef HAVE_STDINT_H
#include <stdint.h> /* uintptr_t */
#endif /* HAVE_STDINT_H */

#include "dwarf.h"
#include "libdwarf.h"

#define FALSE 0
#define TRUE 1
#ifdef _O_BINARY
/*  This is for a Windows environment */
#define O_BINARY _O_BINARY
#else
# ifndef O_BINARY
# define O_BINARY 0  /* So it does nothing in Linux/Unix */
# endif
#endif /* O_BINARY */

#define BIG 10000
char bigbuff[BIG];


static char *
homeify(char *s)
{
    char *home = getenv("HOME");
    size_t homelen = 0;

    if (!home || !*home) {
        return s;
    }
    homelen = strlen(home);
    if (strlen(s) <= homelen) {
        /*  Giving up, s is shorter than $HOME alone. */
        return s;
    }
    if (homelen && s[homelen] != '/') {
        /* giving up */
        return s;
    }
    if (strncmp(s,(const char *)home,homelen)) {
        /*  Giving up, the initial characters do not
            match $HOME */
        return s;
    }
    return s+homelen+1;
}

static void
run_cu_set(Dwarf_Debug dbg, Dwarf_Error *error)
{   
    Dwarf_Unsigned abbrev_offset = 0;
    Dwarf_Half     address_size = 0;
    Dwarf_Half     version_stamp = 0;
    Dwarf_Half     offset_size = 0;
    Dwarf_Half     extension_size = 0;
    Dwarf_Sig8     signature;
    Dwarf_Unsigned typeoffset = 0;
    Dwarf_Unsigned next_cu_header = 0;
    Dwarf_Half     header_cu_type = 0;
    Dwarf_Bool     is_info = TRUE;
    int            res = 0;
    int    done = FALSE;
    int    cunum = 0;
    int    errcount = 0;
    

    for (cunum = 1; !done; ++cunum) {  
        Dwarf_Die cu_die = 0;
        Dwarf_Unsigned cu_header_length = 0;

        printf("Reading Cu %d offset 0x%llx.\n",cunum,next_cu_header); 
        fflush(stdout);
        memset(&signature,0, sizeof(signature));
        res = dwarf_next_cu_header_e(dbg,is_info,
            &cu_die,
            &cu_header_length,
            &version_stamp, &abbrev_offset,
            &address_size, &offset_size,
            &extension_size,&signature, 
            &typeoffset, &next_cu_header,
            &header_cu_type,error);
        if (res == DW_DLV_ERROR) {
            ++errcount;
            printf("Error: %s\n",dwarf_errmsg(*error));
            printf("Got DW_DLV_ERROR, continue\n");
            dwarf_dealloc_error(dbg,*error);
            *error = 0;
            fflush(stdout);
            if (errcount < 4) {
                continue;
            }
            break;
        }
        if (res == DW_DLV_NO_ENTRY) {
            printf("Got  NO_ENTRY\n");
            fflush(stdout);
            if (is_info == TRUE) {
                printf("Done with is_info, try .debug_types\n");
                fflush(stdout);
                /*  Done with .debug_info, now check for
                    .debug_types. */
                is_info = FALSE;
                continue; 
            }
            /*  No more CUs to read! */
            printf("Done with .debug_types\n");
            fflush(stdout);
            return;
        }
        if (res == DW_DLV_ERROR) {
            printf("Error: %s\n",dwarf_errmsg(*error));
            printf("Got DW_DLV_ERROR, continue\n");
            fflush(stdout);
            break;
        }
        printf("CU %d Dwarf version %u\n",cunum,version_stamp);
        printf("            address_size %u\n",address_size);
        printf("            offset_size %u\n",offset_size);
        printf("            next cu_header 0x%llx\n",next_cu_header);
        fflush(stdout);
        if (cunum > 6 ) {
            printf("Stopping on count\n");
            fflush(stdout);
            break;
        }
    }
    printf("Done\n");
    fflush(stdout);
}

int main(int argc, char **argv) 
{
    char *ar = 0;
    int i = 0;
    char *path = 0;
    int res = 0;
    Dwarf_Error error;
    Dwarf_Handler errhand = 0;
    Dwarf_Ptr errarg = 0;
    Dwarf_Debug dbg = 0;
    #define PATH_LEN 2000
    char real_path[PATH_LEN];

    for (i = 1 ; i < argc; ++i) {
        ar = argv[i];
        if (ar[0] == '-') {
             continue;
        }
        path = ar;
        printf("Print object file %s\n",homeify(path));
        res = dwarf_init_path(path,
            real_path,
            PATH_LEN,
            DW_GROUPNUMBER_ANY,errhand,errarg,&dbg, &error);
        if (res == DW_DLV_OK) {
            printf("Real Path %s\n",real_path?homeify(real_path):"<none>");
            run_cu_set(dbg,&error);
        } else if (res == DW_DLV_ERROR) {
            printf("ERROR is %s\n",
                dwarf_errmsg(error));
        } else { /* NO ENTRY */
            printf("NO ENTRY on path: %s\n",homeify(path));
        }
        dwarf_finish(dbg);
    }
}
