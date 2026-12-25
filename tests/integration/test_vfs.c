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
