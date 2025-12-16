#ifndef TARFILE_H_
#define TARFILE_H_

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#if !defined(TARFILE_MALLOC) && !defined(TARFILE_FREE)
#include <stdlib.h>
#define TARFILE_MALLOC malloc
#define TARFILE_FREE   free 
#endif
#if !defined(TARFILE_MALLOC) || !defined(TARFILE_FREE)
#error "Define both TARFILE_MALLOC and TARFILE_FREE macros"
#endif

typedef enum {
    TARFILE_OK = 0,
    TARFILE_UNKNOWN_ERROR      = -1,
    TARFILE_INVALID_HEADER     = -2,
    TARFILE_ALLOCATION_FAILURE = -3,
    TARFILE_TODO               = -999,
} tar_Result;

const char *tarfile_result_to_cstr(tar_Result result);

typedef struct tar_PosixHeader {
    char name[100];     // File name
    char mode[8];       // File permissions (octal ASCII)
    char uid[8];        // Owner UID (octal ASCII)
    char gid[8];        // Owner GID (octal ASCII)
    char size[12];      // File size in bytes (octal ASCII)
    char mtime[12];     // Modification time (octal ASCII)
    char chksum[8];     // Header checksum
    char typeflag;      // File type
    char linkname[100]; // Symlink target
    char magic[6];      // "ustar\0"
    char version[2];    // "00"
    char uname[32];     // Owner user name
    char gname[32];     // Owner group name
    char devmajor[8];   // Device major number
    char devminor[8];   // Device minor number
    char prefix[155];   // Path prefix
    char pad[12];       // Padding
} tar_PosixHeader;

typedef struct tar_FileInfo {
    const char *filename;
    const uint8_t *data;
    size_t size;

    const tar_PosixHeader *header;
} tar_FileInfo;

typedef struct tar_Reader {
    const uint8_t *begin;
    const uint8_t *end;
    const uint8_t *iter;
} tar_Reader;

typedef struct tar_Writer {
    uint8_t *items;
    size_t count;
    size_t capacity;
} tar_Writer;

tar_Result tarfile_read_from_memory(tar_Reader *reader, const uint8_t *data, size_t size);
bool tarfile_reader_next(tar_Reader *reader, tar_FileInfo *file_info);

tar_Result tarfile_writer_append(tar_Writer *writer, const uint8_t *data, size_t count);
tar_Result tarfile_writer_append_padded(tar_Writer *writer, const uint8_t *data, size_t count);
tar_Result tarfile_writer_write_file(tar_Writer *writer, const char *filename, size_t filesize, const uint8_t *filedata);
// DON'T FORGET TO DO THIS AFTER INSERTING YOUR STUFF
tar_Result tarfile_writer_end(tar_Writer *writer); 

#endif // TARFILE_H_

#ifdef TARFILE_IMPLEMENTATION

tar_Result tarfile_read_from_memory(tar_Reader *reader, const uint8_t *data, size_t size)
{
    tar_PosixHeader *header = (tar_PosixHeader*)data;
    const char *magic = "ustar";
    for(int i = 0; i < 5; ++i) {
        if(magic[i] != header->magic[i]) {
            return TARFILE_INVALID_HEADER;
        }
    }
    if(!(header->magic[5] == 0 || header->magic[5] == ' ')) {
        return TARFILE_INVALID_HEADER;
    }

    *reader = (tar_Reader) {
        .begin = data,
        .end   = data + size,
        .iter  = data,
    };
    return TARFILE_OK;
}

static int internal_octal_ascii_as_int(const char *data, int length)
{
    int result = 0;
    for(int i = 0; i < length; ++i) {
        char c = data[i];
        if(c == '\0' || c == ' ') {
            break;
        }
        if(c < '0' || c > '7') {
            break;
        }
        result = (result << 3) + (c - '0');
    }
    return result;
}

bool tarfile_reader_next(tar_Reader *reader, tar_FileInfo *file_info)
{
    const tar_PosixHeader *header = (const tar_PosixHeader*)reader->iter;
    if(!header) return false;
    if(header->name[0] == 0) return false;
    const uint8_t *data    = (const uint8_t*)&header[1];
    size_t size = internal_octal_ascii_as_int(header->size, sizeof(header->size));
    size_t padded_size = (size + 511) & ~511;
    file_info->filename = header->name;
    file_info->size     = size;
    file_info->data     = data;
    file_info->header   = header;
    reader->iter = (const uint8_t *)data + padded_size;
    return true;
}

static size_t internal_cstrlen(const char *cstr)
{
    size_t i = 0;
    while(cstr[i++] != 0);
    return i;
}

static void *internal_memcpy(void *dst, size_t dst_size, const void *src, size_t src_size)
{
    uint8_t *_dst = (uint8_t*)dst;
    const uint8_t *_src = (const uint8_t*)src;
    size_t n_iter = dst_size < src_size ? dst_size : src_size;
    for(size_t i = 0; i < n_iter; ++i) {
        _dst[i] = _src[i];
    }
    return dst;
}

static void *internal_memset(void *dst, int value, size_t dst_size)
{
    uint8_t *_dst = (uint8_t*)dst;
    for(size_t i = 0; i < dst_size; ++i) {
        _dst[i] = (uint8_t)(value);
    }
    return dst;
}

tar_Result tarfile_writer_append(tar_Writer *writer, const uint8_t *items, size_t count)
{
    size_t required_cap = writer->count + count;
    if(required_cap > writer->capacity) {
        size_t new_capacity = writer->capacity;
        if(new_capacity == 0) new_capacity = 512;
        while(new_capacity < required_cap) new_capacity *= 2;
        uint8_t *new_items = (uint8_t*)TARFILE_MALLOC(new_capacity);
        if(!new_items) return TARFILE_ALLOCATION_FAILURE;
        if(writer->items) {
            internal_memcpy(new_items, writer->capacity, writer->items, writer->count);
            TARFILE_FREE(writer->items);
        }
        writer->capacity = new_capacity;
        writer->items = new_items;
    }

    internal_memcpy(&writer->items[writer->count], writer->capacity - writer->count, items, count);
    writer->count += count;
    return TARFILE_OK;
}

tar_Result tarfile_writer_append_padded(tar_Writer *writer, const uint8_t *items, size_t count)
{
    size_t padded_count = (count + 511) & ~511;
    size_t required_cap = writer->count + padded_count;
    if(required_cap > writer->capacity) {
        size_t new_capacity = writer->capacity;
        if(new_capacity == 0) new_capacity = 512;
        while(new_capacity < required_cap) new_capacity *= 2;
        uint8_t *new_items = (uint8_t*)TARFILE_MALLOC(new_capacity);
        if(!new_items) return TARFILE_ALLOCATION_FAILURE;
        if(writer->items) {
            internal_memcpy(new_items, new_capacity, writer->items, writer->count);
            TARFILE_FREE(writer->items);
        }
        writer->capacity = new_capacity;
        writer->items = new_items;
    }

    internal_memcpy(&writer->items[writer->count], writer->capacity - writer->count, items, count);
    internal_memset(&writer->items[writer->count + count], 0, padded_count - count);
    writer->count += padded_count;
    return TARFILE_OK;
}

static void internal_octal_ascii_from_int(char *dst, size_t dst_size, uint32_t value)
{
    if (dst_size == 0) return;
    internal_memset(dst, '0', dst_size);
    dst[dst_size - 1] = '\0';
    size_t i = dst_size - 1;
    while (i > 0 && value > 0) {
        --i;
        dst[i] = '0' + (value & 7);
        value >>= 3;
    }
}

#include <time.h>
#include <stdio.h>
tar_Result tarfile_writer_write_file(tar_Writer *writer, const char *filename, size_t filesize, const uint8_t *filedata)
{
    tar_PosixHeader header = {0};
    internal_memcpy(header.name, sizeof(header.name), filename, internal_cstrlen(filename));
    internal_octal_ascii_from_int(header.size, sizeof(header.size), filesize);
    internal_octal_ascii_from_int(header.mode, sizeof(header.mode), 0644);
    internal_octal_ascii_from_int(header.uid, sizeof(header.uid), 0);
    internal_octal_ascii_from_int(header.gid, sizeof(header.gid), 0);
    internal_octal_ascii_from_int(header.mtime, 12, time(NULL));
    header.typeflag = '0'; // TODO: this means all file we insert is just a regular file 
    internal_memcpy(header.magic, sizeof(header.magic), "ustar", 5);
    header.magic[5] = '\0';
    header.version[0] = 0;
    header.version[1] = 0;

    uint32_t sum = 0;
    uint8_t *p = (uint8_t*)&header;
    for (size_t i = 0; i < 512; ++i)
        sum += p[i];
    internal_octal_ascii_from_int(header.chksum, sizeof(header.chksum), sum);
    header.chksum[sizeof(header.chksum)-1] = 0;
    printf("%u: %s\n", sum, header.chksum);

#ifdef NDEBUG
    // TODO: complete the header first
    return TARFILE_TODO;
#endif
    tar_Result result = TARFILE_OK;
    if((result = tarfile_writer_append_padded(writer, (void*)&header, sizeof(header))) != TARFILE_OK) return result;
    if((result = tarfile_writer_append_padded(writer, filedata, filesize)) != TARFILE_OK) return result;
    return result;
}

tar_Result tarfile_writer_end(tar_Writer *writer)
{
    tar_PosixHeader header = {0};
    tar_Result result = TARFILE_OK;
    if((result = tarfile_writer_append_padded(writer, (void*)&header, sizeof(header))) != TARFILE_OK) return result;
    if((result = tarfile_writer_append_padded(writer, (void*)&header, sizeof(header))) != TARFILE_OK) return result;
    return result;
}

const char *tarfile_result_to_cstr(tar_Result result)
{
    switch(result) {
    case TARFILE_OK:
        return "ok";
    case TARFILE_INVALID_HEADER:
        return "invalid header";
    case TARFILE_ALLOCATION_FAILURE:
        return "allocation failure";
    case TARFILE_TODO:
        return  "todo";
    default:
        return "unknown error";
    }
}

#endif
