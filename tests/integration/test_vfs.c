/* Integration test for the M6 VFS and tmpfs.
 *
 * Validates mount table, node creation/lookup, path resolution,
 * file descriptor operations, error handling and cleanup.
 * Runs on the host against the VFS object files.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <abi/errors.h>

#include "vfs.h"
#include "mount.h"
#include "node.h"

static int failures = 0;

#define CHECK(cond, name)                                              \
    do {                                                               \
        if (!(cond)) {                                                 \
            fprintf(stderr, "test-vfs: FAIL %s\n", name);              \
            ++failures;                                                \
        } else {                                                       \
            printf("test-vfs: PASS %s\n", name);                       \
        }                                                              \
    } while (0)

int main(void)
{
    /* --- initialization --- */
    CHECK(vfs_init(), "vfs_init");

    /* --- node creation --- */
    vfs_node_t *root = vfs_root_node();
    CHECK(root != 0, "vfs root node exists");
    CHECK(root->type == VFS_NODE_ROOT, "root node type is ROOT");

    vfs_node_t *dir = vfs_node_create("tmp", VFS_NODE_DIR);
    CHECK(dir != 0, "vfs_node_create directory");
    CHECK(dir->type == VFS_NODE_DIR, "directory node type");
    CHECK(strcmp(dir->name, "tmp") == 0, "directory name");

    vfs_node_t *file = vfs_node_create("hello.txt", VFS_NODE_FILE);
    CHECK(file != 0, "vfs_node_create file");
    CHECK(file->type == VFS_NODE_FILE, "file node type");
    CHECK(strcmp(file->name, "hello.txt") == 0, "file name");

    CHECK(vfs_node_add_child(root, dir), "vfs_node_add_child directory");
    CHECK(vfs_node_add_child(root, file), "vfs_node_add_child file");

    /* --- lookup --- */
    vfs_node_t *found = vfs_node_find_child(root, "tmp");
    CHECK(found != 0, "vfs_node_find_child existing directory");
    CHECK(found == dir, "vfs_node_find_child returns same node");

    vfs_node_t *notfound = vfs_node_find_child(root, "nonexistent");
    CHECK(notfound == 0, "vfs_node_find_child missing returns null");

    /* --- path resolution --- */
    vfs_node_t *resolved = vfs_node_resolve(root, "tmp");
    CHECK(resolved != 0, "vfs_node_resolve existing path");
    CHECK(resolved == dir, "vfs_node_resolve returns directory node");

    vfs_node_t *resolved2 = vfs_node_resolve(root, "./tmp");
    CHECK(resolved2 != 0, "vfs_node_resolve with ./ prefix");
    CHECK(resolved2 == dir, "vfs_node_resolve ./ returns directory");

    vfs_node_t *resolved3 = vfs_node_resolve(root, "../tmp");
    CHECK(resolved3 == dir, "vfs_node_resolve .. from root stays at root child");

    vfs_node_t *badpath = vfs_node_resolve(root, "no/such/path");
    CHECK(badpath == 0, "vfs_node_resolve invalid path returns null");

    /* --- duplicate create --- */
    /* vfs_create handles duplicates at a higher level; here we just
     * verify find_child detects the existing node. */

    /* --- mount table --- */
    CHECK(vfs_mount_init(), "vfs_mount_init");
    CHECK(vfs_mount("/", root, 0u, true), "vfs_mount root read-only");
    CHECK(vfs_mount("/tmp", dir, 0u, false), "vfs_mount tmp read-write");

    /* Duplicate mount point rejected. */
    CHECK(!vfs_mount("/", root, 0u, true), "vfs_mount duplicate rejected");

    vfs_mount_t *mnt = vfs_find_mount("/", 0, 0);
    /* vfs_find_mount requires relative_path buffer; test with valid one. */
    char rel[64];
    mnt = vfs_find_mount("/tmp/hello.txt", rel, sizeof(rel));
    CHECK(mnt != 0, "vfs_find_mount finds tmp mount");
    CHECK(mnt->root_node == dir, "mount root node is dir");

    /* --- fd operations: data path, ownership, permissions --- */
    {
        CHECK(vfs_create(root, "data.bin", VFS_NODE_FILE) == RADISH_OK,
              "vfs_create data file");
        vfs_node_t *data_node = vfs_node_find_child(root, "data.bin");
        CHECK(data_node != 0, "created file is findable");
        CHECK(vfs_create(root, "data.bin", VFS_NODE_FILE) == RADISH_ERR_EXISTS,
              "duplicate create rejected");

        const char msg[] = "radish-data";
        const uint64_t owner_a = 1111u;
        const uint64_t owner_b = 2222u;

        int64_t fd = vfs_open(data_node, VFS_OPEN_READ | VFS_OPEN_WRITE,
                              owner_a);
        CHECK(fd >= 1, "vfs_open read-write fd");

        /* Write must really store the bytes (tmpfs), not just move
         * offset/size counters. */
        CHECK(vfs_write((uint32_t)fd, owner_a, msg, 11u) == 11,
              "vfs_write stores bytes");
        CHECK(data_node->size == 11u, "file size after write");

        /* Another PID must not read, write or close this fd. */
        char buf[32];
        memset(buf, 0, sizeof(buf));
        CHECK(vfs_read((uint32_t)fd, owner_b, buf, sizeof(buf)) ==
                  RADISH_ERR_BAD_HANDLE,
              "foreign pid read denied");
        CHECK(vfs_write((uint32_t)fd, owner_b, msg, 1u) ==
                  RADISH_ERR_BAD_HANDLE,
              "foreign pid write denied");
        CHECK(vfs_close((uint32_t)fd, owner_b) == RADISH_ERR_BAD_HANDLE,
              "foreign pid close denied");

        /* Offset is at EOF after the write: owner read returns 0. */
        CHECK(vfs_read((uint32_t)fd, owner_a, buf, sizeof(buf)) == 0,
              "read at EOF returns 0");

        CHECK(vfs_close((uint32_t)fd, owner_a) == RADISH_OK, "owner close");
        CHECK(vfs_read((uint32_t)fd, owner_a, buf, 1u) ==
                  RADISH_ERR_BAD_HANDLE,
              "closed fd rejected");

        /* Reopen read-only by the same owner and read the data back. */
        int64_t fd2 = vfs_open(data_node, VFS_OPEN_READ, owner_a);
        CHECK(fd2 >= 1, "vfs_open read-only fd");
        memset(buf, 0, sizeof(buf));
        CHECK(vfs_read((uint32_t)fd2, owner_a, buf, sizeof(buf)) == 11,
              "read back byte count");
        CHECK(memcmp(buf, msg, 11u) == 0, "read back stored bytes");
        CHECK(vfs_write((uint32_t)fd2, owner_a, msg, 1u) ==
                  RADISH_ERR_DENIED,
              "write on read-only fd denied");
        CHECK(vfs_close((uint32_t)fd2, owner_a) == RADISH_OK,
              "read-only fd close");

        /* Argument validation. */
        CHECK(vfs_open(data_node, 0u, owner_a) == RADISH_ERR_INVALID,
              "open with no flags rejected");
        CHECK(vfs_open(data_node, VFS_OPEN_READ, 0u) == RADISH_ERR_INVALID,
              "open with pid 0 rejected");
        CHECK(vfs_open(0, VFS_OPEN_READ, owner_a) == RADISH_ERR_INVALID,
              "open of null node rejected");
        CHECK(vfs_read(9999u, owner_a, buf, 1u) == RADISH_ERR_BAD_HANDLE,
              "read of unknown fd rejected");
    }

    /* --- over-long path component must not truncate-match --- */
    {
        char long_comp[80];
        memset(long_comp, 'a', sizeof(long_comp) - 1u);
        long_comp[sizeof(long_comp) - 1u] = '\0';
        CHECK(vfs_node_resolve(root, long_comp) == 0,
              "over-long component does not resolve");
    }

    /* --- cleanup --- */
    vfs_node_remove_child(root, dir);
    vfs_node_remove_child(root, file);

    if (failures == 0) {
        printf("test-vfs: ALL PASS\n");
        return 0;
    }
    fprintf(stderr, "test-vfs: %d failure(s)\n", failures);
    return 1;
}
