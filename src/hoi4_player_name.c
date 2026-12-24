/*
 * hoi4_player_name.dll - Persists the HOI4 multiplayer player name in
 * plugins\hoi4_player_name\hoi4_player_name.txt (UTF-8 with BOM)
 * instead of settings.txt.
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 COOOER（海藻怡）
 *
 * Target: Hearts of Iron IV hoi4.exe SHA256
 * d4584fdaf6593ca08696715c8fb773a87bde28727c92b6b7f796c9b01aab16fe
 *
 * Hook points (RVA):
 *   0x211d00  settings token dispatcher: load our file on startup and ignore
 *             the settings.txt lastplayer token (which otherwise runs the
 *             CP1252->ASCII transliterator at 0x2559db0 and turns Chinese UTF-8
 *             into 'a??'-style garbage).
 *   0x2132c0  player name setter: save the new UTF-8 name to our file, then
 *             perform the original std::string::assign behavior.
 *   0x213630  save-settings callback: refresh our file before saving.
 *   0x254fec0 settings string writer: skip token 0x280e (lastplayer) so the
 *             name is no longer written into settings.txt.
 *   0x1d7d2f0 multiplayer view OnShow: refresh model+0x1b0 from our saved
 *             name before the "playername" editbox is populated.
 *   0x1d7d5b0 multiplayer view update: read the "playername" editbox every
 *             frame and commit changes immediately to model+0x1b0, app+0x1a0
 *             and our file, so returning to the main menu no longer needs a
 *             host/exit cycle to make the new name stick.
 *   0x1908320 CPlayerLobby player-arrived handler: restore the coloured name
 *             into the incoming player data before it is used for the chat
 *             arrival line and for CPlayerLobby::AddPlayer.
 *   0x1c4e740 profile badge update: the in-room player entry builds its name
 *             from the lobby player data, where the network layer has stripped
 *             the 0x11 colour-code bytes. When the badge name matches our saved
 *             name (ignoring colour codes), restore the full coloured name
 *             before the badge writes it to its text widget.
 *   0x1f783d0 career profile view constructor: record the main-menu career
 *             profile view (caller 0x1d63ca2) so friend profile views are left
 *             untouched.
 *   0x1f79c70 career profile header update: the local career profile shows the
 *             Steam persona name (e.g. "Noob") in its name std::string at
 *             view+0x7a40. Replace it with our saved multiplayer name before the
 *             original update copies it to the "name" text widget.
 *
 * No CRT dependency; imports only KERNEL32.dll.
 */

typedef unsigned int DWORD;
typedef unsigned int UINT;
typedef unsigned short WCHAR;
typedef int BOOL;
typedef void *HANDLE;
typedef void *HMODULE;
typedef void *HINSTANCE;
typedef void *LPVOID;
typedef unsigned long long SIZE_T;

#define DLL_PROCESS_ATTACH 1
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 1u
#define FILE_SHARE_WRITE 2u
#define OPEN_EXISTING 3u
#define CREATE_ALWAYS 2u
#define FILE_ATTRIBUTE_NORMAL 0x80u
#define INVALID_HANDLE_VALUE ((HANDLE)(long long)-1)
#define MEM_COMMIT 0x1000u
#define MEM_RESERVE 0x2000u
#define PAGE_EXECUTE_READWRITE 0x40u
#define MOVEFILE_REPLACE_EXISTING 0x1u
#define MOVEFILE_WRITE_THROUGH 0x8u

#define IMAGE_BASE_RVA_DISPATCH 0x211d00u
#define IMAGE_BASE_RVA_SETTER 0x2132c0u
#define IMAGE_BASE_RVA_SAVE_SETTINGS 0x213630u
#define IMAGE_BASE_RVA_STRING_WRITER 0x254fec0u
#define IMAGE_BASE_RVA_STD_STRING_ASSIGN 0x12b670u
#define IMAGE_BASE_RVA_VIEW_SHOW 0x1d7d2f0u
#define IMAGE_BASE_RVA_VIEW_UPDATE 0x1d7d5b0u
#define IMAGE_BASE_RVA_READ_PLAYERNAME 0x1d7c560u
#define IMAGE_BASE_RVA_BADGE_UPDATE 0x1c4e740u
#define IMAGE_BASE_RVA_PLAYER_ARRIVED 0x1908320u
#define IMAGE_BASE_RVA_CAREER_VIEW_INIT 0x1f783d0u
#define IMAGE_BASE_RVA_CAREER_UPDATE 0x1f79c70u
#define IMAGE_BASE_RVA_CAREER_MAINMENU_RETURN 0x1d63ca2u
#define CAREER_NAME_OFFSET 0x7a40u
#define IMAGE_BASE_RVA_FREE_STRING 0x25aa738u
#define IMAGE_BASE_RVA_APP_SLOT 0x33ee1f8u

#define TOKEN_LASTPLAYER 0x280eu
#define PROFILE_NAME_MAX 512u
#define PROFILE_DIR_NAME L"hoi4_player_name"
#define PROFILE_FILE_NAME L"hoi4_player_name.txt"
#define PROFILE_TEMP_NAME L"hoi4_player_name.tmp"
#define LOG_FILE_NAME L"hoi4_player_name.log"
#define CONFIG_FILE_NAME L"hoi4_player_name.ini"

__declspec(dllimport) BOOL DisableThreadLibraryCalls(HMODULE);
__declspec(dllimport) HMODULE GetModuleHandleW(const WCHAR *);
__declspec(dllimport) DWORD GetModuleFileNameW(HMODULE, WCHAR *, DWORD);
__declspec(dllimport) HANDLE CreateFileW(const WCHAR *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
__declspec(dllimport) BOOL ReadFile(HANDLE, void *, DWORD, DWORD *, void *);
__declspec(dllimport) BOOL WriteFile(HANDLE, const void *, DWORD, DWORD *, void *);
__declspec(dllimport) BOOL FlushFileBuffers(HANDLE);
__declspec(dllimport) BOOL CloseHandle(HANDLE);
__declspec(dllimport) BOOL MoveFileExW(const WCHAR *, const WCHAR *, DWORD);
__declspec(dllimport) BOOL CreateDirectoryW(const WCHAR *, void *);
__declspec(dllimport) BOOL DeleteFileW(const WCHAR *);
__declspec(dllimport) DWORD GetLastError(void);
__declspec(dllimport) BOOL VirtualProtect(void *, SIZE_T, DWORD, DWORD *);
__declspec(dllimport) LPVOID VirtualAlloc(LPVOID, SIZE_T, DWORD, DWORD);
__declspec(dllimport) BOOL FlushInstructionCache(HANDLE, const void *, SIZE_T);
__declspec(dllimport) HANDLE GetCurrentProcess(void);

#if defined(_MSC_VER)
#pragma function(memcpy)
#define USED
#else
#define USED __attribute__((used))
#endif

#if defined(__MINGW32__) && !defined(_MSC_VER)
unsigned long _tls_index = 0;
#endif

typedef void (*AssignFn)(void *dst, const char *src, SIZE_T len);
typedef void *(*GetModelFn)(void *owner);
typedef void *(*ReadPlayerNameFn)(void *view, void *out_string);
typedef void (*FreeMemoryFn)(void *data, SIZE_T size);

static unsigned char *g_base;
static HMODULE g_module;
static WCHAR g_dll_path[520];
static WCHAR g_dir_path[600];
static WCHAR g_data_path[600];
static WCHAR g_temp_path[620];
static WCHAR g_log_path[620];
static WCHAR g_config_path[620];

static AssignFn g_assign_fn;
static void *g_tramp_dispatch;
static void *g_tramp_save_settings;
static void *g_tramp_writer;
static void *g_tramp_view_show;
static void *g_tramp_view_update;
static void *g_tramp_badge_update;
static void *g_tramp_player_arrived;
static void *g_tramp_career_view_init;
static void *g_tramp_career_update;

static void write_load_log(void);

static int g_loaded;
static int g_initialized;
static int g_config_loaded;
static int g_career_mode = 1; /* hoi4_player_name.ini career_name: 1 = yes (follow multiplayer), 0 = no (vanilla) */
static int g_hook_dispatch;
static int g_hook_setter;
static int g_hook_save;
static int g_hook_writer;
static int g_hook_view_show;
static int g_hook_view_update;
static int g_hook_badge_update;
static int g_hook_player_arrived;
static int g_hook_career_view_init;
static int g_hook_career_update;
static int g_hook_read_helper;
static int g_immediate_hooks_ok;
static int g_hook_error_stage;
static DWORD g_hook_error_code;
static volatile int g_io_busy;

static char g_profile_name[PROFILE_NAME_MAX + 1];
static unsigned int g_profile_length;
static char g_last_edit_name[PROFILE_NAME_MAX + 1];
static unsigned int g_last_edit_length;
static int g_edit_baseline_ready;
static int g_view_show_hits;
static int g_view_update_hits;
static int g_commit_hits;
static int g_badge_hits;
static int g_badge_patches;
static int g_player_arrived_hits;
static int g_player_arrived_patches;
static void *g_main_career_view;
static int g_career_init_hits;
static int g_career_update_hits;
static int g_career_patches;
static char g_last_written[PROFILE_NAME_MAX + 1];
static unsigned int g_last_written_length;

/* ------------------------------------------------------------------------- */
/* Small freestanding helpers                                                */
/* ------------------------------------------------------------------------- */

USED void *memcpy(void *destination, const void *source, SIZE_T size)
{
    unsigned char *out = (unsigned char *)destination;
    const unsigned char *in = (const unsigned char *)source;
    while (size != 0) {
        *out++ = *in++;
        --size;
    }
    return destination;
}

static SIZE_T text_len(const char *text)
{
    SIZE_T length = 0;
    if (!text) return 0;
    while (text[length] != 0) ++length;
    return length;
}

static int bytes_equal(const char *a, unsigned int a_len, const char *b, unsigned int b_len)
{
    unsigned int i;
    if (a_len != b_len) return 0;
    for (i = 0; i < a_len; ++i) {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}

static void copy_chars(char *dst, const char *src, unsigned int count)
{
    unsigned int i;
    for (i = 0; i < count; ++i) dst[i] = src[i];
    dst[count] = 0;
}

static int is_trim_char(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == 0;
}

/* Trim ASCII whitespace/NUL and keep only complete UTF-8 sequences up to max. */
static unsigned int normalize_name(const char *input, unsigned int input_len, char *output)
{
    unsigned int start = 0;
    unsigned int end = input_len;
    unsigned int out_pos = 0;

    while (start < end && is_trim_char((unsigned char)input[start])) ++start;
    while (end > start && is_trim_char((unsigned char)input[end - 1])) --end;

    while (start < end) {
        unsigned char c = (unsigned char)input[start];
        unsigned int need = 1;
        unsigned int j;
        if (c >= 0xC2u && c <= 0xDFu) need = 2;
        else if (c >= 0xE0u && c <= 0xEFu) need = 3;
        else if (c >= 0xF0u && c <= 0xF4u) need = 4;
        if (start + need > end) break;
        if (out_pos + need > PROFILE_NAME_MAX) break;
        for (j = 0; j < need; ++j) output[out_pos + j] = input[start + j];
        out_pos += need;
        start += need;
    }
    output[out_pos] = 0;
    return out_pos;
}

/* Copy a player name with HOI4 colour codes removed. Internally the game
 * stores a colour sequence as 0x11 + colour character (e.g. 0x11 '4' for
 * blue); some text paths may also carry UTF-8 U+00A7 (C2 A7) + colour char. */
static unsigned int strip_color_codes(const char *input, unsigned int input_len, char *output)
{
    unsigned int i = 0;
    unsigned int out_pos = 0;
    while (i < input_len) {
        unsigned char c = (unsigned char)input[i];
        if (c == 0x11u && i + 1 < input_len) {
            i += 2;
            continue;
        }
        if (c == 0xC2u && i + 2 < input_len &&
            (unsigned char)input[i + 1] == 0xA7u) {
            i += 3;
            continue;
        }
        if (out_pos < PROFILE_NAME_MAX) output[out_pos++] = input[i];
        ++i;
    }
    output[out_pos] = 0;
    return out_pos;
}

/* Remove only the colour marker bytes but keep the following colour letter.
 * Used as a fallback match when the lobby layer stripped control bytes only. */
static unsigned int strip_color_markers_only(const char *input, unsigned int input_len, char *output)
{
    unsigned int i = 0;
    unsigned int out_pos = 0;
    while (i < input_len) {
        unsigned char c = (unsigned char)input[i];
        if (c == 0x11u) {
            ++i;
            continue;
        }
        if (c == 0xC2u && i + 1 < input_len &&
            (unsigned char)input[i + 1] == 0xA7u) {
            i += 2;
            continue;
        }
        if (out_pos < PROFILE_NAME_MAX) output[out_pos++] = input[i];
        ++i;
    }
    output[out_pos] = 0;
    return out_pos;
}

static void append_wide(WCHAR *dst, DWORD *length, DWORD capacity, const WCHAR *text)
{
    while (*text != 0 && *length + 1 < capacity) {
        dst[*length] = *text;
        ++*length;
        ++text;
    }
    if (capacity != 0) dst[*length] = 0;
}

static void append_wide_char(WCHAR *dst, DWORD *length, DWORD capacity, WCHAR c)
{
    if (*length + 1 < capacity) {
        dst[*length] = c;
        ++*length;
        dst[*length] = 0;
    }
}

static void append_decimal(char *dst, unsigned int *length, unsigned int capacity, DWORD value)
{
    char tmp[16];
    unsigned int count = 0;
    do {
        tmp[count++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0 && count < 10u);
    while (count != 0 && *length + 1 < capacity) {
        dst[*length] = tmp[--count];
        ++*length;
    }
    if (capacity != 0) dst[*length] = 0;
}

static void append_text(char *dst, unsigned int *length, unsigned int capacity, const char *text)
{
    while (text && *text != 0 && *length + 1 < capacity) {
        dst[*length] = *text++;
        ++*length;
    }
    if (capacity != 0) dst[*length] = 0;
}

/* ------------------------------------------------------------------------- */
/* File paths and persistence                                                */
/* ------------------------------------------------------------------------- */

static int init_paths(HMODULE module)
{
    DWORD path_length;
    DWORD dir_length;
    DWORD length;

    path_length = GetModuleFileNameW(module, g_dll_path, 520);
    if (path_length == 0 || path_length >= 520) return 0;
    g_dll_path[path_length] = 0;

    dir_length = path_length;
    while (dir_length != 0 && g_dll_path[dir_length - 1] != L'\\' &&
           g_dll_path[dir_length - 1] != L'/') {
        --dir_length;
    }
    if (dir_length == 0) return 0;

    length = 0;
    g_dir_path[0] = 0;
    append_wide(g_dir_path, &length, 600, g_dll_path);
    length = dir_length;
    g_dir_path[length] = 0;
    append_wide(g_dir_path, &length, 600, PROFILE_DIR_NAME);
    append_wide_char(g_dir_path, &length, 600, L'\\');

    length = 0;
    g_data_path[0] = 0;
    append_wide(g_data_path, &length, 600, g_dir_path);
    append_wide(g_data_path, &length, 600, PROFILE_FILE_NAME);

    length = 0;
    g_temp_path[0] = 0;
    append_wide(g_temp_path, &length, 620, g_dir_path);
    append_wide(g_temp_path, &length, 620, PROFILE_TEMP_NAME);

    length = 0;
    g_log_path[0] = 0;
    append_wide(g_log_path, &length, 620, g_dir_path);
    append_wide(g_log_path, &length, 620, LOG_FILE_NAME);

    length = 0;
    g_config_path[0] = 0;
    append_wide(g_config_path, &length, 620, g_dir_path);
    append_wide(g_config_path, &length, 620, CONFIG_FILE_NAME);
    CreateDirectoryW(g_dir_path, 0);
    return 1;
}

static int write_all(HANDLE file, const void *data, DWORD size)
{
    const unsigned char *ptr = (const unsigned char *)data;
    DWORD remaining = size;
    while (remaining != 0) {
        DWORD written = 0;
        if (!WriteFile(file, ptr, remaining, &written, 0) || written == 0) return 0;
        ptr += written;
        remaining -= written;
    }
    return 1;
}

static void remember_last_written(const char *data, unsigned int len)
{
    copy_chars(g_last_written, data, len);
    g_last_written_length = len;
}

static int write_profile(const char *data, unsigned int len)
{
    unsigned char buffer[PROFILE_NAME_MAX + 3];
    HANDLE file;
    DWORD written = 0;
    int ok = 0;

    if (len == 0 || len > PROFILE_NAME_MAX) return 0;
    if (g_io_busy) return 0;
    g_io_busy = 1;

    if (bytes_equal(g_last_written, g_last_written_length, data, len)) {
        g_io_busy = 0;
        return 1;
    }

    CreateDirectoryW(g_dir_path, 0);

    buffer[0] = 0xEF;
    buffer[1] = 0xBB;
    buffer[2] = 0xBF;
    {
        unsigned int i;
        for (i = 0; i < len; ++i) buffer[3 + i] = (unsigned char)data[i];
    }

    file = CreateFileW(g_temp_path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, 0);
    if (file != INVALID_HANDLE_VALUE) {
        if (write_all(file, buffer, len + 3)) {
            FlushFileBuffers(file);
            ok = 1;
        }
        CloseHandle(file);
    }

    if (ok) {
        if (!MoveFileExW(g_temp_path, g_data_path,
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            ok = 0;
        }
    }

    if (!ok) {
        file = CreateFileW(g_data_path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (file != INVALID_HANDLE_VALUE) {
            if (write_all(file, buffer, len + 3)) {
                FlushFileBuffers(file);
                ok = 1;
            }
            CloseHandle(file);
        }
        DeleteFileW(g_temp_path);
    }

    if (ok) remember_last_written(data, len);
    g_io_busy = 0;
    return ok;
}

static unsigned int read_profile(char *output)
{
    HANDLE file;
    unsigned char buffer[2048];
    DWORD read = 0;
    unsigned int start = 0;

    output[0] = 0;
    CreateDirectoryW(g_dir_path, 0);
    file = CreateFileW(g_data_path, GENERIC_READ,
                       FILE_SHARE_READ | FILE_SHARE_WRITE | 4u, 0, OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE) return 0;
    if (!ReadFile(file, buffer, (DWORD)sizeof(buffer), &read, 0)) read = 0;
    CloseHandle(file);
    if (read == 0) return 0;

    if (read >= 3 && buffer[0] == 0xEF && buffer[1] == 0xBB && buffer[2] == 0xBF) start = 3;
    return normalize_name((const char *)buffer + start, read - start, output);
}

static int ascii_equal_ci(const char *value, unsigned int len, const char *literal)
{
    unsigned int i;
    for (i = 0; literal[i] != 0; ++i) {
        unsigned char a;
        unsigned char b;
        if (i >= len) return 0;
        a = (unsigned char)value[i];
        b = (unsigned char)literal[i];
        if (a >= 'A' && a <= 'Z') a = (unsigned char)(a + 32);
        if (b >= 'A' && b <= 'Z') b = (unsigned char)(b + 32);
        if (a != b) return 0;
    }
    return i == len;
}

static void create_default_config(void)
{
    static const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
    static const char content[] =
        "; hoi4_player_name 配置文件\r\n"
        "; 修改后重启游戏生效。\r\n"
        ";\r\n"
        "; career_name: 主菜单“生涯档案”是否跟随多人联机保存的玩家名\r\n"
        ";   yes = 跟随多人联机名（默认，支持颜色）\r\n"
        ";   no  = 不修改，保持原版（Steam / steam_api64 昵称）\r\n"
        "[hoi4_player_name]\r\n"
        "career_name=yes\r\n";
    HANDLE file;

    CreateDirectoryW(g_dir_path, 0);
    file = CreateFileW(g_config_path, GENERIC_WRITE, FILE_SHARE_READ, 0,
                       CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE) return;
    write_all(file, bom, 3);
    write_all(file, content, (DWORD)(sizeof(content) - 1));
    FlushFileBuffers(file);
    CloseHandle(file);
}

/* Load plugins\hoi4_player_name\hoi4_player_name.ini once at startup. Missing files get
 * a documented default config; unknown values fall back to career_name=yes. */
static void load_career_config(void)
{
    HANDLE file;
    unsigned char buffer[2048];
    DWORD read = 0;
    unsigned int i = 0;

    if (g_config_loaded) return;
    g_config_loaded = 1;
    g_career_mode = 1;
    CreateDirectoryW(g_dir_path, 0);

    file = CreateFileW(g_config_path, GENERIC_READ,
                       FILE_SHARE_READ | FILE_SHARE_WRITE | 4u, 0, OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE) {
        create_default_config();
        return;
    }
    if (!ReadFile(file, buffer, (DWORD)sizeof(buffer), &read, 0)) read = 0;
    CloseHandle(file);
    if (read >= 3 && buffer[0] == 0xEF && buffer[1] == 0xBB && buffer[2] == 0xBF) i = 3;

    while (i < read) {
        unsigned int line_start;
        unsigned int line_end;
        unsigned int eq;
        unsigned int key_start;
        unsigned int key_end;
        unsigned int value_start;
        unsigned int value_end;

        while (i < read && (buffer[i] == ' ' || buffer[i] == '\t' ||
                            buffer[i] == '\r' || buffer[i] == '\n')) {
            ++i;
        }
        line_start = i;
        while (i < read && buffer[i] != '\r' && buffer[i] != '\n') ++i;
        line_end = i;
        while (i < read && (buffer[i] == '\r' || buffer[i] == '\n')) ++i;

        while (line_end > line_start &&
               (buffer[line_end - 1] == ' ' || buffer[line_end - 1] == '\t')) {
            --line_end;
        }
        if (line_end == line_start) continue;
        if (buffer[line_start] == '#' || buffer[line_start] == ';') continue;
        if (line_start + 1 < line_end &&
            buffer[line_start] == '/' && buffer[line_start + 1] == '/') continue;

        eq = line_start;
        while (eq < line_end && buffer[eq] != '=') ++eq;
        if (eq == line_end) continue;

        key_start = line_start;
        key_end = eq;
        while (key_start < key_end &&
               (buffer[key_start] == ' ' || buffer[key_start] == '\t')) {
            ++key_start;
        }
        while (key_end > key_start &&
               (buffer[key_end - 1] == ' ' || buffer[key_end - 1] == '\t')) {
            --key_end;
        }
        value_start = eq + 1;
        while (value_start < line_end &&
               (buffer[value_start] == ' ' || buffer[value_start] == '\t')) {
            ++value_start;
        }
        value_end = line_end;
        while (value_end > value_start &&
               (buffer[value_end - 1] == ' ' || buffer[value_end - 1] == '\t')) {
            --value_end;
        }

        if (ascii_equal_ci((const char *)buffer + key_start, key_end - key_start,
                           "career_name")) {
            if (ascii_equal_ci((const char *)buffer + value_start,
                               value_end - value_start, "no")) {
                g_career_mode = 0;
            } else if (ascii_equal_ci((const char *)buffer + value_start,
                                      value_end - value_start, "yes")) {
                g_career_mode = 1;
            }
        }
    }
}

static void ensure_profile_loaded(void)
{
    char temp[PROFILE_NAME_MAX + 1];
    unsigned int len;

    if (g_initialized) return;
    g_initialized = 1;

    len = read_profile(temp);
    if (len == 0) {
        temp[0] = 'p'; temp[1] = 'l'; temp[2] = 'a'; temp[3] = 'y';
        temp[4] = 'e'; temp[5] = 'r'; temp[6] = 0;
        len = 6;
        remember_last_written("", 0);
        write_profile(temp, len);
    }
    copy_chars(g_profile_name, temp, len);
    g_profile_length = len;
}

static void save_name_bytes(const char *data, unsigned int len)
{
    char clean[PROFILE_NAME_MAX + 1];
    unsigned int clean_len;

    if (!data || len == 0 || len > PROFILE_NAME_MAX * 2) return;
    clean_len = normalize_name(data, len, clean);
    if (clean_len == 0) return;
    ensure_profile_loaded();
    write_profile(clean, clean_len);
    if (g_profile_length == 0) {
        copy_chars(g_profile_name, clean, clean_len);
        g_profile_length = clean_len;
    }
}

static void save_from_std_string(const void *string_object)
{
    const char *object = (const char *)string_object;
    SIZE_T length;
    SIZE_T capacity;
    const char *data;

    if (!object) return;
    length = *(const SIZE_T *)(object + 0x10);
    capacity = *(const SIZE_T *)(object + 0x18);
    if (length == 0 || length > PROFILE_NAME_MAX * 2) return;
    data = (capacity <= 0xF) ? object : *(const char *const *)object;
    save_name_bytes(data, (unsigned int)length);
}

static void call_std_string_assign(void *destination, const char *data, unsigned int len)
{
    if (!destination || !data || len == 0) return;
    if (!g_assign_fn) {
        g_assign_fn = (AssignFn)(g_base + IMAGE_BASE_RVA_STD_STRING_ASSIGN);
    }
    g_assign_fn(destination, data, len);
}

static void call_assign(void *app, const char *data, unsigned int len)
{
    if (!app || !data || len == 0) return;
    call_std_string_assign((char *)app + 0x1a0, data, len);
}

static void *get_app_object(void)
{
    if (!g_base) return 0;
    return *(void **)(g_base + IMAGE_BASE_RVA_APP_SLOT);
}

static void *get_multiplayer_model(void *view)
{
    unsigned char *owner;
    void **vtable;
    GetModelFn get_model;

    if (!view) return 0;
    owner = *(unsigned char **)((unsigned char *)view + 0x5d8);
    if (!owner) return 0;
    vtable = *(void ***)owner;
    if (!vtable) return 0;
    get_model = (GetModelFn)vtable[0x378 / 8];
    if (!get_model) return 0;
    return get_model(owner);
}

/* Read and sanitize the text currently shown in the "playername" editbox.
 * Returns the normalized byte length copied into output (output has room for
 * PROFILE_NAME_MAX + 1 bytes). The game's temporary std::string is freed. */
static unsigned int read_editbox_name(void *view, char *output)
{
    char raw[32];
    ReadPlayerNameFn read_fn;
    FreeMemoryFn free_fn;
    SIZE_T length;
    SIZE_T capacity;
    const char *data;
    unsigned int i;
    unsigned int result;

    output[0] = 0;
    if (!view || !g_base || !g_hook_read_helper) return 0;
    if (!*(void **)((unsigned char *)view + 0x5e8)) return 0;
    if (!*(void **)((unsigned char *)view + 0xb88)) return 0;

    for (i = 0; i < 32; ++i) raw[i] = 0;
    read_fn = (ReadPlayerNameFn)(g_base + IMAGE_BASE_RVA_READ_PLAYERNAME);
    read_fn(view, raw);

    length = *(SIZE_T *)(raw + 0x10);
    capacity = *(SIZE_T *)(raw + 0x18);
    data = (capacity <= 0xF) ? raw : *(const char * const *)raw;
    if (length > PROFILE_NAME_MAX * 2) length = PROFILE_NAME_MAX * 2;
    result = normalize_name(data, (unsigned int)length, output);

    if (capacity > 0xF) {
        free_fn = (FreeMemoryFn)(g_base + IMAGE_BASE_RVA_FREE_STRING);
        free_fn((void *)data, capacity + 1);
    }
    return result;
}

/* Runs before the multiplayer view's OnShow. Refresh the model's player name
 * from our file so the editbox is populated with the saved UTF-8 name even if
 * the game kept an older copy in the multiplayer profile object. */
void hoi4pn_view_show_handler(void *view)
{
    void *model;
    void *app;

    if (!view || !g_immediate_hooks_ok) return;
    ensure_profile_loaded();
    g_edit_baseline_ready = 0;

    ++g_view_show_hits;
    if (g_view_show_hits == 1) write_load_log();

    if (g_profile_length == 0) return;
    app = get_app_object();
    if (app) call_assign(app, g_profile_name, g_profile_length);
    model = get_multiplayer_model(view);
    if (model) {
        call_std_string_assign((char *)model + 0x1b0, g_profile_name, g_profile_length);
    }
}

/* Runs before the multiplayer view's per-frame update. Watches the editbox
 * text, and when it changes, commits it immediately to model+0x1b0,
 * app+0x1a0 and plugins\hoi4_player_name\hoi4_player_name.txt. This removes
 * the original game's dependency on an active lobby session for committing
 * the player name. */
void hoi4pn_view_update_handler(void *view)
{
    char current[PROFILE_NAME_MAX + 1];
    unsigned int len;
    void *model;
    void *app;
    int written = 0;

    if (!view || !g_immediate_hooks_ok) return;
    if (!*(void **)((unsigned char *)view + 0xb88)) return;
    if (!*(void **)((unsigned char *)view + 0x5e8)) return;

    ++g_view_update_hits;
    if (g_view_update_hits == 1) write_load_log();

    ensure_profile_loaded();
    len = read_editbox_name(view, current);

    if (!g_edit_baseline_ready) {
        copy_chars(g_last_edit_name, current, len);
        g_last_edit_length = len;
        g_edit_baseline_ready = 1;
        return;
    }
    if (!bytes_equal(current, len, g_last_edit_name, g_last_edit_length)) {
        copy_chars(g_last_edit_name, current, len);
        g_last_edit_length = len;
    }
    if (len == 0) return;
    if (bytes_equal(current, len, g_profile_name, g_profile_length)) return;

    written = write_profile(current, len);
    if (written) {
        copy_chars(g_profile_name, current, len);
        g_profile_length = len;
    }

    model = get_multiplayer_model(view);
    if (model) call_std_string_assign((char *)model + 0x1b0, current, len);
    app = get_app_object();
    if (app) call_assign(app, current, len);

    if (written) {
        ++g_commit_hits;
        if (g_commit_hits <= 3) write_load_log();
    }
}

/* Restore our saved coloured name into a std::string slot when the string
 * currently holds the same name with colour codes removed (the lobby/network
 * path strips 0x11 colour sequences). Returns 1 when the name was replaced. */
static int restore_colored_name_string(void *string_object)
{
    char plain_value[PROFILE_NAME_MAX + 1];
    char plain_profile[PROFILE_NAME_MAX + 1];
    char marker_value[PROFILE_NAME_MAX + 1];
    char marker_profile[PROFILE_NAME_MAX + 1];
    const char *object = (const char *)string_object;
    const char *data;
    SIZE_T length;
    SIZE_T capacity;
    unsigned int value_len;
    unsigned int profile_len;
    unsigned int marker_value_len;
    unsigned int marker_profile_len;

    if (!object || g_profile_length == 0) return 0;
    length = *(const SIZE_T *)(object + 0x10);
    capacity = *(const SIZE_T *)(object + 0x18);
    if (length == 0 || length > PROFILE_NAME_MAX * 2) return 0;
    data = (capacity <= 0xF) ? object : *(const char *const *)object;
    if (bytes_equal(data, (unsigned int)length, g_profile_name, g_profile_length)) return 0;

    profile_len = strip_color_codes(g_profile_name, g_profile_length, plain_profile);
    value_len = strip_color_codes(data, (unsigned int)length, plain_value);
    if (profile_len != 0 && value_len == profile_len &&
        bytes_equal(plain_value, value_len, plain_profile, profile_len)) {
        call_std_string_assign(string_object, g_profile_name, g_profile_length);
        return 1;
    }

    marker_profile_len = strip_color_markers_only(g_profile_name, g_profile_length, marker_profile);
    marker_value_len = strip_color_markers_only(data, (unsigned int)length, marker_value);
    if (marker_profile_len == 0 || marker_value_len != marker_profile_len) return 0;
    if (!bytes_equal(marker_value, marker_value_len, marker_profile, marker_profile_len)) return 0;
    call_std_string_assign(string_object, g_profile_name, g_profile_length);
    return 1;
}

/* Runs before the profile badge update (0x1c4e740). The lobby entry name is
 * copied from network player data, which has lost the 0x11 colour markers, so
 * the in-room badge would draw our coloured name in the default white. If the
 * badge name equals our saved name with colour codes stripped, put the saved
 * coloured name back into badge+0x5e8 before the original update renders it. */
void hoi4pn_badge_update_handler(void *badge, void *source)
{
    (void)source;
    if (!badge) return;
    ensure_profile_loaded();
    ++g_badge_hits;
    if (restore_colored_name_string((char *)badge + 0x5e8)) ++g_badge_patches;
}

/* Runs before the career profile view constructor (0x1f783d0). The main-menu
 * career profile is the only instance constructed from return address
 * 0x1d63ca2; remember its view pointer so the header updater can safely replace
 * its Steam persona name without touching friends' career profiles. */
void hoi4pn_career_view_init_handler(void *view, void *return_address)
{
    if (!view) return;
    ++g_career_init_hits;
    if (return_address == (void *)(g_base + IMAGE_BASE_RVA_CAREER_MAINMENU_RETURN)) {
        g_main_career_view = view;
    }
    if (g_career_init_hits == 1) write_load_log();
}

/* Runs before the career profile header update (0x1f79c70). The local career
 * profile keeps the Steam persona name in std::string view+0x7a40; replace it
 * with our saved multiplayer name so the main-menu career card shows the same
 * name (including colour codes), independent of steam_api64. Other profile
 * views only get the existing colour-restoration fallback. */
void hoi4pn_career_update_handler(void *view)
{
    char *slot;
    const char *data;
    SIZE_T length;
    SIZE_T capacity;

    if (!view) return;
    ++g_career_update_hits;
    if (g_career_update_hits == 1) write_load_log();
    if (!g_career_mode) return; /* hoi4_player_name.ini: career_name=no */
    ensure_profile_loaded();
    if (g_profile_length == 0) return;

    slot = (char *)view + CAREER_NAME_OFFSET;
    if (view != g_main_career_view) {
        if (restore_colored_name_string(slot)) ++g_career_patches;
        return;
    }

    length = *(const SIZE_T *)(slot + 0x10);
    capacity = *(const SIZE_T *)(slot + 0x18);
    if (length <= PROFILE_NAME_MAX * 2) {
        data = (capacity <= 0xF) ? slot : *(const char *const *)slot;
        if (length == g_profile_length &&
            bytes_equal(data, (unsigned int)length, g_profile_name, g_profile_length)) {
            return;
        }
    }
    call_std_string_assign(slot, g_profile_name, g_profile_length);
    ++g_career_patches;
    if (g_career_patches <= 3) write_load_log();
}

/* Runs before CPlayerLobby's player-arrived handler (0x1908320). The incoming
 * player structure has its name std::string at +0x40; restoring our coloured
 * name here also keeps the room chat arrival line and the entry tooltip in
 * colour, not just the badge widget. */
void hoi4pn_player_arrived_handler(void *listener, void *player_data)
{
    (void)listener;
    if (!player_data) return;
    ensure_profile_loaded();
    ++g_player_arrived_hits;
    if (restore_colored_name_string((char *)player_data + 0x40)) {
        ++g_player_arrived_patches;
    }
}

static void write_load_log(void)
{
    static const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
    char text[512];
    unsigned int length = 0;
    HANDLE file;

    append_text(text, &length, sizeof(text), "hoi4_player_name.dll loaded\nhooks dispatch=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_dispatch);
    append_text(text, &length, sizeof(text), " setter=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_setter);
    append_text(text, &length, sizeof(text), " save=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_save);
    append_text(text, &length, sizeof(text), " writer=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_writer);
    append_text(text, &length, sizeof(text), " show=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_view_show);
    append_text(text, &length, sizeof(text), " update=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_view_update);
    append_text(text, &length, sizeof(text), " helper=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_read_helper);
    append_text(text, &length, sizeof(text), " badge=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_badge_update);
    append_text(text, &length, sizeof(text), " arrived=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_player_arrived);
    append_text(text, &length, sizeof(text), " career_view=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_career_view_init);
    append_text(text, &length, sizeof(text), " career=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_hook_career_update);
    append_text(text, &length, sizeof(text), " career_name=");
    append_text(text, &length, sizeof(text), g_career_mode ? "yes" : "no");
    append_text(text, &length, sizeof(text), "\nview_hits show=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_view_show_hits);
    append_text(text, &length, sizeof(text), " update=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_view_update_hits);
    append_text(text, &length, sizeof(text), " commits=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_commit_hits);
    append_text(text, &length, sizeof(text), " badge_hits=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_badge_hits);
    append_text(text, &length, sizeof(text), " badge_patches=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_badge_patches);
    append_text(text, &length, sizeof(text), " arrived_hits=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_player_arrived_hits);
    append_text(text, &length, sizeof(text), " arrived_patches=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_player_arrived_patches);
    append_text(text, &length, sizeof(text), " career_inits=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_career_init_hits);
    append_text(text, &length, sizeof(text), " career_main=");
    append_decimal(text, &length, sizeof(text), (DWORD)(g_main_career_view != 0));
    append_text(text, &length, sizeof(text), " career_hits=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_career_update_hits);
    append_text(text, &length, sizeof(text), " career_patches=");
    append_decimal(text, &length, sizeof(text), (DWORD)g_career_patches);
    if (g_hook_error_stage != 0) {
        append_text(text, &length, sizeof(text), " error_stage=");
        append_decimal(text, &length, sizeof(text), (DWORD)g_hook_error_stage);
        append_text(text, &length, sizeof(text), " error_code=");
        append_decimal(text, &length, sizeof(text), g_hook_error_code);
    }
    append_text(text, &length, sizeof(text), "\n");

    file = CreateFileW(g_log_path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                       0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE) return;
    write_all(file, bom, 3);
    write_all(file, text, (DWORD)length);
    CloseHandle(file);
}

/* ------------------------------------------------------------------------- */
/* Inline hook helpers                                                       */
/* ------------------------------------------------------------------------- */

static int pattern_matches(const unsigned char *address, const unsigned char *pattern, int length)
{
    int i;
    for (i = 0; i < length; ++i) {
        if (address[i] != pattern[i]) return 0;
    }
    return 1;
}

static void *build_trampoline(unsigned char *target, int stolen_length)
{
    unsigned char *trampoline;
    int i;
    unsigned long long return_address;

    trampoline = (unsigned char *)VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE,
                                               PAGE_EXECUTE_READWRITE);
    if (!trampoline) return 0;
    for (i = 0; i < stolen_length; ++i) trampoline[i] = target[i];
    trampoline[stolen_length + 0] = 0xFF;
    trampoline[stolen_length + 1] = 0x25;
    trampoline[stolen_length + 2] = 0x00;
    trampoline[stolen_length + 3] = 0x00;
    trampoline[stolen_length + 4] = 0x00;
    trampoline[stolen_length + 5] = 0x00;
    return_address = (unsigned long long)(SIZE_T)(target + stolen_length);
    for (i = 0; i < 8; ++i) {
        trampoline[stolen_length + 6 + i] = (unsigned char)(return_address >> (i * 8));
    }
    FlushInstructionCache(GetCurrentProcess(), trampoline, (SIZE_T)(stolen_length + 14));
    return trampoline;
}

static int patch_jump(unsigned char *target, void *destination, int overwrite_length)
{
    DWORD old_protect = 0;
    unsigned long long destination_address = (unsigned long long)(SIZE_T)destination;
    int i;

    if (!VirtualProtect(target, (SIZE_T)overwrite_length, PAGE_EXECUTE_READWRITE, &old_protect)) {
        return 0;
    }
    target[0] = 0xFF;
    target[1] = 0x25;
    target[2] = 0x00;
    target[3] = 0x00;
    target[4] = 0x00;
    target[5] = 0x00;
    for (i = 0; i < 8; ++i) {
        target[6 + i] = (unsigned char)(destination_address >> (i * 8));
    }
    for (i = 14; i < overwrite_length; ++i) target[i] = 0x90;
    FlushInstructionCache(GetCurrentProcess(), target, (SIZE_T)overwrite_length);
    VirtualProtect(target, (SIZE_T)overwrite_length, old_protect, &old_protect);
    return 1;
}

/* ------------------------------------------------------------------------- */
/* Naked hook stubs (preserve the original entry stack before trampoline)    */
/* ------------------------------------------------------------------------- */

int hoi4pn_dispatch_handler(void *app, void *reader, DWORD token, void *arg4);
void hoi4pn_save_handler(void *app, void *writer);
int hoi4pn_writer_handler(void *writer, DWORD token, void *string_object, void *arg4);
void hoi4pn_view_show_handler(void *view);
void hoi4pn_view_update_handler(void *view);
void hoi4pn_badge_update_handler(void *badge, void *source);
void hoi4pn_player_arrived_handler(void *listener, void *player_data);
void hoi4pn_career_view_init_handler(void *view, void *return_address);
void hoi4pn_career_update_handler(void *view);

void *hoi4pn_tramp_dispatch;
void *hoi4pn_tramp_save_settings;
void *hoi4pn_tramp_writer;
void *hoi4pn_tramp_view_show;
void *hoi4pn_tramp_view_update;
void *hoi4pn_tramp_badge_update;
void *hoi4pn_tramp_player_arrived;
void *hoi4pn_tramp_career_view_init;
void *hoi4pn_tramp_career_update;

__attribute__((naked, used)) static void hook_dispatch(void)
{
    __asm__ volatile(
        "subq $0x58, %rsp\n\t"
        "movq %rcx, 0x20(%rsp)\n\t"
        "movq %rdx, 0x28(%rsp)\n\t"
        "movq %r8, 0x30(%rsp)\n\t"
        "movq %r9, 0x38(%rsp)\n\t"
        "call hoi4pn_dispatch_handler\n\t"
        "testl %eax, %eax\n\t"
        "jne 1f\n\t"
        "movq 0x20(%rsp), %rcx\n\t"
        "movq 0x28(%rsp), %rdx\n\t"
        "movq 0x30(%rsp), %r8\n\t"
        "movq 0x38(%rsp), %r9\n\t"
        "addq $0x58, %rsp\n\t"
        "movq hoi4pn_tramp_dispatch(%rip), %rax\n\t"
        "jmp *%rax\n\t"
        "1:\n\t"
        "addq $0x58, %rsp\n\t"
        "xorl %eax, %eax\n\t"
        "ret\n\t"
    );
}

__attribute__((naked, used)) static void hook_save_settings(void)
{
    __asm__ volatile(
        "subq $0x58, %rsp\n\t"
        "movq %rcx, 0x20(%rsp)\n\t"
        "movq %rdx, 0x28(%rsp)\n\t"
        "movq %r8, 0x30(%rsp)\n\t"
        "movq %r9, 0x38(%rsp)\n\t"
        "call hoi4pn_save_handler\n\t"
        "movq 0x20(%rsp), %rcx\n\t"
        "movq 0x28(%rsp), %rdx\n\t"
        "movq 0x30(%rsp), %r8\n\t"
        "movq 0x38(%rsp), %r9\n\t"
        "addq $0x58, %rsp\n\t"
        "movq hoi4pn_tramp_save_settings(%rip), %rax\n\t"
        "jmp *%rax\n\t"
    );
}

__attribute__((naked, used)) static void hook_writer(void)
{
    __asm__ volatile(
        "subq $0x58, %rsp\n\t"
        "movq %rcx, 0x20(%rsp)\n\t"
        "movq %rdx, 0x28(%rsp)\n\t"
        "movq %r8, 0x30(%rsp)\n\t"
        "movq %r9, 0x38(%rsp)\n\t"
        "call hoi4pn_writer_handler\n\t"
        "testl %eax, %eax\n\t"
        "jne 1f\n\t"
        "movq 0x20(%rsp), %rcx\n\t"
        "movq 0x28(%rsp), %rdx\n\t"
        "movq 0x30(%rsp), %r8\n\t"
        "movq 0x38(%rsp), %r9\n\t"
        "addq $0x58, %rsp\n\t"
        "movq hoi4pn_tramp_writer(%rip), %rax\n\t"
        "jmp *%rax\n\t"
        "1:\n\t"
        "addq $0x58, %rsp\n\t"
        "xorl %eax, %eax\n\t"
        "ret\n\t"
    );
}

__attribute__((naked, used)) static void hook_view_show(void)
{
    __asm__ volatile(
        "subq $0x58, %rsp\n\t"
        "movq %rcx, 0x20(%rsp)\n\t"
        "movq %rdx, 0x28(%rsp)\n\t"
        "movq %r8, 0x30(%rsp)\n\t"
        "movq %r9, 0x38(%rsp)\n\t"
        "call hoi4pn_view_show_handler\n\t"
        "movq 0x20(%rsp), %rcx\n\t"
        "movq 0x28(%rsp), %rdx\n\t"
        "movq 0x30(%rsp), %r8\n\t"
        "movq 0x38(%rsp), %r9\n\t"
        "addq $0x58, %rsp\n\t"
        "movq hoi4pn_tramp_view_show(%rip), %rax\n\t"
        "jmp *%rax\n\t"
    );
}

__attribute__((naked, used)) static void hook_view_update(void)
{
    __asm__ volatile(
        "subq $0x58, %rsp\n\t"
        "movq %rcx, 0x20(%rsp)\n\t"
        "movq %rdx, 0x28(%rsp)\n\t"
        "movq %r8, 0x30(%rsp)\n\t"
        "movq %r9, 0x38(%rsp)\n\t"
        "call hoi4pn_view_update_handler\n\t"
        "movq 0x20(%rsp), %rcx\n\t"
        "movq 0x28(%rsp), %rdx\n\t"
        "movq 0x30(%rsp), %r8\n\t"
        "movq 0x38(%rsp), %r9\n\t"
        "addq $0x58, %rsp\n\t"
        "movq hoi4pn_tramp_view_update(%rip), %rax\n\t"
        "jmp *%rax\n\t"
    );
}

__attribute__((naked, used)) static void hook_badge_update(void)
{
    __asm__ volatile(
        "subq $0x58, %rsp\n\t"
        "movq %rcx, 0x20(%rsp)\n\t"
        "movq %rdx, 0x28(%rsp)\n\t"
        "movq %r8, 0x30(%rsp)\n\t"
        "movq %r9, 0x38(%rsp)\n\t"
        "call hoi4pn_badge_update_handler\n\t"
        "movq 0x20(%rsp), %rcx\n\t"
        "movq 0x28(%rsp), %rdx\n\t"
        "movq 0x30(%rsp), %r8\n\t"
        "movq 0x38(%rsp), %r9\n\t"
        "addq $0x58, %rsp\n\t"
        "movq hoi4pn_tramp_badge_update(%rip), %rax\n\t"
        "jmp *%rax\n\t"
    );
}

__attribute__((naked, used)) static void hook_player_arrived(void)
{
    __asm__ volatile(
        "subq $0x58, %rsp\n\t"
        "movq %rcx, 0x20(%rsp)\n\t"
        "movq %rdx, 0x28(%rsp)\n\t"
        "movq %r8, 0x30(%rsp)\n\t"
        "movq %r9, 0x38(%rsp)\n\t"
        "call hoi4pn_player_arrived_handler\n\t"
        "movq 0x20(%rsp), %rcx\n\t"
        "movq 0x28(%rsp), %rdx\n\t"
        "movq 0x30(%rsp), %r8\n\t"
        "movq 0x38(%rsp), %r9\n\t"
        "addq $0x58, %rsp\n\t"
        "movq hoi4pn_tramp_player_arrived(%rip), %rax\n\t"
        "jmp *%rax\n\t"
    );
}

__attribute__((naked, used)) static void hook_career_view_init(void)
{
    __asm__ volatile(
        "subq $0x58, %rsp\n\t"
        "movq %rcx, 0x20(%rsp)\n\t"
        "movq %rdx, 0x28(%rsp)\n\t"
        "movq %r8, 0x30(%rsp)\n\t"
        "movq %r9, 0x38(%rsp)\n\t"
        "movq 0x58(%rsp), %rdx\n\t"
        "call hoi4pn_career_view_init_handler\n\t"
        "movq 0x20(%rsp), %rcx\n\t"
        "movq 0x28(%rsp), %rdx\n\t"
        "movq 0x30(%rsp), %r8\n\t"
        "movq 0x38(%rsp), %r9\n\t"
        "addq $0x58, %rsp\n\t"
        "movq hoi4pn_tramp_career_view_init(%rip), %rax\n\t"
        "jmp *%rax\n\t"
    );
}

__attribute__((naked, used)) static void hook_career_update(void)
{
    __asm__ volatile(
        "subq $0x58, %rsp\n\t"
        "movq %rcx, 0x20(%rsp)\n\t"
        "movq %rdx, 0x28(%rsp)\n\t"
        "movq %r8, 0x30(%rsp)\n\t"
        "movq %r9, 0x38(%rsp)\n\t"
        "call hoi4pn_career_update_handler\n\t"
        "movq 0x20(%rsp), %rcx\n\t"
        "movq 0x28(%rsp), %rdx\n\t"
        "movq 0x30(%rsp), %r8\n\t"
        "movq 0x38(%rsp), %r9\n\t"
        "addq $0x58, %rsp\n\t"
        "movq hoi4pn_tramp_career_update(%rip), %rax\n\t"
        "jmp *%rax\n\t"
    );
}

/* Replacement for 0x2132c0: save the UTF-8 name, then assign to app+0x1a0. */
static void *hook_setter(void *app, const void *name_object)
{
    char *destination;
    const char *data;
    SIZE_T length;
    SIZE_T capacity;

    if (!app || !name_object) return 0;
    save_from_std_string(name_object);

    destination = (char *)app + 0x1a0;
    if (destination == (const char *)name_object) return destination;

    length = *(const SIZE_T *)((const char *)name_object + 0x10);
    capacity = *(const SIZE_T *)((const char *)name_object + 0x18);
    data = (capacity <= 0xF) ? (const char *)name_object
                             : *(const char *const *)name_object;
    if (!g_assign_fn) {
        g_assign_fn = (AssignFn)(g_base + IMAGE_BASE_RVA_STD_STRING_ASSIGN);
    }
    g_assign_fn(destination, data, length);
    return destination;
}

int hoi4pn_dispatch_handler(void *app, void *reader, DWORD token, void *arg4)
{
    (void)reader;
    (void)arg4;
    if (!g_initialized) {
        ensure_profile_loaded();
        call_assign(app, g_profile_name, g_profile_length);
    }
    /* Ignore settings.txt lastplayer entirely; our file is the source. */
    return token == TOKEN_LASTPLAYER ? 1 : 0;
}

void hoi4pn_save_handler(void *app, void *writer)
{
    (void)writer;
    if (!g_initialized) {
        ensure_profile_loaded();
        call_assign(app, g_profile_name, g_profile_length);
    }
    if (app) save_from_std_string((char *)app + 0x1a0);
}

int hoi4pn_writer_handler(void *writer, DWORD token, void *string_object, void *arg4)
{
    (void)writer;
    (void)string_object;
    (void)arg4;
    return token == TOKEN_LASTPLAYER ? 1 : 0;
}

/* ------------------------------------------------------------------------- */
/* Hook installation                                                         */
/* ------------------------------------------------------------------------- */

static void install_all_hooks(void)
{
    static const unsigned char pattern_dispatch[16] = {
        0x48, 0x89, 0x5C, 0x24, 0x08, 0x55, 0x56, 0x57,
        0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57
    };
    static const unsigned char pattern_setter[17] = {
        0x48, 0x81, 0xC1, 0xA0, 0x01, 0x00, 0x00, 0x48,
        0x3B, 0xCA, 0x74, 0x13, 0x48, 0x83, 0x7A, 0x18, 0x0F
    };
    static const unsigned char pattern_save[14] = {
        0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74,
        0x24, 0x18, 0x55, 0x57, 0x41, 0x56
    };
    static const unsigned char pattern_writer[15] = {
        0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C,
        0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18
    };
    static const unsigned char pattern_view_show[15] = {
        0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C,
        0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20
    };
    static const unsigned char pattern_view_update[15] = {
        0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74,
        0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20
    };
    static const unsigned char pattern_badge_update[15] = {
        0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C,
        0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20
    };
    static const unsigned char pattern_player_arrived[15] = {
        0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74,
        0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18
    };
    static const unsigned char pattern_career_view_init[22] = {
        0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74,
        0x24, 0x20, 0x55, 0x57, 0x41, 0x56, 0x48, 0x8D,
        0xAC, 0x24, 0x50, 0xFA, 0xFF, 0xFF
    };
    static const unsigned char pattern_career_update[24] = {
        0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74,
        0x24, 0x20, 0x55, 0x57, 0x41, 0x56, 0x48, 0x8B,
        0xEC, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00
    };
    static const unsigned char pattern_read_helper[9] = {
        0x40, 0x53, 0x48, 0x83, 0xEC, 0x60, 0x48, 0x8B, 0xDA
    };
    unsigned char *dispatch;
    unsigned char *setter;
    unsigned char *save_settings;
    unsigned char *writer;
    unsigned char *view_show;
    unsigned char *view_update;
    unsigned char *badge_update;
    unsigned char *player_arrived;
    unsigned char *career_view_init;
    unsigned char *career_update;
    unsigned char *read_helper;

    if (!g_base) {
        g_hook_error_stage = 1;
        g_hook_error_code = GetLastError();
        return;
    }

    dispatch = g_base + IMAGE_BASE_RVA_DISPATCH;
    setter = g_base + IMAGE_BASE_RVA_SETTER;
    save_settings = g_base + IMAGE_BASE_RVA_SAVE_SETTINGS;
    writer = g_base + IMAGE_BASE_RVA_STRING_WRITER;
    view_show = g_base + IMAGE_BASE_RVA_VIEW_SHOW;
    view_update = g_base + IMAGE_BASE_RVA_VIEW_UPDATE;
    badge_update = g_base + IMAGE_BASE_RVA_BADGE_UPDATE;
    player_arrived = g_base + IMAGE_BASE_RVA_PLAYER_ARRIVED;
    career_view_init = g_base + IMAGE_BASE_RVA_CAREER_VIEW_INIT;
    career_update = g_base + IMAGE_BASE_RVA_CAREER_UPDATE;
    read_helper = g_base + IMAGE_BASE_RVA_READ_PLAYERNAME;

    if (pattern_matches(dispatch, pattern_dispatch, 16)) {
        g_tramp_dispatch = build_trampoline(dispatch, 16);
        if (g_tramp_dispatch &&
            patch_jump(dispatch, (void *)hook_dispatch, 16)) {
            hoi4pn_tramp_dispatch = (void *)g_tramp_dispatch;
            g_hook_dispatch = 1;
        } else {
            g_hook_error_stage = 2;
            g_hook_error_code = GetLastError();
        }
    } else {
        g_hook_error_stage = 3;
    }

    if (pattern_matches(setter, pattern_setter, 17)) {
        if (patch_jump(setter, (void *)hook_setter, 17)) {
            g_hook_setter = 1;
        } else {
            g_hook_error_stage = 4;
            g_hook_error_code = GetLastError();
        }
    } else if (g_hook_error_stage == 0) {
        g_hook_error_stage = 5;
    }

    if (pattern_matches(save_settings, pattern_save, 14)) {
        g_tramp_save_settings = build_trampoline(save_settings, 14);
        if (g_tramp_save_settings &&
            patch_jump(save_settings, (void *)hook_save_settings, 14)) {
            hoi4pn_tramp_save_settings = (void *)g_tramp_save_settings;
            g_hook_save = 1;
        } else {
            g_hook_error_stage = 6;
            g_hook_error_code = GetLastError();
        }
    } else if (g_hook_error_stage == 0) {
        g_hook_error_stage = 7;
    }

    if (pattern_matches(writer, pattern_writer, 15)) {
        g_tramp_writer = build_trampoline(writer, 15);
        if (g_tramp_writer &&
            patch_jump(writer, (void *)hook_writer, 15)) {
            hoi4pn_tramp_writer = (void *)g_tramp_writer;
            g_hook_writer = 1;
        } else {
            g_hook_error_stage = 8;
            g_hook_error_code = GetLastError();
        }
    } else if (g_hook_error_stage == 0) {
        g_hook_error_stage = 9;
    }

    if (pattern_matches(read_helper, pattern_read_helper, 9)) {
        g_hook_read_helper = 1;
    } else if (g_hook_error_stage == 0) {
        g_hook_error_stage = 10;
    }

    if (g_hook_read_helper && pattern_matches(view_show, pattern_view_show, 15)) {
        g_tramp_view_show = build_trampoline(view_show, 15);
        if (g_tramp_view_show &&
            patch_jump(view_show, (void *)hook_view_show, 15)) {
            hoi4pn_tramp_view_show = (void *)g_tramp_view_show;
            g_hook_view_show = 1;
        } else {
            g_hook_error_stage = 11;
            g_hook_error_code = GetLastError();
        }
    } else if (g_hook_error_stage == 0) {
        g_hook_error_stage = 12;
    }

    if (g_hook_read_helper && pattern_matches(view_update, pattern_view_update, 15)) {
        g_tramp_view_update = build_trampoline(view_update, 15);
        if (g_tramp_view_update &&
            patch_jump(view_update, (void *)hook_view_update, 15)) {
            hoi4pn_tramp_view_update = (void *)g_tramp_view_update;
            g_hook_view_update = 1;
        } else {
            g_hook_error_stage = 13;
            g_hook_error_code = GetLastError();
        }
    } else if (g_hook_error_stage == 0) {
        g_hook_error_stage = 14;
    }

    if (pattern_matches(badge_update, pattern_badge_update, 15)) {
        g_tramp_badge_update = build_trampoline(badge_update, 15);
        if (g_tramp_badge_update &&
            patch_jump(badge_update, (void *)hook_badge_update, 15)) {
            hoi4pn_tramp_badge_update = (void *)g_tramp_badge_update;
            g_hook_badge_update = 1;
        } else {
            g_hook_error_stage = 15;
            g_hook_error_code = GetLastError();
        }
    } else if (g_hook_error_stage == 0) {
        g_hook_error_stage = 16;
    }

    if (pattern_matches(player_arrived, pattern_player_arrived, 15)) {
        g_tramp_player_arrived = build_trampoline(player_arrived, 15);
        if (g_tramp_player_arrived &&
            patch_jump(player_arrived, (void *)hook_player_arrived, 15)) {
            hoi4pn_tramp_player_arrived = (void *)g_tramp_player_arrived;
            g_hook_player_arrived = 1;
        } else {
            g_hook_error_stage = 17;
            g_hook_error_code = GetLastError();
        }
    } else if (g_hook_error_stage == 0) {
        g_hook_error_stage = 18;
    }

    if (pattern_matches(career_view_init, pattern_career_view_init, 22)) {
        g_tramp_career_view_init = build_trampoline(career_view_init, 22);
        if (g_tramp_career_view_init &&
            patch_jump(career_view_init, (void *)hook_career_view_init, 22)) {
            hoi4pn_tramp_career_view_init = (void *)g_tramp_career_view_init;
            g_hook_career_view_init = 1;
        } else {
            g_hook_error_stage = 19;
            g_hook_error_code = GetLastError();
        }
    } else if (g_hook_error_stage == 0) {
        g_hook_error_stage = 20;
    }

    if (pattern_matches(career_update, pattern_career_update, 24)) {
        g_tramp_career_update = build_trampoline(career_update, 24);
        if (g_tramp_career_update &&
            patch_jump(career_update, (void *)hook_career_update, 24)) {
            hoi4pn_tramp_career_update = (void *)g_tramp_career_update;
            g_hook_career_update = 1;
        } else {
            g_hook_error_stage = 21;
            g_hook_error_code = GetLastError();
        }
    } else if (g_hook_error_stage == 0) {
        g_hook_error_stage = 22;
    }

    g_immediate_hooks_ok = (g_hook_read_helper && g_hook_view_show && g_hook_view_update);
}

/* ------------------------------------------------------------------------- */
/* Status export                                                             */
/* ------------------------------------------------------------------------- */

static int write_status(const char *message, char *output, int capacity, int status)
{
    int i = 0;
    if (!output || capacity <= 0) return 2;
    while (message[i] != 0 && i + 1 < capacity) {
        output[i] = message[i];
        ++i;
    }
    output[i] = 0;
    return status;
}

__declspec(dllexport) int __cdecl Hoi4Plugin_GetStatus(char *output, int capacity)
{
    if (!g_loaded) return write_status("玩家名持久化插件尚未初始化", output, capacity, 2);
    if (!(g_hook_dispatch && g_hook_setter && g_hook_save && g_hook_writer &&
          g_hook_view_show && g_hook_view_update && g_hook_read_helper)) {
        return write_status("玩家名持久化插件已加载，但部分 Hook 安装失败（请查看 plugins\\hoi4_player_name\\hoi4_player_name.log）",
                            output, capacity, 1);
    }
    return write_status("玩家名持久化已启用：改名即时生效并保存在 plugins\\hoi4_player_name\\hoi4_player_name.txt（UTF-8 BOM），默认名 player",
                        output, capacity, 0);
}

BOOL DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        g_module = module;
        g_loaded = 1;
        g_base = (unsigned char *)GetModuleHandleW(0);
        init_paths(module);
        load_career_config();
        install_all_hooks();
        write_load_log();
    }
    return 1;
}

BOOL DllMainCRTStartup(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    return DllMain(module, reason, reserved);
}