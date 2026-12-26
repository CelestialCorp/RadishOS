#include "mount.h"
#include "mount.h"
#include "vfs/vfs.h"

#include <abi/errors.h>
#include "radish.h"

static vfs_mount_t g_mounts[16u];
static uint32_t g_mount_count = 0u;

bool vfs_mount_init(void)
{
    g_mount_count = 0u;
    /* Il root node del VFS viene creato da vfs_init(). Qui montiamo
     * initrd come root di sola lettura. */
    return true;
}

bool vfs_mount(const char *mount_point, vfs_node_t *root_node,
               uint32_t fs_type, bool read_only)
{
    if (mount_point == 0 || root_node == 0) return false;
    if (g_mount_count >= 16u) return false;

    /* Normalizza: il mount point deve iniziare con '/'. */
    if (mount_point[0] != '/') return false;

    /* Controllo duplicati. */
    for (uint32_t i = 0; i < g_mount_count; ++i) {
        if (strcmp(g_mounts[i].mount_point, mount_point) == 0) return false;
    }

    vfs_mount_t *m = &g_mounts[g_mount_count++];
    size_t n = 0;
    while (mount_point[n] != 0 && n < sizeof(m->mount_point) - 1u) {
        m->mount_point[n] = mount_point[n];
        ++n;
    }
    m->mount_point[n] = 0;
    m->root_node = root_node;
    m->fs_type = fs_type;
    m->read_only = read_only;
    return true;
}

bool vfs_unmount(const char *mount_point)
{
    if (mount_point == 0) return false;
    for (uint32_t i = 0; i < g_mount_count; ++i) {
        if (strcmp(g_mounts[i].mount_point, mount_point) == 0) {
            /* Sposta gli ultimi. */
            g_mounts[i] = g_mounts[g_mount_count - 1u];
            g_mount_count--;
            return true;
        }
    }
    return false;
}

vfs_mount_t *vfs_find_mount(const char *path, char *relative_path,
                            size_t relative_path_size)
{
    if (path == 0 || relative_path == 0 || relative_path_size == 0u)
        return 0;

    /* Trova il mount point più lungo che corrisponda all'inizio del path. */
    vfs_mount_t *best = 0;
    size_t best_len = 0;

    for (uint32_t i = 0; i < g_mount_count; ++i) {
        size_t mp_len = strlen(g_mounts[i].mount_point);
        if (mp_len > best_len &&
            strncmp(path, g_mounts[i].mount_point, mp_len) == 0 &&
            (path[mp_len] == '/' || path[mp_len] == 0 ||
             g_mounts[i].mount_point[mp_len - 1] == '/')) {
            best = &g_mounts[i];
            best_len = mp_len;
        }
    }

    if (best == 0) return 0;

    /* Calcola il percorso relativo. */
    const char *rel = path + best_len;
    if (*rel == '/') rel++;
    size_t rel_len = strlen(rel);
    if (rel_len >= relative_path_size) return 0;
    memcpy(relative_path, rel, rel_len + 1u);
    return best;
}

void vfs_mount_list(void)
{
    printf("[vfs] mount table:\n");
    for (uint32_t i = 0; i < g_mount_count; ++i) {
        printf("  %s -> fs_type=%u read_only=%s\n",
               g_mounts[i].mount_point, g_mounts[i].fs_type,
               g_mounts[i].read_only ? "yes" : "no");
    }
}
