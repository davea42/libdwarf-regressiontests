/* Standalone public-API regression reproducer; SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dwarf.h"
#include "libdwarf.h"
#include "libdwarfp.h"

struct sections {
    unsigned count;
    char names[32][64];
};

static int section_callback(const char *name, int size, Dwarf_Unsigned type,
    Dwarf_Unsigned flags, Dwarf_Unsigned link, Dwarf_Unsigned info,
    Dwarf_Unsigned *symbol, void *user, int *error)
{
    struct sections *s = user;
    (void)size; (void)type; (void)flags; (void)link; (void)info;
    if (s->count + 1 >= 32) { *error = 1; return -1; }
    unsigned index = ++s->count;
    snprintf(s->names[index], sizeof(s->names[index]), "%s", name);
    *symbol = 100 + index; /* Symbol identity is distinct from section index. */
    return (int)index;
}

static int produce(const char *isa, const char *name,
    unsigned char **strings, size_t *length)
{
    Dwarf_P_Debug dbg = NULL;
    Dwarf_Error error = NULL;
    Dwarf_P_Die die = NULL;
    Dwarf_P_Attribute attr = NULL;
    Dwarf_Unsigned count = 0;
    struct sections sections = {0};
    int failed = 0;
#define CHECK(call) do { \
    int result = (call); \
    if (result != DW_DLV_OK || error != NULL) { \
        fprintf(stderr, "%s: return=%d error=%s\n", #call, result, error ? dwarf_errmsg_by_number(dwarf_errno(error)) : "no error text"); \
        failed = 1; goto finish; \
    } \
} while (0)
    CHECK(dwarf_producer_init(DW_DLC_POINTER64 |
        DW_DLC_OFFSET32 | DW_DLC_SYMBOLIC_RELOCATIONS |
        DW_DLC_TARGET_LITTLEENDIAN, section_callback, NULL, NULL,
        &sections, isa, "V5", "", &dbg, &error));
    CHECK(dwarf_pro_set_default_string_form(dbg, DW_FORM_strp, &error));
    CHECK(dwarf_new_die_a(dbg, DW_TAG_compile_unit, NULL, NULL, NULL, NULL,
        &die, &error));
    CHECK(dwarf_add_AT_name_a(die, (char *)name, &attr, &error));
    CHECK(dwarf_add_die_to_debug_a(dbg, die, &error));
    CHECK(dwarf_transform_to_disk_form_a(dbg, &count, &error));
    for (Dwarf_Unsigned i = 0; i < count; ++i) {
        Dwarf_Unsigned index = 0, size = 0;
        Dwarf_Ptr bytes = NULL;
        CHECK(dwarf_get_section_bytes_a(dbg, i, &index, &size, &bytes, &error));
        if (index < 32 && !strcmp(sections.names[index], ".debug_str")) {
            unsigned char *next = realloc(*strings, *length + (size_t)size);
            if (!next) { failed = 1; goto finish; }
            *strings = next;
            memcpy(*strings + *length, bytes, (size_t)size);
            *length += (size_t)size;
        }
    }
    printf("isa=%s name=%s .debug_str_bytes=%zu\n", isa, name, *length);
finish:
    if (dbg && dwarf_producer_finish_a(dbg, &error) != DW_DLV_OK) {
        fprintf(stderr, "producer finish failed\n");
        failed = 1;
    }
    return failed;
#undef CHECK
}

int main(int argc, char **argv)
{
    const char *first = "first_export_unique_compilation_unit.c";
    const char *second = "second_export_unique_compilation_unit.c";
    unsigned char *a = NULL, *b = NULL, *c = NULL;
    size_t alen = 0, blen = 0, clen = 0;
    int failed;
    if (argc != 2 || (strcmp(argv[1], "aarch64") && strcmp(argv[1], "strings"))) {
        fprintf(stderr, "usage: %s aarch64|strings\n", argv[0]); return 2;
    }
    if (!strcmp(argv[1], "aarch64")) {
        failed = produce("arm64", first, &a, &alen);
    } else {
        failed = produce("x86_64", first, &a, &alen);
        failed |= produce("x86_64", second, &b, &blen);
        failed |= produce("x86_64", first, &c, &clen);
        if (!failed && (alen != strlen(first) + 1 || blen != strlen(second) + 1 ||
            alen != clen || memcmp(a, c, alen))) {
            fprintf(stderr, "FAIL: producer string tables retain earlier exports\n");
            failed = 1;
        }
    }
    free(a); free(b); free(c);
    if (!failed) puts("PASS");
    return failed ? 1 : 0;
}
