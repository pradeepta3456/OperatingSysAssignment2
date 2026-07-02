#define _POSIX_C_SOURCE 200809L

#include "common/crypto_demo.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define VAULT_DIR "data/vault"
#define FILE_DIR "data/vault/files"
#define AUDIT_LOG "data/vault/audit.log"
#define MAX_USERS 8
#define MAX_FILES 16
#define MAX_CONTENT 2048

typedef struct {
    char username[32];
    char group[32];
    uint64_t password_hash;
} user_t;

typedef struct {
    char name[96];
    char owner[32];
    char group[32];
    char permissions[10];
    int encrypted;
    uint64_t integrity;
} file_meta_t;

static user_t users[MAX_USERS];
static size_t user_count = 0;
static file_meta_t files[MAX_FILES];
static size_t file_count = 0;

static void make_directory(const char *path, int mode) {
#ifdef _WIN32
    (void)mode;
    mkdir(path);
#else
    mkdir(path, (mode_t)mode);
#endif
}

static void ensure_directories(void) {
    make_directory("data", 0755);
    make_directory(VAULT_DIR, 0700);
    make_directory(FILE_DIR, 0700);
}

static void audit_event(const char *actor, const char *operation, const char *target, const char *status, const char *message) {
    FILE *log = fopen(AUDIT_LOG, "a");
    if (log == NULL) {
        perror("audit log");
        exit(EXIT_FAILURE);
    }
    time_t now = time(NULL);
    fprintf(log, "{\"time\":%ld,\"actor\":\"%s\",\"operation\":\"%s\",\"target\":\"%s\",\"status\":\"%s\",\"message\":\"%s\"}\n",
            (long)now, actor, operation, target, status, message);
    fclose(log);
}

static void build_path(const char *filename, char *out, size_t out_size) {
    if (strstr(filename, "..") != NULL || filename[0] == '/' || strchr(filename, '\\') != NULL) {
        fprintf(stderr, "blocked unsafe path: %s\n", filename);
        exit(EXIT_FAILURE);
    }
    snprintf(out, out_size, "%s/%s", FILE_DIR, filename);
}

static user_t *register_user(const char *username, const char *password, const char *group) {
    if (user_count >= MAX_USERS) {
        fprintf(stderr, "user store full\n");
        exit(EXIT_FAILURE);
    }
    user_t *user = &users[user_count++];
    snprintf(user->username, sizeof(user->username), "%s", username);
    snprintf(user->group, sizeof(user->group), "%s", group);
    user->password_hash = fnv1a_hash(password);
    audit_event(username, "register", "-", "success", "user registered");
    return user;
}

static user_t *authenticate(const char *username, const char *password) {
    uint64_t supplied = fnv1a_hash(password);
    for (size_t i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, username) == 0 && users[i].password_hash == supplied) {
            audit_event(username, "login", "-", "success", "authenticated");
            return &users[i];
        }
    }
    audit_event(username, "login", "-", "denied", "invalid credentials");
    return NULL;
}

static file_meta_t *find_meta(const char *filename) {
    for (size_t i = 0; i < file_count; i++) {
        if (strcmp(files[i].name, filename) == 0) {
            return &files[i];
        }
    }
    return NULL;
}

static int permission_offset(const user_t *user, const file_meta_t *meta, char action) {
    int base = 6;
    if (strcmp(user->username, meta->owner) == 0) {
        base = 0;
    } else if (strcmp(user->group, meta->group) == 0) {
        base = 3;
    }
    if (action == 'r') {
        return base;
    }
    if (action == 'w') {
        return base + 1;
    }
    return base + 2;
}

static int has_permission(const user_t *user, const file_meta_t *meta, char action) {
    return meta->permissions[permission_offset(user, meta, action)] == action;
}

static void require_permission(const user_t *user, const file_meta_t *meta, char action) {
    if (!has_permission(user, meta, action)) {
        audit_event(user->username, "permission", meta->name, "denied", "permission check failed");
        fprintf(stderr, "permission denied for %s on %s\n", user->username, meta->name);
        exit(EXIT_FAILURE);
    }
}

static void create_file(const user_t *user, const char *filename, const char *content, const char *permissions) {
    if (file_count >= MAX_FILES || strlen(permissions) != 9) {
        fprintf(stderr, "invalid file metadata\n");
        exit(EXIT_FAILURE);
    }
    char path[160];
    build_path(filename, path, sizeof(path));
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        perror("create file");
        exit(EXIT_FAILURE);
    }
    fputs(content, file);
    fclose(file);

    file_meta_t *meta = &files[file_count++];
    snprintf(meta->name, sizeof(meta->name), "%s", filename);
    snprintf(meta->owner, sizeof(meta->owner), "%s", user->username);
    snprintf(meta->group, sizeof(meta->group), "%s", user->group);
    snprintf(meta->permissions, sizeof(meta->permissions), "%s", permissions);
    meta->encrypted = 0;
    meta->integrity = checksum64((const unsigned char *)content, strlen(content));
    audit_event(user->username, "create", filename, "success", "file created");
}

static void read_file(const user_t *user, const char *filename, char *buffer, size_t buffer_size) {
    file_meta_t *meta = find_meta(filename);
    if (meta == NULL) {
        fprintf(stderr, "file not found: %s\n", filename);
        exit(EXIT_FAILURE);
    }
    require_permission(user, meta, 'r');
    if (meta->encrypted) {
        fprintf(stderr, "file is encrypted; decrypt before reading\n");
        exit(EXIT_FAILURE);
    }
    char path[160];
    build_path(filename, path, sizeof(path));
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        perror("read file");
        exit(EXIT_FAILURE);
    }
    size_t read = fread(buffer, 1, buffer_size - 1, file);
    buffer[read] = '\0';
    fclose(file);
    audit_event(user->username, "read", filename, "success", "file read");
}

static void write_file(const user_t *user, const char *filename, const char *content) {
    file_meta_t *meta = find_meta(filename);
    if (meta == NULL) {
        fprintf(stderr, "file not found: %s\n", filename);
        exit(EXIT_FAILURE);
    }
    require_permission(user, meta, 'w');
    if (meta->encrypted) {
        fprintf(stderr, "decrypt before writing\n");
        exit(EXIT_FAILURE);
    }
    char path[160];
    build_path(filename, path, sizeof(path));
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        perror("write file");
        exit(EXIT_FAILURE);
    }
    fputs(content, file);
    fclose(file);
    meta->integrity = checksum64((const unsigned char *)content, strlen(content));
    audit_event(user->username, "write", filename, "success", "file written");
}

static void encrypt_file(const user_t *user, const char *filename, const char *password) {
    file_meta_t *meta = find_meta(filename);
    require_permission(user, meta, 'w');
    char path[160];
    unsigned char plain[MAX_CONTENT];
    unsigned char cipher[MAX_CONTENT];
    unsigned char key[32];
    const unsigned char salt[] = "coursework-salt";
    build_path(filename, path, sizeof(path));

    FILE *file = fopen(path, "rb");
    size_t len = fread(plain, 1, sizeof(plain), file);
    fclose(file);
    derive_demo_key(password, salt, sizeof(salt), key, sizeof(key));
    xor_stream_crypt(plain, cipher, len, key, sizeof(key));

    file = fopen(path, "wb");
    fwrite(cipher, 1, len, file);
    fclose(file);
    meta->encrypted = 1;
    meta->integrity = checksum64(cipher, len);
    audit_event(user->username, "encrypt", filename, "success", "file encrypted");
}

static void decrypt_file(const user_t *user, const char *filename, const char *password) {
    file_meta_t *meta = find_meta(filename);
    require_permission(user, meta, 'r');
    char path[160];
    unsigned char cipher[MAX_CONTENT];
    unsigned char plain[MAX_CONTENT];
    unsigned char key[32];
    const unsigned char salt[] = "coursework-salt";
    build_path(filename, path, sizeof(path));

    FILE *file = fopen(path, "rb");
    size_t len = fread(cipher, 1, sizeof(cipher), file);
    fclose(file);
    if (checksum64(cipher, len) != meta->integrity) {
        audit_event(user->username, "decrypt", filename, "denied", "integrity mismatch");
        fprintf(stderr, "integrity check failed\n");
        exit(EXIT_FAILURE);
    }
    derive_demo_key(password, salt, sizeof(salt), key, sizeof(key));
    xor_stream_crypt(cipher, plain, len, key, sizeof(key));
    file = fopen(path, "wb");
    fwrite(plain, 1, len, file);
    fclose(file);
    meta->encrypted = 0;
    meta->integrity = checksum64(plain, len);
    audit_event(user->username, "decrypt", filename, "success", "file decrypted");
}

static void delete_file_secure(const user_t *user, const char *filename) {
    file_meta_t *meta = find_meta(filename);
    require_permission(user, meta, 'w');
    char path[160];
    build_path(filename, path, sizeof(path));
    unlink(path);
    audit_event(user->username, "delete", filename, "success", "file deleted");
}

static void run_demo(void) {
    ensure_directories();
    remove(AUDIT_LOG);

    user_t *alice = register_user("alice", "password123", "students");
    register_user("bob", "password456", "visitors");
    alice = authenticate("alice", "password123");
    user_t *bob = authenticate("bob", "password456");
    if (alice == NULL || bob == NULL) {
        fprintf(stderr, "demo authentication failed\n");
        exit(EXIT_FAILURE);
    }

    create_file(alice, "notes.txt", "Sensitive operating systems coursework notes", "rw-r-----");
    char buffer[MAX_CONTENT];
    read_file(alice, "notes.txt", buffer, sizeof(buffer));
    printf("alice_read=%s\n", buffer);
    write_file(alice, "notes.txt", "Updated sensitive notes with audit trail");
    encrypt_file(alice, "notes.txt", "file-password");
    printf("encrypted=true\n");
    decrypt_file(alice, "notes.txt", "file-password");
    read_file(alice, "notes.txt", buffer, sizeof(buffer));
    printf("after_decrypt=%s\n", buffer);
    printf("bob_can_read=%s\n", has_permission(bob, find_meta("notes.txt"), 'r') ? "true" : "false");
    delete_file_secure(alice, "notes.txt");
    printf("audit_log=%s\n", AUDIT_LOG);
}

int main(int argc, char **argv) {
    if (argc < 2 || strcmp(argv[1], "demo") != 0) {
        fprintf(stderr, "usage: %s demo\n", argv[0]);
        return EXIT_FAILURE;
    }
    run_demo();
    return EXIT_SUCCESS;
}
