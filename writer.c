#include <stdio.h>
#include <stdint.h>
#include "tarfile.h"
#include <assert.h>

#define NOB_STRIP_PREFIX
#define NOB_IMPLEMENTATION
#include "nob.h"

#define shiftargs(argc, argv, errmsg) (assert(argc > 0 && (errmsg)), (argc)--, *(argv)++)

int main(int argc, char *argv[])
{
    shiftargs(argc, argv, "Unreachable");
    const char *outputfp  = shiftargs(argc, argv, "Provide an input filepath");
    String_Builder file = {0};
    tar_Writer writer = {0};
    while(argc > 0) {
        file.count = 0;
        const char *inputfp = shiftargs(argc, argv, "Unreachable");
        if(!read_entire_file(inputfp, &file)) break;
        tar_Result result = tarfile_writer_write_file(&writer, inputfp, file.count, (uint8_t*)file.items);
        if(result != TARFILE_OK) {
            fprintf(stderr, "operation at %s: error: %s\n", inputfp, tarfile_result_to_cstr(result));
            break;
        }
    }
    write_entire_file(outputfp, writer.items, writer.count);
    TARFILE_FREE(writer.items);
    TARFILE_FREE(file.items);
}
