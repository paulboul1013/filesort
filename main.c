#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>   // strcasecmp (Linux/macOS)
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>

#define MAX_PATH 512
#define MAX_EXT  16

typedef struct {
    const char *ext;     // 副檔名（含 .），例如 ".png"
    const char *folder;  // 要搬去的資料夾，例如 "Images"
} Rule;

typedef enum {
    CONFLICT_RENAME = 0,
    CONFLICT_SKIP,
    CONFLICT_OVERWRITE
} ConflictMode;

/* 規則表：副檔名 -> 目標資料夾 */
static Rule rules[] = {
    {".txt",  "Documents"},
    {".pdf",  "Documents"},
    {".doc",  "Documents"},
    {".docx", "Documents"},

    {".jpg",  "Images"},
    {".png",  "Images"},
    {".gif",  "Images"},

    {".mp4",  "Videos"},
    {".mkv",  "Videos"},

    {".mp3",  "Music"},
    {".wav",  "Music"},

    {".zip",  "Archives"},
    {".tar",  "Archives"},
    {".gz",   "Archives"},

    {NULL, NULL}
};

/* 取得副檔名指標（回傳指向 filename 內部的 '.' 位置），找不到回傳 NULL */
static const char* get_extension(const char *filename) {
    const char *dot = strrchr(filename, '.');
    if (!dot || dot == filename) return NULL; // 例如 "README" 或 ".bashrc"
    return dot;                               // 例如 ".png"
}

/* 用副檔名查規則表，回傳目標資料夾名稱；找不到就回 "Others" */
static const char* find_folder(const char *ext) {
    if (!ext) return "Others";

    for (int i = 0; rules[i].ext != NULL; i++) {
        if (strcasecmp(ext, rules[i].ext) == 0) {
            return rules[i].folder;
        }
    }
    return "Others";
}

/* 確保目錄存在：不存在就 mkdir；存在就當成功 */
static int create_dir(const char *path) {
    struct stat st = {0};
    if (stat(path, &st) == -1) {
        return mkdir(path, 0755);
    }
    return 0;
}

/* 搬檔：rename 在同一個檔案系統內等同「移動」 */
static int move_file(const char *src, const char *dest) {
    if (!src || !dest) return -1;
    return rename(src, dest);
}

static int path_exists(const char *path) {
    struct stat st;
    return (path && stat(path, &st) == 0);
}

static const char *conflict_mode_name(ConflictMode mode) {
    switch (mode) {
        case CONFLICT_SKIP:
            return "skip";
        case CONFLICT_OVERWRITE:
            return "overwrite";
        case CONFLICT_RENAME:
        default:
            return "rename";
    }
}

static int parse_conflict_mode(const char *value, ConflictMode *mode) {
    if (!value || !mode) {
        return -1;
    }

    if (strcmp(value, "rename") == 0) {
        *mode = CONFLICT_RENAME;
        return 0;
    }

    if (strcmp(value, "skip") == 0) {
        *mode = CONFLICT_SKIP;
        return 0;
    }

    if (strcmp(value, "overwrite") == 0) {
        *mode = CONFLICT_OVERWRITE;
        return 0;
    }

    return -1;
}

static int join_path(char *out, size_t out_size, const char *left, const char *right) {
    int written;

    if (!out || !left || !right || out_size == 0) {
        return -1;
    }

    written = snprintf(out, out_size, "%s/%s", left, right);
    if (written < 0 || (size_t)written >= out_size) {
        return -1;
    }

    return 0;
}

static void split_filename(const char *filename, char *base, size_t base_size, char *ext, size_t ext_size) {
    if (!filename || !base || !ext || base_size == 0 || ext_size == 0) {
        return;
    }

    base[0] = '\0';
    ext[0] = '\0';

    const char *dot = strrchr(filename, '.');
    if (!dot || dot == filename) {
        snprintf(base, base_size, "%s", filename ? filename : "");
        return;
    }

    size_t base_len = (size_t)(dot - filename);
    if (base_len >= base_size) {
        base_len = base_size - 1;
    }
    memcpy(base, filename, base_len);
    base[base_len] = '\0';
    snprintf(ext, ext_size, "%s", dot);
}

static int build_unique_dest_path(const char *dest_folder, const char *filename, char *out_path, size_t out_size) {
    if (!dest_folder || !filename || !out_path || out_size == 0) {
        return -1;
    }

    char candidate[MAX_PATH];
    if (join_path(candidate, sizeof(candidate), dest_folder, filename) != 0) {
        return -1;
    }

    if (!path_exists(candidate)) {
        if (snprintf(out_path, out_size, "%s", candidate) >= (int)out_size) {
            return -1;
        }
        return 0;
    }

    char base[MAX_PATH];
    char ext[MAX_EXT];
    split_filename(filename, base, sizeof(base), ext, sizeof(ext));

    for (int n = 1; n < 10000; n++) {
        int written;

        if (ext[0] != '\0') {
            written = snprintf(candidate, sizeof(candidate), "%s/%s(%d)%s", dest_folder, base, n, ext);
        } else {
            written = snprintf(candidate, sizeof(candidate), "%s/%s(%d)", dest_folder, base, n);
        }

        if (written < 0 || (size_t)written >= sizeof(candidate)) {
            return -1;
        }

        if (!path_exists(candidate)) {
            if (snprintf(out_path, out_size, "%s", candidate) >= (int)out_size) {
                return -1;
            }
            return 0;
        }
    }

    return -1;
}

static int build_dest_path(
    const char *dest_folder,
    const char *filename,
    ConflictMode conflict_mode,
    char *out_path,
    size_t out_size
) {
    char candidate[MAX_PATH];

    if (!dest_folder || !filename || !out_path || out_size == 0) {
        return -1;
    }

    if (join_path(candidate, sizeof(candidate), dest_folder, filename) != 0) {
        return -1;
    }

    if (conflict_mode == CONFLICT_RENAME) {
        return build_unique_dest_path(dest_folder, filename, out_path, out_size);
    }

    if (snprintf(out_path, out_size, "%s", candidate) >= (int)out_size) {
        return -1;
    }

    return 0;
}

/* 把路徑尾巴的 '/' 去掉，避免組 path 時變成 "//" */
static void cleanup_path(char *path) {
    if (!path) return;
    size_t len = strlen(path);
    if (len > 0 && path[len - 1] == '/') {
        path[len - 1] = '\0';
    }
}

/* 主功能：掃描目錄，把「檔案」依副檔名搬進對應資料夾 */
static int organize_directory(const char *target_dir, int dry_run, ConflictMode conflict_mode) {
    if (!target_dir) {
        fprintf(stderr, "Error: null directory path\n");
        return -1;
    }

    DIR *dir = opendir(target_dir);
    if (!dir) {
        perror("Failed to open directory");
        return -1;
    }

    char work_dir[MAX_PATH];
    strncpy(work_dir, target_dir, MAX_PATH - 1);
    work_dir[MAX_PATH - 1] = '\0';
    cleanup_path(work_dir);

    struct dirent *entry;
    int moved = 0, failed = 0;

    while ((entry = readdir(dir)) != NULL) {
        /* 跳過 "." 和 ".." */
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        /* 拼出完整路徑：work_dir/filename */
        char full_path[MAX_PATH];
        if (join_path(full_path, sizeof(full_path), work_dir, entry->d_name) != 0) {
            fprintf(stderr, "Path too long, skipped: %s\n", entry->d_name);
            failed++;
            continue;
        }

        /* 只處理「一般檔案」，資料夾略過 */
        struct stat file_stat;
        if (stat(full_path, &file_stat) == -1 || S_ISDIR(file_stat.st_mode)) {
            continue;
        }

        const char *ext = get_extension(entry->d_name);
        const char *folder = find_folder(ext);

        /* 確保目標資料夾存在：work_dir/folder */
        char dest_folder[MAX_PATH];
        if (join_path(dest_folder, sizeof(dest_folder), work_dir, folder) != 0) {
            fprintf(stderr, "Destination path too long for folder: %s\n", folder);
            failed++;
            continue;
        }

        /* 目標檔案路徑：依衝突策略決定是否改名、略過或覆蓋 */
        char dest_path[MAX_PATH];
        if (build_dest_path(dest_folder, entry->d_name, conflict_mode, dest_path, sizeof(dest_path)) != 0) {
            fprintf(stderr, "Failed to resolve destination path for: %s\n", entry->d_name);
            failed++;
            continue;
        }

        const char *dest_name = strrchr(dest_path, '/');
        dest_name = dest_name ? dest_name + 1 : dest_path;

        if (conflict_mode == CONFLICT_SKIP && path_exists(dest_path)) {
            printf("%s: %s -> %s/%s\n", dry_run ? "[DRY-RUN] Would skip" : "Skipped", entry->d_name, folder, dest_name);
            continue;
        }

        if (dry_run) {
            if (conflict_mode == CONFLICT_OVERWRITE && path_exists(dest_path)) {
                printf("[DRY-RUN] Would overwrite: %s -> %s/%s\n", entry->d_name, folder, dest_name);
            } else {
                printf("[DRY-RUN] Would move: %s -> %s/%s\n", entry->d_name, folder, dest_name);
            }
            moved++;
            continue;
        }

        if (create_dir(dest_folder) == -1) {
            fprintf(stderr, "Failed to create dir: %s\n", dest_folder);
            failed++;
            continue;
        }

        if (move_file(full_path, dest_path) == 0) {
            printf("Moved: %s -> %s/%s\n", entry->d_name, folder, dest_name);
            moved++;
        } else {
            fprintf(stderr, "Failed to move: %s\n", entry->d_name);
            failed++;
        }
    }

    closedir(dir);
    if (dry_run) {
        printf("\nDry run done! %d file(s) would be moved, %d failed checks\n", moved, failed);
    } else {
        printf("\nDone! %d moved, %d failed\n", moved, failed);
    }
    return 0;
}

int main(int argc, char *argv[]) {
    const char *target = ".";
    int target_set = 0;
    int dry_run = 0;
    ConflictMode conflict_mode = CONFLICT_RENAME;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--dry-run") == 0) {
            dry_run = 1;
        } else if (strncmp(argv[i], "--conflict=", 11) == 0) {
            if (parse_conflict_mode(argv[i] + 11, &conflict_mode) != 0) {
                fprintf(stderr, "Invalid conflict mode: %s\n", argv[i] + 11);
                fprintf(stderr, "Usage: %s [directory] [--dry-run] [--conflict=rename|skip|overwrite]\n", argv[0]);
                return EXIT_FAILURE;
            }
        } else if (!target_set) {
            target = argv[i];
            target_set = 1;
        } else {
            fprintf(stderr, "Usage: %s [directory] [--dry-run] [--conflict=rename|skip|overwrite]\n", argv[0]);
            return EXIT_FAILURE;
        }
    }

    printf("%s files in: %s\n\n", dry_run ? "Dry run for" : "Organizing", target);
    printf("Conflict mode: %s\n\n", conflict_mode_name(conflict_mode));

    if (organize_directory(target, dry_run, conflict_mode) != 0) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
