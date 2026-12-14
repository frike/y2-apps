// Copy new signed AppDirs over MTP to a running Y2, signature last.
// Existing files must match exactly. Nothing here renames or deletes objects.
#include <libmtp.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include "media.h"
static LIBMTP_mtpdevice_t *player;
static uint32_t storage;
static int write_files, added, checked;
typedef struct {
    uint32_t id;
    uint64_t bytes;
} Object;
static void fail(const char *why) {
    fprintf(stderr, "Stopped. %s\n", why);
    if (player) {
        LIBMTP_Dump_Errorstack(player);
        LIBMTP_Release_Device(player);
    }
    exit(1);
}
static Object lookup(uint32_t parent, const char *name, int folder) {
    Object item = {0};
    LIBMTP_Clear_Errorstack(player);
    LIBMTP_file_t *list = LIBMTP_Get_Files_And_Folders(
        player, storage, parent ? parent : LIBMTP_FILES_AND_FOLDERS_ROOT);
    if (LIBMTP_Get_Errorstack(player))
        fail("Could not read the target folder.");
    for (LIBMTP_file_t *p = list; p;) {
        if (p->filename && !strcasecmp(p->filename, name)) {
            if (item.id || strcmp(p->filename, name) || !p->item_id ||
                (p->filetype == LIBMTP_FILETYPE_FOLDER) != folder || p->storage_id != storage)
                fail("Ambiguous name, location or type. Nothing will be replaced.");
            item = (Object){p->item_id, p->filesize};
        }
        LIBMTP_file_t *next = p->next;
        p->next = NULL;
        LIBMTP_destroy_file_t(p);
        p = next;
    }
    return item;
}
static uint32_t directory(uint32_t parent, const char *name) {
    Object item = lookup(parent, name, 1);
    if (item.id)
        return item.id;
    if (!write_files)
        fail("Missing directory.");
    char label[64];
    if (strlen(name) >= sizeof label)
        fail("Folder name too long.");
    strcpy(label, name);
    uint32_t id = LIBMTP_Create_Folder(player, label, parent, storage);
    if (!id || id == UINT32_MAX || lookup(parent, name, 1).id != id)
        fail("Could not confirm the new folder.");
    return id;
}
typedef struct {
    FILE *file;
    size_t total;
} Check;
static uint16_t compare_bytes(void *params, void *ctx, uint32_t n, unsigned char *data,
                              uint32_t *done) {
    (void)params;
    Check *c = ctx;
    unsigned char buf[8192];
    *done = 0;
    while (*done < n) {
        size_t k = n - *done < sizeof buf ? n - *done : sizeof buf;
        if (fread(buf, 1, k, c->file) != k || memcmp(buf, data + *done, k))
            return LIBMTP_HANDLER_RETURN_ERROR;
        *done += (uint32_t)k;
        c->total += k;
    }
    return LIBMTP_HANDLER_RETURN_OK;
}
static void transfer(const char *path, uint32_t parent, const char *name) {
    struct stat st;
    if (lstat(path, &st) || !S_ISREG(st.st_mode) || st.st_size < 1 || st.st_size > 1048576)
        fail("Missing or unexpected local package file.");
    Object item = lookup(parent, name, 0);
    uint64_t bytes = (uint64_t)st.st_size;
    if (!item.id && write_files) {
        LIBMTP_file_t *f = LIBMTP_new_file_t();
        f->filename = strdup(name);
        f->filesize = bytes;
        f->filetype = LIBMTP_FILETYPE_UNKNOWN;
        f->parent_id = parent;
        f->storage_id = storage;
        if (LIBMTP_Send_File_From_File(player, path, f, NULL, NULL))
            fail("USB transfer failed.");
        uint32_t id = f->item_id;
        LIBMTP_destroy_file_t(f);
        item = lookup(parent, name, 0);
        if (id != item.id)
            fail("Unexpected object after copying.");
        added++;
    }
    if (!item.id || item.bytes != bytes)
        fail("Missing file or different size. Existing objects kept.");
    Check check = {fopen(path, "rb"), 0};
    if (!check.file ||
        LIBMTP_Get_File_To_Handler(player, item.id, compare_bytes, &check, NULL, NULL) ||
        check.total != bytes || fgetc(check.file) != EOF || ferror(check.file))
        fail("Readback mismatch. Existing objects kept.");
    fclose(check.file);
    checked++;
    printf("    verified %-24s %llu bytes\n", name, (unsigned long long)bytes);
}
int main(int argc, char **argv) {
    setbuf(stdout, NULL);
    if (argc < 3 || (strcmp(argv[1], "copy") && strcmp(argv[1], "verify"))) {
        fprintf(stderr, "Run via usb_copy.py from the project directory.\n");
        return 2;
    }
    write_files = !strcmp(argv[1], "copy");
    for (int i = 2; i < argc; i++)
        if (!valid_slug(argv[i]))
            fail("Invalid slug.");
    LIBMTP_Init();
    LIBMTP_raw_device_t *raw = NULL;
    int n = 0;
    if (LIBMTP_Detect_Raw_Devices(&raw, &n) != 0 || n != 1 ||
        raw[0].device_entry.vendor_id != 0x0525 || raw[0].device_entry.product_id != 0xa4aa)
        fail("Expected one Y2 over MTP.");
    player = LIBMTP_Open_Raw_Device_Uncached(&raw[0]);
    free(raw);
    if (!player)
        fail("MTP is busy or unavailable.");
    char *model = LIBMTP_Get_Modelname(player), *vendor = LIBMTP_Get_Manufacturername(player);
    if (!model || !vendor || strcmp(model, "Y2") || strcmp(vendor, "Y2Linux"))
        fail("Wrong device.");
    free(model);
    free(vendor);
    if (LIBMTP_Get_Storage(player, 0))
        fail("Storage listing unavailable.");
    for (LIBMTP_devicestorage_t *s = player->storage; s; s = s->next) {
        if (!s->StorageDescription || strcmp(s->StorageDescription, "Internal Storage"))
            continue;
        if (storage || !s->id ||
            (write_files &&
             (s->AccessCapability || s->FreeSpaceInBytes < 2097152u * (unsigned)argc)))
            fail("Internal storage not ready.");
        storage = s->id;
    }
    if (!storage)
        fail("Internal Storage not found.");
    uint32_t apps = directory(0, "Apps");
    for (int i = 2; i < argc; i++) {
        char sub[48], names[USB_FILES][48];
        snprintf(sub, sizeof sub, "%s.AppDir", argv[i]);
        file_names(argv[i], names);
        printf("Internal Storage / Apps / %s\n", sub);
        uint32_t folder = directory(apps, sub);
        for (int j = 0; j < USB_FILES; j++) {
            char path[144];
            snprintf(path, sizeof path, "%s/%s", sub, names[j]);
            transfer(path, folder, names[j]);
        }
    }
    LIBMTP_Release_Device(player);
    printf("Y2 completed. %d files added, %d read back byte for byte.\n", added, checked);
    return 0;
}
