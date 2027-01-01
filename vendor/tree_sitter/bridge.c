#include <tree_sitter/api.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef const TSLanguage *(*BedTsLangFn)(void);

static const TSLanguage *bed_ts_try_dir(const char *dir, const char *lib, const char *sym) {
    if (dir == NULL || dir[0] == '\0') return NULL;
    const char *patterns[3] = { "libtree-sitter-%s.so", "tree-sitter-%s.so", "%s.so" };
    for (int pi = 0; pi < 3; pi++) {
        char path[4096];
        int n = snprintf(path, sizeof(path), "%s/", dir);
        if (n <= 0 || (size_t)n >= sizeof(path)) continue;
        size_t used = (size_t)n;
        int m = snprintf(path + used, sizeof(path) - used, patterns[pi], lib);
        if (m <= 0 || used + (size_t)m >= sizeof(path)) continue;
        void *handle = dlopen(path, RTLD_LAZY | RTLD_LOCAL);
        if (handle == NULL) continue;
        void *fn = dlsym(handle, sym);
        if (fn == NULL) continue;
        BedTsLangFn get_lang = (BedTsLangFn)fn;
        const TSLanguage *lang = get_lang();
        if (lang != NULL) return lang;
    }
    return NULL;
}

static const TSLanguage *bed_ts_try_env_list(const char *value, const char *lib, const char *sym) {
    if (value == NULL || value[0] == '\0') return NULL;
    const char *p = value;
    while (*p != '\0') {
        const char *q = p;
        while (*q != '\0' && *q != ':') q++;
        if (q > p) {
            size_t len = (size_t)(q - p);
            if (len < 2048) {
                char dir[2048];
                memcpy(dir, p, len);
                dir[len] = '\0';
                const TSLanguage *lang = bed_ts_try_dir(dir, lib, sym);
                if (lang != NULL) return lang;
            }
        }
        p = (*q == ':') ? q + 1 : q;
    }
    return NULL;
}

uint64_t bed_ts_language_load(
    const uint8_t *lib, size_t lib_len, const uint8_t *sym, size_t sym_len
) {
    if (lib == NULL || sym == NULL || lib_len == 0 || sym_len == 0) return 0;
    char *l = (char *)malloc(lib_len + 1);
    char *s = (char *)malloc(sym_len + 1);
    if (l == NULL || s == NULL) { free(l); free(s); return 0; }
    memcpy(l, lib, lib_len); l[lib_len] = '\0';
    memcpy(s, sym, sym_len); s[sym_len] = '\0';

    typedef struct {
        char lib[64];
        char sym[128];
        const TSLanguage *lang;
    } BedTsCacheEntry;
    static BedTsCacheEntry cache[64];
    static int cache_len = 0;
    if (lib_len < sizeof(cache[0].lib) && sym_len < sizeof(cache[0].sym)) {
        for (int i = 0; i < cache_len; i++) {
            if (strcmp(cache[i].lib, l) == 0 && strcmp(cache[i].sym, s) == 0) {
                const TSLanguage *cached = cache[i].lang;
                free(l); free(s);
                return (uint64_t)(uintptr_t)cached;
            }
        }
    }

    const TSLanguage *lang = bed_ts_try_env_list(getenv("BED_GRAMMAR_PATH"), l, s);
    if (lang == NULL) lang = bed_ts_try_dir(getenv("BED_GRAMMAR_DIR"), l, s);

    const char *xdg_data = getenv("XDG_DATA_HOME");
    const char *home = getenv("HOME");
    char dirbuf[4096];
    if (lang == NULL && xdg_data != NULL && xdg_data[0] != '\0') {
        snprintf(dirbuf, sizeof(dirbuf), "%s/bed/grammars", xdg_data);
        lang = bed_ts_try_dir(dirbuf, l, s);
        if (lang == NULL) {
            snprintf(dirbuf, sizeof(dirbuf), "%s/lapce-nightly/grammars", xdg_data);
            lang = bed_ts_try_dir(dirbuf, l, s);
        }
    }
    if (lang == NULL && home != NULL && home[0] != '\0') {
        snprintf(dirbuf, sizeof(dirbuf), "%s/.local/share/bed/grammars", home);
        lang = bed_ts_try_dir(dirbuf, l, s);
        if (lang == NULL) {
            snprintf(dirbuf, sizeof(dirbuf), "%s/.config/bed/grammars", home);
            lang = bed_ts_try_dir(dirbuf, l, s);
        }
        if (lang == NULL) {
            snprintf(dirbuf, sizeof(dirbuf), "%s/.local/share/lapce-nightly/grammars", home);
            lang = bed_ts_try_dir(dirbuf, l, s);
        }
        if (lang == NULL) {
            snprintf(dirbuf, sizeof(dirbuf), "%s/.local/share/tree-sitter/grammars", home);
            lang = bed_ts_try_dir(dirbuf, l, s);
        }
        if (lang == NULL) {
            snprintf(dirbuf, sizeof(dirbuf), "%s/.local/share/zed/languages", home);
            lang = bed_ts_try_dir(dirbuf, l, s);
        }
    }
    if (lang == NULL) {
        static const char *const sys_dirs[] = {
            "/usr/lib", "/usr/local/lib", "/usr/lib/x86_64-linux-gnu", "/usr/lib64", "/lib"
        };
        for (size_t i = 0; i < sizeof(sys_dirs) / sizeof(sys_dirs[0]) && lang == NULL; i++) {
            lang = bed_ts_try_dir(sys_dirs[i], l, s);
        }
    }
    if (lang != NULL && lib_len < sizeof(cache[0].lib) && sym_len < sizeof(cache[0].sym)
        && cache_len < (int)(sizeof(cache) / sizeof(cache[0])))
    {
        memcpy(cache[cache_len].lib, l, lib_len + 1);
        memcpy(cache[cache_len].sym, s, sym_len + 1);
        cache[cache_len].lang = lang;
        cache_len++;
    }
    free(l); free(s);
    return (uint64_t)(uintptr_t)lang;
}

uint32_t bed_ts_language_abi(uint64_t lang) {
    if (lang == 0) return 0;
    return ts_language_abi_version((const TSLanguage *)(uintptr_t)lang);
}

uint64_t bed_ts_parser_new(void) {
    return (uint64_t)(uintptr_t)ts_parser_new();
}

void bed_ts_parser_delete(uint64_t parser) {
    if (parser != 0) ts_parser_delete((TSParser *)(uintptr_t)parser);
}

bool bed_ts_parser_set_language(uint64_t parser, uint64_t lang) {
    if (parser == 0 || lang == 0) return false;
    return ts_parser_set_language(
        (TSParser *)(uintptr_t)parser, (const TSLanguage *)(uintptr_t)lang
    );
}

uint64_t bed_ts_parse_string(
    uint64_t parser, uint64_t old_tree, const uint8_t *src, size_t len
) {
    if (parser == 0 || (src == NULL && len > 0) || len > 0xFFFFFFFFu) return 0;
    TSTree *tree = ts_parser_parse_string(
        (TSParser *)(uintptr_t)parser,
        old_tree == 0 ? NULL : (TSTree *)(uintptr_t)old_tree,
        (const char *)src,
        (uint32_t)len
    );
    return (uint64_t)(uintptr_t)tree;
}

void bed_ts_tree_delete(uint64_t tree) {
    if (tree != 0) ts_tree_delete((TSTree *)(uintptr_t)tree);
}

void bed_ts_tree_edit(uint64_t tree, const TSInputEdit *edit) {
    if (tree != 0 && edit != NULL) ts_tree_edit((TSTree *)(uintptr_t)tree, edit);
}

void bed_ts_tree_root_node(uint64_t tree, TSNode *out) {
    if (out == NULL) return;
    if (tree == 0) {
        memset(out, 0, sizeof(*out));
        return;
    }
    *out = ts_tree_root_node((const TSTree *)(uintptr_t)tree);
}

void bed_ts_node_child(const TSNode *node, uint32_t index, TSNode *out) {
    if (out == NULL) return;
    if (node == NULL) { memset(out, 0, sizeof(*out)); return; }
    *out = ts_node_child(*node, index);
}

void bed_ts_node_named_child(const TSNode *node, uint32_t index, TSNode *out) {
    if (out == NULL) return;
    if (node == NULL) { memset(out, 0, sizeof(*out)); return; }
    *out = ts_node_named_child(*node, index);
}

uint32_t bed_ts_node_child_count(const TSNode *node) {
    if (node == NULL) return 0;
    return ts_node_child_count(*node);
}

uint32_t bed_ts_node_named_child_count(const TSNode *node) {
    if (node == NULL) return 0;
    return ts_node_named_child_count(*node);
}

void bed_ts_node_parent(const TSNode *node, TSNode *out) {
    if (out == NULL) return;
    if (node == NULL) { memset(out, 0, sizeof(*out)); return; }
    *out = ts_node_parent(*node);
}

void bed_ts_node_next_sibling(const TSNode *node, TSNode *out) {
    if (out == NULL) return;
    if (node == NULL) { memset(out, 0, sizeof(*out)); return; }
    *out = ts_node_next_sibling(*node);
}

void bed_ts_node_prev_sibling(const TSNode *node, TSNode *out) {
    if (out == NULL) return;
    if (node == NULL) { memset(out, 0, sizeof(*out)); return; }
    *out = ts_node_prev_sibling(*node);
}

void bed_ts_node_next_named_sibling(const TSNode *node, TSNode *out) {
    if (out == NULL) return;
    if (node == NULL) { memset(out, 0, sizeof(*out)); return; }
    *out = ts_node_next_named_sibling(*node);
}

void bed_ts_node_prev_named_sibling(const TSNode *node, TSNode *out) {
    if (out == NULL) return;
    if (node == NULL) { memset(out, 0, sizeof(*out)); return; }
    *out = ts_node_prev_named_sibling(*node);
}

void bed_ts_node_child_by_field_name(
    const TSNode *node, const uint8_t *name, size_t len, TSNode *out
) {
    if (out == NULL) return;
    if (node == NULL || name == NULL || len > 0xFFFFFFFFu) {
        memset(out, 0, sizeof(*out));
        return;
    }
    *out = ts_node_child_by_field_name(*node, (const char *)name, (uint32_t)len);
}

void bed_ts_node_descendant_for_byte_range(
    const TSNode *node, uint32_t start, uint32_t end, TSNode *out
) {
    if (out == NULL) return;
    if (node == NULL) { memset(out, 0, sizeof(*out)); return; }
    *out = ts_node_descendant_for_byte_range(*node, start, end);
}

void bed_ts_node_named_descendant_for_byte_range(
    const TSNode *node, uint32_t start, uint32_t end, TSNode *out
) {
    if (out == NULL) return;
    if (node == NULL) { memset(out, 0, sizeof(*out)); return; }
    *out = ts_node_named_descendant_for_byte_range(*node, start, end);
}

uint32_t bed_ts_node_start_byte(const TSNode *node) {
    if (node == NULL) return 0;
    return ts_node_start_byte(*node);
}

uint32_t bed_ts_node_end_byte(const TSNode *node) {
    if (node == NULL) return 0;
    return ts_node_end_byte(*node);
}

bool bed_ts_node_is_null(const TSNode *node) {
    if (node == NULL) return true;
    return ts_node_is_null(*node);
}

bool bed_ts_node_is_named(const TSNode *node) {
    if (node == NULL) return false;
    return ts_node_is_named(*node);
}

bool bed_ts_node_is_extra(const TSNode *node) {
    if (node == NULL) return false;
    return ts_node_is_extra(*node);
}

bool bed_ts_node_is_error(const TSNode *node) {
    if (node == NULL) return false;
    return ts_node_is_error(*node);
}

bool bed_ts_node_is_missing(const TSNode *node) {
    if (node == NULL) return false;
    return ts_node_is_missing(*node);
}

bool bed_ts_node_has_error(const TSNode *node) {
    if (node == NULL) return false;
    return ts_node_has_error(*node);
}

uint16_t bed_ts_node_symbol(const TSNode *node) {
    if (node == NULL) return 0;
    return ts_node_symbol(*node);
}

uint16_t bed_ts_node_grammar_symbol(const TSNode *node) {
    if (node == NULL) return 0;
    return ts_node_grammar_symbol(*node);
}

uint32_t bed_ts_node_type_into(const TSNode *node, uint8_t *out, size_t cap) {
    if (node == NULL || out == NULL) return 0;
    const char *s = ts_node_type(*node);
    if (s == NULL) return 0;
    size_t n = strlen(s);
    size_t m = n < cap ? n : cap;
    if (m > 0) memcpy(out, s, m);
    return (uint32_t)n;
}

uint32_t bed_ts_node_field_name_into(
    const TSNode *node, uint32_t index, uint8_t *out, size_t cap
) {
    if (node == NULL || out == NULL) return 0;
    const char *s = ts_node_field_name_for_child(*node, index);
    if (s == NULL) return 0;
    size_t n = strlen(s);
    size_t m = n < cap ? n : cap;
    if (m > 0) memcpy(out, s, m);
    return (uint32_t)n;
}

int32_t bed_ts_language_symbol_for_name(
    uint64_t lang, const uint8_t *name, size_t len, bool is_named
) {
    if (lang == 0 || name == NULL || len > 0xFFFFFFFFu) return -1;
    TSSymbol sym = ts_language_symbol_for_name(
        (const TSLanguage *)(uintptr_t)lang, (const char *)name, (uint32_t)len, is_named
    );
    if (sym == 0) return -1;
    return (int32_t)sym;
}

uint32_t bed_ts_language_symbol_count(uint64_t lang) {
    if (lang == 0) return 0;
    return ts_language_symbol_count((const TSLanguage *)(uintptr_t)lang);
}
