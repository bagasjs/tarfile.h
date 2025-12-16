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
    if((result = tarfile_read_from_memory(&reader, (void*)filebuf.items, filebuf.count)) != TARFILE_OK) {
        fprintf(stderr, "error: %s\n", tarfile_result_to_cstr(result));
        return -1;
    }
    tar_FileInfo file = {0};
    while(tarfile_reader_next(&reader, &file)) {
        printf("name: %s\n", file.filename);
        printf("size: %zu\n", file.size);
        printf("magic: %.*s\n", (int)sizeof(file.header->magic), file.header->magic);
        printf("version: %.*s\n", (int)sizeof(file.header->version), file.header->version);
        printf("chksum: %.*s\n", (int)sizeof(file.header->chksum), file.header->chksum);
    }
}
