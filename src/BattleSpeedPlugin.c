/*
 * BattleSpeedPlugin.c — F5 toggles 2x in Digimon Story: Cyber Sleuth CE (Steam).
 *
 * ABI note: the DSCSModLoader is built with MSVC. This file deliberately avoids
 * C++ objects at the plugin boundary: the vtable, the exported getPlugin and
 * the PluginInfo return slot are laid out by hand to match plugin.h. It builds
 * with MSVC or MinGW-w64 and does not depend on a specific C++ runtime.
 */

#include <windows.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* DSCSModLoader virtual method indices (include/modloader/plugin.h). */
enum
{
    LOADER_ADD_SQUIRREL_1 = 0,
    LOADER_ADD_SQUIRREL_2 = 1,
    LOADER_ADD_COSAVE = 2,
    LOADER_GET_FLAG = 3,
    LOADER_GET_WORK = 4,
    LOADER_GET_SPEEDUP = 5,
    LOADER_SET_SPEEDUP = 6,
    LOADER_GET_FPS = 7,
    LOADER_SET_FPS = 8
};

/* PluginInfo: Version(12) + Version(12) + MSVC std::string(32) = 56 bytes. */
#define PLUGIN_INFO_SIZE 56
#define MSVC_STRING_OFFSET 24
#define MSVC_STRING_SIZE_OFFSET 16
#define MSVC_STRING_CAPACITY_OFFSET 24

enum
{
    MODE_MANUAL = 0,
    MODE_GLOBAL = 1,
    MODE_AUTO = 2
};

#define DEFAULT_FACTOR 2.0f
#define DEFAULT_VK 0x74 /* VK_F5 */
#define DEFAULT_POLL_MS 25
#define MAX_CHAIN 16
#define MAX_EXPECTED 8

typedef struct
{
    int mode;
    float factor;
    int toggle_vk;
    int poll_ms;
    uint64_t state_rva;
    uint64_t state_chain[MAX_CHAIN];
    unsigned char state_expected[MAX_EXPECTED];
    int state_width;
    int chain_count;
    int expected_count;
} Config;

typedef struct
{
    void** vtable;
    void* loader;
} PluginInstance;

static Config config;
static volatile LONG running = 0;
static volatile LONG manual_override = 0;
static PluginInstance* plugin_instance = NULL;
static HANDLE worker_done = NULL;

static void* plugin_vtable[3];

static char* trim(char* text)
{
    char* end;
    while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') ++text;
    end = text + strlen(text);
    while (end > text && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n')) --end;
    *end = '\0';
    return text;
}

static int parse_hex(const char* text, uint64_t* value)
{
    char buffer[64];
    uint64_t result = 0;
    const char* cursor;
    int digits = 0;
    size_t length = strlen(text);

    /* trim() grava o NUL final; nunca modify o buffer do chamador. */
    if (length >= sizeof(buffer)) return 0;
    memcpy(buffer, text, length + 1);
    cursor = trim(buffer);

    if (cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X')) cursor += 2;
    for (; *cursor; ++cursor)
    {
        int nibble;
        if (*cursor >= '0' && *cursor <= '9') nibble = *cursor - '0';
        else if (*cursor >= 'a' && *cursor <= 'f') nibble = *cursor - 'a' + 10;
        else if (*cursor >= 'A' && *cursor <= 'F') nibble = *cursor - 'A' + 10;
        else return 0;
        result = (result << 4) | (uint64_t)nibble;
        ++digits;
    }
    if (digits == 0) return 0;
    *value = result;
    return 1;
}

static int hex_nibble(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int parse_byte_pair(const char* text, unsigned char* output)
{
    int high = hex_nibble(text[0]);
    int low = hex_nibble(text[1]);
    if (high < 0 || low < 0) return 0;
    *output = (unsigned char)((high << 4) | low);
    return 1;
}

static int parse_bytes(const char* text, unsigned char* output, int max)
{
    char compact[64];
    int count = 0;
    int i = 0;

    for (; *text && count < (int)sizeof(compact) - 1; ++text)
        if (*text != ' ' && *text != '\t' && *text != ',' && *text != ';') compact[count++] = *text;
    compact[count] = '\0'; /* sem isto, parse_hex lê lixo da stack */
    if (count % 2 != 0) return 0;

    for (i = 0; i + 1 < count; i += 2)
    {
        if (!parse_byte_pair(compact + i, &output[i / 2])) return 0;
        if (i / 2 + 1 >= max)
        {
            i += 2; /* break pula o incremento do for */
            break;
        }
    }
    /* i já é o índice do próximo par não processado => i/2 bytes lidos. */
    return i / 2;
}

static void parse_chain(const char* text, Config* target)
{
    const char* cursor = text;
    while (*cursor && target->chain_count < MAX_CHAIN)
    {
        const char* comma = strchr(cursor, ',');
        uint64_t value = 0;
        char token[32];
        size_t length = comma ? (size_t)(comma - cursor) : strlen(cursor);
        if (length >= sizeof(token)) length = sizeof(token) - 1;
        memcpy(token, cursor, length);
        token[length] = '\0';
        if (parse_hex(token, &value)) target->state_chain[target->chain_count++] = value;
        if (!comma) break;
        cursor = comma + 1;
    }
}

static void load_config(void)
{
    FILE* file = fopen("resources/battle_speed.ini", "r");
    char line[512];

    memset(&config, 0, sizeof(config));
    config.mode = MODE_MANUAL;
    config.factor = DEFAULT_FACTOR;
    config.toggle_vk = DEFAULT_VK;
    config.poll_ms = DEFAULT_POLL_MS;
    config.state_width = 1;

    if (!file) return;
    while (fgets(line, sizeof(line), file))
    {
        char* key;
        char* value;
        char* equals = strchr(line, '=');
        uint64_t number = 0;
        if (!equals) continue;
        *equals = '\0';
        key = trim(line);
        value = trim(equals + 1);
        if (key[0] == ';' || key[0] == '#' || key[0] == '\0') continue;

        if (strcmp(key, "mode") == 0)
        {
            if (strcmp(value, "global") == 0) config.mode = MODE_GLOBAL;
            else if (strcmp(value, "auto") == 0) config.mode = MODE_AUTO;
            else config.mode = MODE_MANUAL;
        }
        else if (strcmp(key, "factor") == 0)
        {
            float factor = strtof(value, NULL);
            if (factor >= 0.1f && factor <= 20.0f) config.factor = factor;
        }
        else if (strcmp(key, "toggle_vk") == 0 && parse_hex(value, &number)) config.toggle_vk = (int)number;
        else if (strcmp(key, "poll_ms") == 0 && parse_hex(value, &number) && number >= 5 && number <= 500) config.poll_ms = (int)number;
        else if (strcmp(key, "state_rva") == 0 && parse_hex(value, &number)) config.state_rva = number;
        else if (strcmp(key, "state_width") == 0 && parse_hex(value, &number)) config.state_width = (int)(number > 0 && number <= 8 ? number : 1);
        else if (strcmp(key, "state_expected") == 0) config.expected_count = parse_bytes(value, config.state_expected, MAX_EXPECTED);
        else if (strcmp(key, "state_chain") == 0) parse_chain(value, &config);
    }
    fclose(file);
}

static void log_message(const char* message)
{
    FILE* file = fopen("resources/battle_speed.log", "a");
    if (file)
    {
        fprintf(file, "%s\n", message);
        fclose(file);
    }
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
}

static int is_readable(const void* address, size_t length)
{
    MEMORY_BASIC_INFORMATION info;
    uintptr_t start;
    uintptr_t query = (uintptr_t)address;
    DWORD protect;

    memset(&info, 0, sizeof(info));
    if (VirtualQuery(address, &info, sizeof(info)) != sizeof(info)) return 0;
    if (info.State != MEM_COMMIT) return 0;
    protect = info.Protect;
    if (!(protect == PAGE_READONLY || protect == PAGE_READWRITE || protect == PAGE_WRITECOPY ||
          protect == PAGE_EXECUTE_READ || protect == PAGE_EXECUTE_READWRITE || protect == PAGE_EXECUTE_WRITECOPY))
        return 0;
    start = (uintptr_t)info.BaseAddress;
    if (query < start || query > start + info.RegionSize) return 0;
    return length <= (size_t)(start + info.RegionSize - query);
}

static int battle_active(void)
{
    uintptr_t base = (uintptr_t)GetModuleHandleW(NULL);
    uintptr_t address;
    int width;
    int i;

    if (!base || config.expected_count <= 0) return 0;
    address = base;
    if (config.chain_count > 0)
    {
        address += (uintptr_t)config.state_chain[0];
        for (i = 1; i < config.chain_count; ++i)
        {
            if (!is_readable((void*)address, sizeof(uintptr_t))) return 0;
            address = *(uintptr_t*)address + (uintptr_t)config.state_chain[i];
        }
    }
    else
    {
        address += (uintptr_t)config.state_rva;
    }

    width = config.state_width;
    if (width > config.expected_count) width = config.expected_count;
    if (!is_readable((void*)address, (size_t)width)) return 0;
    return memcmp((void*)address, config.state_expected, (size_t)width) == 0;
}

static void set_speedup(float value)
{
    void** vtable;
    void (__cdecl *call)(void*, float);

    if (!plugin_instance || !plugin_instance->loader) return;
    vtable = *(void***)plugin_instance->loader;
    if (!is_readable(vtable, (LOADER_SET_SPEEDUP + 1) * sizeof(void*))) return;
    call = (void (__cdecl *)(void*, float))vtable[LOADER_SET_SPEEDUP];
    if (call) call(plugin_instance->loader, value);
}

static DWORD WINAPI worker(void* unused)
{
    float applied = 1.0f;
    int previous_key = 0;
    int previous_battle = 0;

    (void)unused;
    while (InterlockedCompareExchange(&running, 0, 0))
    {
        int key_down = (GetAsyncKeyState(config.toggle_vk) & 1) != 0;
        int target = 0;

        if (key_down && !previous_key)
        {
            int next = !InterlockedCompareExchange(&manual_override, 0, 0);
            InterlockedExchange(&manual_override, next);
            log_message(next ? "hotkey: 2x on" : "hotkey: 2x off");
        }
        previous_key = key_down;

        switch (config.mode)
        {
        case MODE_GLOBAL:
            target = 1;
            break;
        case MODE_AUTO:
        {
            int in_battle = battle_active();
            if (in_battle != previous_battle)
            {
                log_message(in_battle ? "battle entered" : "battle left");
                previous_battle = in_battle;
            }
            target = in_battle || InterlockedCompareExchange(&manual_override, 0, 0);
            break;
        }
        default:
            target = InterlockedCompareExchange(&manual_override, 0, 0);
            break;
        }

        if (target)
        {
            if (applied != config.factor)
            {
                char message[64];
                set_speedup(config.factor);
                applied = config.factor;
                snprintf(message, sizeof(message), "speedup=%.1f", applied);
                log_message(message);
            }
        }
        else if (applied != 1.0f)
        {
            set_speedup(1.0f);
            applied = 1.0f;
            log_message("speedup=1.0");
        }
        Sleep((DWORD)config.poll_ms);
    }
    if (worker_done) SetEvent(worker_done);
    return 0;
}

static void __cdecl on_enable(PluginInstance* self)
{
    (void)self;
    load_config();
    InterlockedExchange(&manual_override, 0);

    /* Um único worker por plugin: on_enable pode ser chamado mais de uma vez. */
    if (InterlockedCompareExchange(&running, 1, 0) != 0) return;

    if (!worker_done) worker_done = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (worker_done) ResetEvent(worker_done);
    if (!QueueUserWorkItem(worker, NULL, WT_EXECUTELONGFUNCTION))
    {
        InterlockedExchange(&running, 0);
        if (worker_done) SetEvent(worker_done);
        log_message("failed to start worker");
        return;
    }
    log_message("enabled: F5 toggles 2x");
}

static void __cdecl on_disable(PluginInstance* self)
{
    (void)self;
    InterlockedExchange(&running, 0);
    InterlockedExchange(&manual_override, 0);

    /* Espera o worker sair antes de forçar 1.0, senão ele pode reaplicar o
     * speedup depois do disable (race observável no log). */
    if (worker_done) WaitForSingleObject(worker_done, 1000);
    set_speedup(1.0f);
    log_message("disabled");
}

/* MSVC std::string layout (x64): 16-byte inline buffer, size at +16,
 * capacity at +24. _Myres <= 15 means small-string mode (no heap pointer).
 * The name is short so it always stays inline. */
static void write_msvc_string(unsigned char* info, const char* text)
{
    unsigned char* string = info + MSVC_STRING_OFFSET;
    size_t length = strlen(text);
    size_t capacity = 15; /* _Small_string_capacity for char on MSVC x64 */

    memset(string, 0, 32);
    memcpy(string, text, length);
    memcpy(string + MSVC_STRING_SIZE_OFFSET, &length, sizeof(length));
    memcpy(string + MSVC_STRING_CAPACITY_OFFSET, &capacity, sizeof(capacity));
}

/* MSVC calls a member function returning a large struct by value with
 * RCX = this, RDX = hidden sret buffer. Mirror that order in C. */
static void* __cdecl get_info_raw(PluginInstance* self, unsigned char* out)
{
    uint32_t zero = 0;
    uint32_t one = 1;

    (void)self;
    memset(out, 0, PLUGIN_INFO_SIZE);
    memcpy(out + 0, &zero, sizeof(zero));
    memcpy(out + 12, &one, sizeof(one));
    write_msvc_string(out, "Battle2x");
    return out;
}

__declspec(dllexport) void* __cdecl getPlugin(void* loader)
{
    if (!plugin_instance)
    {
        plugin_vtable[0] = (void*)on_enable;
        plugin_vtable[1] = (void*)on_disable;
        plugin_vtable[2] = (void*)get_info_raw;
        plugin_instance = (PluginInstance*)calloc(1, sizeof(PluginInstance));
        if (!plugin_instance) return NULL;
        plugin_instance->vtable = plugin_vtable;
    }
    plugin_instance->loader = loader;
    return plugin_instance;
}
