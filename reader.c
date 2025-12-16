#include <stdio.h>
#include <assert.h>
#include <stdint.h>

#include "tarfile.h"

#define NOB_STRIP_PREFIX
#define NOB_IMPLEMENTATION
#include "nob.h"

int main(int argc, char *argv[])
{
    assert(argc > 1 && "Provide an input file path");
    String_Builder filebuf = {0};
    if(!read_entire_file(argv[1], &filebuf)) return -1;

    tar_Reader reader;
    tar_Result result = result;
    if((result = tar_read_from_memory(&reader, (void*)filebuf.items, filebuf.count)) != TAR_OK) {
        fprintf(stderr, "error: %s\n", tar_result_to_cstr(result));
        return -1;
    }
    tar_Entry entry = {0};
    while(tar_reader_next(&reader, &entry)) {
        printf("name: %s\n", entry.filename);
        printf("size: %zu\n", entry.size);
        printf("mode: %.*s\n", (int)sizeof(entry.header->mode), entry.header->mode);
        printf("uid: %.*s\n", (int)sizeof(entry.header->uid), entry.header->uid);
        printf("gid: %.*s\n", (int)sizeof(entry.header->gid), entry.header->gid);
        printf("size: %.*s\n", (int)sizeof(entry.header->size), entry.header->size);
        printf("mtime: %.*s\n", (int)sizeof(entry.header->mtime), entry.header->mtime);
        printf("chksum: %.*s\n", (int)sizeof(entry.header->chksum), entry.header->chksum);
        printf("typeflag: %d\n", entry.header->typeflag);
        printf("linkname: %.*s\n", (int)sizeof(entry.header->linkname), entry.header->linkname);
        printf("magic: %.*s\n", (int)sizeof(entry.header->magic), entry.header->magic);
        printf("version: %.*s\n", (int)sizeof(entry.header->version), entry.header->version);
        printf("uname: %.*s\n", (int)sizeof(entry.header->uname), entry.header->uname);
        printf("gname: %.*s\n", (int)sizeof(entry.header->gname), entry.header->gname);
        printf("devmajor: %.*s\n", (int)sizeof(entry.header->devmajor), entry.header->devmajor);
        printf("devminor: %.*s\n", (int)sizeof(entry.header->devminor), entry.header->devminor);
        printf("prefix: %.*s\n", (int)sizeof(entry.header->prefix), entry.header->prefix);
        printf("pad: %.*s\n", (int)sizeof(entry.header->pad), entry.header->pad);
    }
}
