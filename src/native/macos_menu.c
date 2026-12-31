// src/native/macos_menu.c
// Native macOS system menu bar (NSApp.mainMenu), Finder file-drop,
// OS font catalog, and cross-platform OS memory/CPU telemetry bridge for BloodPad.
// Uses dynamic Objective-C runtime lookup on macOS, and compiles cleanly to
// lightweight platform implementations / stubs on Linux and Windows.

#include <stdint.h>
#include <stddef.h>

#ifdef __APPLE__
#include <stdatomic.h>
#include <dlfcn.h>
#include <objc/runtime.h>
#include <objc/message.h>

// Embedded Info.plist metadata for unbundled macOS launches (e.g. `blood run --release`
// or `./bloodpad`). Without `CFBundleName`, macOS uses the raw executable filename as
// the bold Application menu title; `blood run` executes a ~104-character hashed cache
// binary, which overflows the left side of notched MacBook menu bars and pushes
// `File | Edit | Selection | Search | View | Language | Window` past the notch.
// Packaged `BloodPad.app` bundles read `Contents/Info.plist` first.
static const char bp_embedded_info_plist[] __attribute__((used, section("__TEXT,__info_plist"))) =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
    "<plist version=\"1.0\">\n"
    "<dict>\n"
    "\t<key>CFBundleName</key>\n"
    "\t<string>BloodPad</string>\n"
    "\t<key>CFBundleDisplayName</key>\n"
    "\t<string>BloodPad</string>\n"
    "\t<key>NSHighResolutionCapable</key>\n"
    "\t<true/>\n"
    "</dict>\n"
    "</plist>\n";

#define BP_CMD_RING_CAP 64u
#define BP_CMD_RING_MASK (BP_CMD_RING_CAP - 1u)
#define BP_MAX_MENU_TAG 560u
#define BP_LANG_TAG_BASE 200u
#define BP_LANG_TAG_MAX 455u
#define BP_RECENT_TAG_BASE 500u
#define BP_RECENT_TAG_MAX 511u
#define BP_RECENT_CLEAR_TAG 519u
#define BP_DROP_RING_CAP 32u
#define BP_DROP_RING_MASK (BP_DROP_RING_CAP - 1u)
#define BP_DROP_PATH_MAX 4096u

// NSEventModifierFlags
#define BP_MOD_SHIFT   (1UL << 17)
#define BP_MOD_CONTROL (1UL << 18)
#define BP_MOD_OPTION  (1UL << 19)
#define BP_MOD_COMMAND (1UL << 20)

static _Atomic uint32_t g_cmd_ring[BP_CMD_RING_CAP];
static _Atomic uint32_t g_cmd_head = 0u;
static _Atomic uint32_t g_cmd_tail = 0u;
static char g_drop_ring[BP_DROP_RING_CAP][BP_DROP_PATH_MAX];
static _Atomic uint32_t g_drop_head = 0u;
static _Atomic uint32_t g_drop_tail = 0u;
static uint64_t g_host_handle = 0u;
static id g_target = NULL;
static id g_lang_menu = NULL;
static id g_recent_menu = NULL;
static id g_items[BP_MAX_MENU_TAG];
static int g_installed = 0;

typedef uint64_t (*PostEventFn)(uint64_t host, uint64_t kind, uint64_t mods, int64_t a, int64_t b);
static PostEventFn g_post_event = NULL;

static id bp_msg0(id obj, const char *sel_name) {
    return ((id (*)(id, SEL))objc_msgSend)(obj, sel_registerName(sel_name));
}

static id bp_msg1_id(id obj, const char *sel_name, id a) {
    return ((id (*)(id, SEL, id))objc_msgSend)(obj, sel_registerName(sel_name), a);
}

static id bp_msg1_cstr(id obj, const char *sel_name, const char *s) {
    return ((id (*)(id, SEL, const char *))objc_msgSend)(obj, sel_registerName(sel_name), s);
}

static void bp_msg1_long(id obj, const char *sel_name, long v) {
    ((void (*)(id, SEL, long))objc_msgSend)(obj, sel_registerName(sel_name), v);
}

static void bp_msg1_ulong(id obj, const char *sel_name, unsigned long v) {
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(obj, sel_registerName(sel_name), v);
}

static id bp_nsstr(const char *utf8) {
    Class cls = objc_getClass("NSString");
    if (!cls) return NULL;
    return bp_msg1_cstr((id)cls, "stringWithUTF8String:", utf8 ? utf8 : "");
}

static void bp_push_cmd(uint32_t cmd_id) {
    uint32_t tail = atomic_load_explicit(&g_cmd_tail, memory_order_relaxed);
    uint32_t next = (tail + 1u) & BP_CMD_RING_MASK;
    uint32_t head = atomic_load_explicit(&g_cmd_head, memory_order_acquire);
    if (next != head) {
        atomic_store_explicit(&g_cmd_ring[tail], cmd_id, memory_order_relaxed);
        atomic_store_explicit(&g_cmd_tail, next, memory_order_release);
    }
    if (g_post_event && g_host_handle != 0u) {
        // Post a harmless wake event so `Window.poll_window` returns immediately.
        g_post_event(g_host_handle, 0xFFFFu, 0u, (int64_t)cmd_id, 0);
    }
}

static void bp_push_drop_path(const char *path) {
    if (!path || path[0] == '\0') return;
    uint32_t tail = atomic_load_explicit(&g_drop_tail, memory_order_relaxed);
    uint32_t next = (tail + 1u) & BP_DROP_RING_MASK;
    uint32_t head = atomic_load_explicit(&g_drop_head, memory_order_acquire);
    if (next != head) {
        size_t i = 0u;
        while (i + 1u < BP_DROP_PATH_MAX && path[i] != '\0') {
            g_drop_ring[tail][i] = path[i];
            i++;
        }
        g_drop_ring[tail][i] = '\0';
        atomic_store_explicit(&g_drop_tail, next, memory_order_release);
    }
    if (g_post_event && g_host_handle != 0u) {
        g_post_event(g_host_handle, 0xFFFEu, 0u, 0, 0);
    }
}

static unsigned long bp_dragging_entered(id self, SEL _cmd, id sender) {
    (void)self;
    (void)_cmd;
    (void)sender;
    return 1UL; // NSDragOperationCopy
}

static unsigned long bp_dragging_updated(id self, SEL _cmd, id sender) {
    (void)self;
    (void)_cmd;
    (void)sender;
    return 1UL; // NSDragOperationCopy
}

static signed char bp_prepare_for_drag_operation(id self, SEL _cmd, id sender) {
    (void)self;
    (void)_cmd;
    (void)sender;
    return (signed char)1;
}

static signed char bp_perform_drag_operation(id self, SEL _cmd, id sender) {
    (void)self;
    (void)_cmd;
    if (!sender) return (signed char)0;
    id pb = bp_msg0(sender, "draggingPasteboard");
    if (!pb) return (signed char)0;
    id items = bp_msg0(pb, "pasteboardItems");
    if (!items) return (signed char)0;

    unsigned long count = ((unsigned long (*)(id, SEL))objc_msgSend)(items, sel_registerName("count"));
    SEL sel_obj_at = sel_registerName("objectAtIndex:");
    SEL sel_utf8 = sel_registerName("UTF8String");
    id file_url_type = bp_nsstr("public.file-url");
    Class url_cls = objc_getClass("NSURL");
    int any_pushed = 0;

    for (unsigned long i = 0; i < count; i++) {
        id item = ((id (*)(id, SEL, unsigned long))objc_msgSend)(items, sel_obj_at, i);
        if (!item) continue;
        id url_str = bp_msg1_id(item, "stringForType:", file_url_type);
        if (!url_str || !url_cls) continue;
        id url = bp_msg1_id((id)url_cls, "URLWithString:", url_str);
        if (!url) continue;
        id fp_url = bp_msg0(url, "filePathURL");
        if (!fp_url) fp_url = url;
        id path_ns = bp_msg0(fp_url, "path");
        if (!path_ns) continue;
        const char *cpath = ((const char *(*)(id, SEL))objc_msgSend)(path_ns, sel_utf8);
        if (cpath && cpath[0] != '\0') {
            bp_push_drop_path(cpath);
            any_pushed = 1;
        }
    }
    return any_pushed ? (signed char)1 : (signed char)0;
}

typedef struct {
    double x;
    double y;
    double w;
    double h;
} bp_rect_t;

static void bp_attach_drag_target(id obj, id dragged_types) {
    if (!obj || !dragged_types) return;
    Class cls = object_getClass(obj);
    if (!cls) return;
    class_replaceMethod(cls, sel_registerName("draggingEntered:"), (IMP)bp_dragging_entered, "Q@:@");
    class_replaceMethod(cls, sel_registerName("draggingUpdated:"), (IMP)bp_dragging_updated, "Q@:@");
    class_replaceMethod(cls, sel_registerName("prepareForDragOperation:"), (IMP)bp_prepare_for_drag_operation, "c@:@");
    class_replaceMethod(cls, sel_registerName("performDragOperation:"), (IMP)bp_perform_drag_operation, "c@:@");
    bp_msg1_id(obj, "registerForDraggedTypes:", dragged_types);
}

static void bp_register_file_drop(id nsapp) {
    if (!nsapp) return;
    Class arr_cls = objc_getClass("NSArray");
    if (!arr_cls) return;
    id types = bp_msg1_id((id)arr_cls, "arrayWithObject:", bp_nsstr("public.file-url"));
    if (!types) return;
    id wins = bp_msg0(nsapp, "windows");
    if (!wins) return;
    unsigned long n = ((unsigned long (*)(id, SEL))objc_msgSend)(wins, sel_registerName("count"));
    SEL sel_obj_at = sel_registerName("objectAtIndex:");
    for (unsigned long i = 0; i < n; i++) {
        id win = ((id (*)(id, SEL, unsigned long))objc_msgSend)(wins, sel_obj_at, i);
        if (!win) continue;
        bp_attach_drag_target(win, types);
        id cv = bp_msg0(win, "contentView");
        if (cv) {
            bp_attach_drag_target(cv, types);
        }
    }
}

static void bp_on_menu_action(id self, SEL _cmd, id sender) {
    (void)self;
    (void)_cmd;
    if (!sender) return;
    long tag = ((long (*)(id, SEL))objc_msgSend)(sender, sel_registerName("tag"));
    if (tag > 0) {
        bp_push_cmd((uint32_t)tag);
    }
}

static id bp_make_menu(const char *title) {
    Class cls = objc_getClass("NSMenu");
    if (!cls) return NULL;
    id m = bp_msg0((id)cls, "alloc");
    m = bp_msg1_id(m, "initWithTitle:", bp_nsstr(title));
    ((void (*)(id, SEL, signed char))objc_msgSend)(m, sel_registerName("setAutoenablesItems:"), 0);
    return m;
}

static id bp_add_item(id menu, const char *title, const char *key_equiv, unsigned long mods, uint32_t tag) {
    Class cls = objc_getClass("NSMenuItem");
    if (!cls || !menu) return NULL;
    id item = bp_msg0((id)cls, "alloc");
    SEL act = sel_registerName("onMenuAction:");
    item = ((id (*)(id, SEL, id, SEL, id))objc_msgSend)(
        item,
        sel_registerName("initWithTitle:action:keyEquivalent:"),
        bp_nsstr(title),
        act,
        bp_nsstr(key_equiv ? key_equiv : "")
    );
    if (key_equiv && key_equiv[0] != '\0') {
        bp_msg1_ulong(item, "setKeyEquivalentModifierMask:", mods);
    }
    bp_msg1_id(item, "setTarget:", g_target);
    bp_msg1_long(item, "setTag:", (long)tag);
    bp_msg1_id(menu, "addItem:", item);
    if (tag > 0u && tag < BP_MAX_MENU_TAG) {
        g_items[tag] = item;
    }
    return item;
}

static void bp_add_selector_item(id menu, const char *title, const char *sel_name, id target, const char *key_equiv, unsigned long mods) {
    Class cls = objc_getClass("NSMenuItem");
    if (!cls || !menu) return;
    id item = bp_msg0((id)cls, "alloc");
    item = ((id (*)(id, SEL, id, SEL, id))objc_msgSend)(
        item,
        sel_registerName("initWithTitle:action:keyEquivalent:"),
        bp_nsstr(title),
        sel_registerName(sel_name),
        bp_nsstr(key_equiv ? key_equiv : "")
    );
    if (key_equiv && key_equiv[0] != '\0') {
        bp_msg1_ulong(item, "setKeyEquivalentModifierMask:", mods);
    }
    if (target) {
        bp_msg1_id(item, "setTarget:", target);
    }
    bp_msg1_id(menu, "addItem:", item);
}

static void bp_add_sep(id menu) {
    Class cls = objc_getClass("NSMenuItem");
    if (!cls || !menu) return;
    id sep = bp_msg0((id)cls, "separatorItem");
    bp_msg1_id(menu, "addItem:", sep);
}

static id bp_attach_submenu_tagged(id parent_menu, const char *title, id sub_menu, uint32_t tag) {
    Class cls = objc_getClass("NSMenuItem");
    if (!cls || !parent_menu || !sub_menu) return NULL;
    id container = bp_msg0((id)cls, "alloc");
    container = ((id (*)(id, SEL, id, SEL, id))objc_msgSend)(
        container,
        sel_registerName("initWithTitle:action:keyEquivalent:"),
        bp_nsstr(title),
        (SEL)0,
        bp_nsstr("")
    );
    bp_msg1_id(container, "setSubmenu:", sub_menu);
    bp_msg1_id(parent_menu, "addItem:", container);
    if (tag > 0u && tag < BP_MAX_MENU_TAG) {
        g_items[tag] = container;
    }
    return container;
}

static void bp_attach_submenu(id parent_menu, const char *title, id sub_menu) {
    (void)bp_attach_submenu_tagged(parent_menu, title, sub_menu, 0u);
}

uint32_t bloodpad_macos_menu_install(uint64_t host_handle) {
    g_host_handle = host_handle;
    if (!g_post_event) {
        g_post_event = (PostEventFn)dlsym(RTLD_DEFAULT, "blood_ui_post_event");
    }
    Class app_cls = objc_getClass("NSApplication");
    if (!app_cls) return 0u;
    id nsapp = bp_msg0((id)app_cls, "sharedApplication");
    if (!nsapp) return 0u;

    if (!g_target) {
        Class tgt_cls = objc_getClass("BloodPadMenuTarget");
        if (!tgt_cls) {
            Class ns_obj = objc_getClass("NSObject");
            tgt_cls = objc_allocateClassPair(ns_obj, "BloodPadMenuTarget", 0);
            if (tgt_cls) {
                class_addMethod(tgt_cls, sel_registerName("onMenuAction:"), (IMP)bp_on_menu_action, "v@:@");
                objc_registerClassPair(tgt_cls);
            }
        }
        if (tgt_cls) {
            g_target = bp_msg0(bp_msg0((id)tgt_cls, "alloc"), "init");
        }
    }
    if (!g_target) return 0u;

    for (uint32_t i = 0u; i < BP_MAX_MENU_TAG; i++) {
        g_items[i] = NULL;
    }

    id main_bar = bp_make_menu("");

    // 1. BloodPad (Application menu)
    id app_menu = bp_make_menu("BloodPad");
    bp_add_item(app_menu, "About BloodPad", "", 0UL, 2u);
    bp_add_item(app_menu, "Check for Updates\xe2\x80\xa6", "", 0UL, 3u);
    bp_add_sep(app_menu);
    bp_add_item(app_menu, "Settings\xe2\x80\xa6", ",", BP_MOD_COMMAND, 1u);
    bp_add_sep(app_menu);
    bp_add_selector_item(app_menu, "Hide BloodPad", "hide:", nsapp, "h", BP_MOD_COMMAND);
    bp_add_selector_item(app_menu, "Hide Others", "hideOtherApplications:", nsapp, "h", BP_MOD_COMMAND | BP_MOD_OPTION);
    bp_add_selector_item(app_menu, "Show All", "unhideAllApplications:", nsapp, "", 0UL);
    bp_add_sep(app_menu);
    bp_add_selector_item(app_menu, "Quit BloodPad", "terminate:", nsapp, "q", BP_MOD_COMMAND);
    bp_attach_submenu(main_bar, "BloodPad", app_menu);

    // 2. File
    id file_menu = bp_make_menu("File");
    bp_add_item(file_menu, "New File", "n", BP_MOD_COMMAND, 10u);
    bp_add_item(file_menu, "Open\xe2\x80\xa6", "o", BP_MOD_COMMAND, 11u);
    bp_add_item(file_menu, "Quick Open\xe2\x80\xa6", "p", BP_MOD_COMMAND, 182u);
    bp_add_item(file_menu, "Open Folder as Workspace\xe2\x80\xa6", "", 0UL, 171u);
    id recent_menu = bp_make_menu("Open Recent");
    g_recent_menu = recent_menu;
    {
        id empty_it = bp_add_item(recent_menu, "No Recent Files", "", 0UL, 0u);
        if (empty_it) ((void (*)(id, SEL, signed char))objc_msgSend)(empty_it, sel_registerName("setEnabled:"), 0);
    }
    bp_attach_submenu(file_menu, "Open Recent", recent_menu);
    bp_add_item(file_menu, "Reopen Closed Tab", "t", BP_MOD_COMMAND | BP_MOD_SHIFT, 12u);
    bp_add_sep(file_menu);
    bp_add_item(file_menu, "Save", "s", BP_MOD_COMMAND, 13u);
    bp_add_item(file_menu, "Save As\xe2\x80\xa6", "s", BP_MOD_COMMAND | BP_MOD_SHIFT, 14u);
    bp_add_item(file_menu, "Save All", "", 0UL, 15u);
    bp_add_item(file_menu, "Reload from Disk", "", 0UL, 16u);
    bp_add_item(file_menu, "Rename File\xe2\x80\xa6", "", 0UL, 168u);
    bp_add_item(file_menu, "Move to Trash", "", 0UL, 169u);
    bp_add_item(file_menu, "Document Summary\xe2\x80\xa6", "", 0UL, 167u);
    bp_add_item(file_menu, "Reveal in Finder", "", 0UL, 17u);
    bp_add_sep(file_menu);
    bp_add_item(file_menu, "Close", "w", BP_MOD_COMMAND, 18u);
    bp_add_item(file_menu, "Close Other Tabs", "", 0UL, 19u);
    bp_add_item(file_menu, "Close All Tabs", "", 0UL, 20u);
    bp_add_sep(file_menu);
    bp_add_item(file_menu, "Discard Session & Start Fresh", "", 0UL, 22u);
    bp_add_item(file_menu, "Open 50 MiB Paged Demo", "", 0UL, 21u);
    bp_attach_submenu(main_bar, "File", file_menu);

    // 3. Edit
    id edit_menu = bp_make_menu("Edit");
    // Leave Undo/Redo/Cut/Copy/Paste without menu keyEquivalent so modal text fields keep native clipboard/edit keys.
    bp_add_item(edit_menu, "Undo", "", 0UL, 30u);
    bp_add_item(edit_menu, "Redo", "", 0UL, 31u);
    bp_add_sep(edit_menu);
    bp_add_item(edit_menu, "Cut", "", 0UL, 32u);
    bp_add_item(edit_menu, "Copy", "", 0UL, 33u);
    bp_add_item(edit_menu, "Paste", "", 0UL, 34u);
    bp_add_sep(edit_menu);
    bp_add_item(edit_menu, "Duplicate Line", "d", BP_MOD_COMMAND | BP_MOD_SHIFT, 35u);
    bp_add_item(edit_menu, "Delete Line", "k", BP_MOD_COMMAND | BP_MOD_SHIFT, 36u);
    bp_add_item(edit_menu, "Move Line Up", "", 0UL, 37u);
    bp_add_item(edit_menu, "Move Line Down", "", 0UL, 38u);
    bp_add_item(edit_menu, "Toggle Line Comment", "/", BP_MOD_COMMAND, 39u);
    bp_add_sep(edit_menu);
    bp_add_item(edit_menu, "Indent", "", 0UL, 40u);
    bp_add_item(edit_menu, "Outdent", "", 0UL, 41u);
    bp_add_item(edit_menu, "Trim Trailing Whitespace", "", 0UL, 42u);
    id case_menu = bp_make_menu("Convert Case");
    bp_add_item(case_menu, "UPPERCASE", "", 0UL, 130u);
    bp_add_item(case_menu, "lowercase", "", 0UL, 131u);
    bp_add_item(case_menu, "Title Case", "", 0UL, 132u);
    bp_add_item(case_menu, "Invert Case", "", 0UL, 133u);
    bp_attach_submenu_tagged(edit_menu, "Convert Case", case_menu, 530u);
    id line_ops_menu = bp_make_menu("Line Operations");
    bp_add_item(line_ops_menu, "Remove Duplicate Lines", "", 0UL, 134u);
    bp_add_item(line_ops_menu, "Remove Consecutive Duplicate Lines", "", 0UL, 135u);
    bp_add_sep(line_ops_menu);
    bp_add_item(line_ops_menu, "Remove Empty Lines", "", 0UL, 136u);
    bp_add_item(line_ops_menu, "Remove Whitespace-Only Lines", "", 0UL, 137u);
    bp_add_sep(line_ops_menu);
    bp_add_item(line_ops_menu, "Sort Lines Ascending", "", 0UL, 43u);
    bp_add_item(line_ops_menu, "Sort Lines Descending", "", 0UL, 138u);
    bp_add_item(line_ops_menu, "Sort Lines Numerically (Asc)", "", 0UL, 139u);
    bp_add_item(line_ops_menu, "Sort Lines Numerically (Desc)", "", 0UL, 140u);
    bp_add_sep(line_ops_menu);
    bp_add_item(line_ops_menu, "Join Lines", "", 0UL, 141u);
    bp_add_item(line_ops_menu, "Reverse Line Order", "", 0UL, 142u);
    bp_attach_submenu_tagged(edit_menu, "Line Operations", line_ops_menu, 531u);
    bp_add_sep(edit_menu);
    bp_add_item(edit_menu, "Convert EOL to LF (Unix)", "", 0UL, 44u);
    bp_add_item(edit_menu, "Convert EOL to CRLF (Windows)", "", 0UL, 45u);
    bp_add_sep(edit_menu);
    bp_add_item(edit_menu, "Toggle Read-Only Lock", "", 0UL, 166u);
    bp_add_item(edit_menu, "Encoding\xe2\x80\xa6", "", 0UL, 165u);
    bp_add_sep(edit_menu);
    id macro_menu = bp_make_menu("Macro (Lua)");
    bp_add_item(macro_menu, "Start / Stop Recording Macro", "r", BP_MOD_COMMAND | BP_MOD_SHIFT, 172u);
    bp_add_item(macro_menu, "Playback Last Macro", "p", BP_MOD_COMMAND | BP_MOD_SHIFT, 173u);
    bp_add_item(macro_menu, "Run Macro Multiple Times\xe2\x80\xa6", "", 0UL, 174u);
    bp_add_sep(macro_menu);
    bp_add_item(macro_menu, "Save Last Macro as Lua\xe2\x80\xa6", "", 0UL, 175u);
    bp_add_item(macro_menu, "Open Last Macro in Tab", "", 0UL, 176u);
    bp_add_item(macro_menu, "Run Current Buffer as Lua Script", "", 0UL, 177u);
    bp_attach_submenu_tagged(edit_menu, "Macro (Lua)", macro_menu, 532u);
    bp_attach_submenu(main_bar, "Edit", edit_menu);

    // 4. Selection
    id sel_menu = bp_make_menu("Selection");
    bp_add_item(sel_menu, "Select All", "", 0UL, 50u);
    bp_add_item(sel_menu, "Select Current Line", "l", BP_MOD_COMMAND, 51u);
    bp_add_item(sel_menu, "Expand Selection to Word", "", 0UL, 52u);
    bp_add_item(sel_menu, "Select Next Occurrence", "d", BP_MOD_COMMAND, 159u);
    bp_add_item(sel_menu, "Clear Extra Carets", "", 0UL, 160u);
    bp_add_sep(sel_menu);
    bp_add_item(sel_menu, "Jump to Matching Bracket", "m", BP_MOD_COMMAND | BP_MOD_SHIFT, 53u);
    bp_add_sep(sel_menu);
    bp_add_item(sel_menu, "Mark Token \xe2\x80\x94 Pen 1 (Amber)", "1", BP_MOD_COMMAND, 60u);
    bp_add_item(sel_menu, "Mark Token \xe2\x80\x94 Pen 2 (Coral)", "2", BP_MOD_COMMAND, 61u);
    bp_add_item(sel_menu, "Mark Token \xe2\x80\x94 Pen 3 (Sky)", "3", BP_MOD_COMMAND, 62u);
    bp_add_item(sel_menu, "Mark Token \xe2\x80\x94 Pen 4 (Mint)", "4", BP_MOD_COMMAND, 63u);
    bp_add_item(sel_menu, "Mark Token \xe2\x80\x94 Pen 5 (Violet)", "5", BP_MOD_COMMAND, 64u);
    bp_add_item(sel_menu, "Clear All Highlighter Pens", "", 0UL, 65u);
    bp_attach_submenu(main_bar, "Selection", sel_menu);

    // 5. Search
    id search_menu = bp_make_menu("Search");
    bp_add_item(search_menu, "Find\xe2\x80\xa6", "f", BP_MOD_COMMAND, 70u);
    bp_add_item(search_menu, "Find & Replace\xe2\x80\xa6", "f", BP_MOD_COMMAND | BP_MOD_OPTION, 71u);
    bp_add_item(search_menu, "Find in All Open Tabs\xe2\x80\xa6", "f", BP_MOD_COMMAND | BP_MOD_SHIFT, 78u);
    bp_add_item(search_menu, "Find in Files\xe2\x80\xa6", "", 0UL, 148u);
    bp_add_item(search_menu, "Incremental Search", "i", BP_MOD_CONTROL | BP_MOD_OPTION, 178u);
    bp_add_item(search_menu, "Find Next", "", 0UL, 72u);
    bp_add_item(search_menu, "Find Previous", "", 0UL, 73u);
    bp_add_item(search_menu, "Bookmark All Matching Lines", "", 0UL, 149u);
    bp_add_item(search_menu, "Search Results Drawer", "", 0UL, 150u);
    bp_add_sep(search_menu);
    bp_add_item(search_menu, "Go to Line\xe2\x80\xa6", "g", BP_MOD_COMMAND, 74u);
    bp_add_sep(search_menu);
    bp_add_item(search_menu, "Match Case (Aa)", "", 0UL, 75u);
    bp_add_item(search_menu, "Whole Word (\\b)", "", 0UL, 76u);
    bp_add_item(search_menu, "Extended Mode (\\n \\t \\xNN)", "", 0UL, 170u);
    bp_add_item(search_menu, "Regular Expression (.*)", "", 0UL, 77u);
    bp_add_sep(search_menu);
    id bm_menu = bp_make_menu("Bookmarks");
    bp_add_item(bm_menu, "Toggle Bookmark", "", 0UL, 54u);
    bp_add_item(bm_menu, "Next Bookmark", "", 0UL, 55u);
    bp_add_item(bm_menu, "Previous Bookmark", "", 0UL, 56u);
    bp_add_sep(bm_menu);
    bp_add_item(bm_menu, "Copy Bookmarked Lines", "", 0UL, 143u);
    bp_add_item(bm_menu, "Cut Bookmarked Lines", "", 0UL, 144u);
    bp_add_item(bm_menu, "Remove Bookmarked Lines", "", 0UL, 145u);
    bp_add_item(bm_menu, "Remove Unmarked Lines", "", 0UL, 146u);
    bp_add_item(bm_menu, "Invert Bookmarks", "", 0UL, 147u);
    bp_add_sep(bm_menu);
    bp_add_item(bm_menu, "Clear All Bookmarks", "", 0UL, 57u);
    bp_attach_submenu_tagged(search_menu, "Bookmarks", bm_menu, 533u);
    bp_attach_submenu(main_bar, "Search", search_menu);

    // 6. View
    id view_menu = bp_make_menu("View");
    bp_add_item(view_menu, "Command Palette\xe2\x80\xa6", "k", BP_MOD_COMMAND, 79u);
    bp_add_sep(view_menu);
    bp_add_item(view_menu, "Workspace Sidebar", "b", BP_MOD_COMMAND, 180u);
    bp_add_item(view_menu, "Symbol Outline", "o", BP_MOD_COMMAND | BP_MOD_SHIFT, 179u);
    bp_add_item(view_menu, "Close Workspace", "", 0UL, 181u);
    bp_add_sep(view_menu);
    bp_add_item(view_menu, "Word Wrap", "z", BP_MOD_OPTION, 80u);
    bp_add_item(view_menu, "Show Whitespace & EOL", "", 0UL, 81u);
    bp_add_item(view_menu, "Show Minimap", "", 0UL, 82u);
    bp_add_item(view_menu, "Show Line Numbers", "", 0UL, 83u);
    bp_add_item(view_menu, "Highlight Current Line", "", 0UL, 84u);
    bp_add_item(view_menu, "Show Status Bar", "", 0UL, 85u);
    bp_add_item(view_menu, "Monitoring (Tail -f)", "", 0UL, 158u);
    bp_add_sep(view_menu);
    id split_menu = bp_make_menu("Split View");
    bp_add_item(split_menu, "Toggle Side-by-Side Split View", "\\", BP_MOD_COMMAND, 161u);
    bp_add_item(split_menu, "Clone Active Tab to Right Pane", "", 0UL, 162u);
    bp_add_sep(split_menu);
    bp_add_item(split_menu, "Synchronize Vertical Scroll", "", 0UL, 163u);
    bp_add_item(split_menu, "Synchronize Horizontal Scroll", "", 0UL, 164u);
    bp_attach_submenu_tagged(view_menu, "Split View", split_menu, 534u);
    bp_add_sep(view_menu);
    id preview_menu = bp_make_menu("Rich Preview");
    bp_add_item(preview_menu, "Toggle Markdown / SVG Preview", "v", BP_MOD_COMMAND | BP_MOD_SHIFT, 193u);
    bp_add_item(preview_menu, "Preview: Full View", "", 0UL, 194u);
    bp_add_sep(preview_menu);
    bp_add_item(preview_menu, "Preview: Fit to Window", "", 0UL, 195u);
    bp_add_item(preview_menu, "Preview: Actual Size (100%)", "", 0UL, 196u);
    bp_add_item(preview_menu, "Preview: Cycle Background", "", 0UL, 197u);
    bp_attach_submenu_tagged(view_menu, "Rich Preview", preview_menu, 537u);
    bp_add_sep(view_menu);
    id fold_menu = bp_make_menu("Code Folding");
    bp_add_item(fold_menu, "Toggle Fold at Line", "[", BP_MOD_COMMAND | BP_MOD_OPTION, 151u);
    bp_add_sep(fold_menu);
    bp_add_item(fold_menu, "Fold All", "", 0UL, 152u);
    bp_add_item(fold_menu, "Unfold All", "", 0UL, 153u);
    bp_add_sep(fold_menu);
    bp_add_item(fold_menu, "Fold Level 1", "", 0UL, 154u);
    bp_add_item(fold_menu, "Fold Level 2", "", 0UL, 155u);
    bp_add_item(fold_menu, "Fold Level 3", "", 0UL, 156u);
    bp_add_item(fold_menu, "Fold Level 4", "", 0UL, 157u);
    bp_attach_submenu_tagged(view_menu, "Code Folding", fold_menu, 535u);
    bp_add_sep(view_menu);
    id diff_menu = bp_make_menu("Diff & Git");
    bp_add_item(diff_menu, "Compare with Saved", "d", BP_MOD_COMMAND | BP_MOD_OPTION, 183u);
    bp_add_item(diff_menu, "Compare with Git HEAD", "d", BP_MOD_COMMAND | BP_MOD_OPTION | BP_MOD_SHIFT, 184u);
    bp_add_sep(diff_menu);
    bp_add_item(diff_menu, "Next Change Hunk", "", 0UL, 185u);
    bp_add_item(diff_menu, "Previous Change Hunk", "", 0UL, 186u);
    bp_add_sep(diff_menu);
    bp_add_item(diff_menu, "Inline Unified Layout", "", 0UL, 187u);
    bp_add_item(diff_menu, "Ignore Whitespace", "", 0UL, 188u);
    bp_add_item(diff_menu, "Changes Only", "", 0UL, 189u);
    bp_add_item(diff_menu, "Copy Unified Diff Patch", "", 0UL, 191u);
    bp_add_item(diff_menu, "Close Diff View", "", 0UL, 192u);
    bp_add_sep(diff_menu);
    bp_add_item(diff_menu, "Show Git & Change Gutter", "", 0UL, 190u);
    bp_attach_submenu_tagged(view_menu, "Diff & Git", diff_menu, 536u);
    bp_add_sep(view_menu);

    id theme_menu = bp_make_menu("Theme");
    bp_add_item(theme_menu, "Obsidian Dark", "", 0UL, 100u);
    bp_add_item(theme_menu, "GitHub Black", "", 0UL, 112u);
    bp_add_item(theme_menu, "Blood Crimson", "", 0UL, 101u);
    bp_add_item(theme_menu, "Classic Light", "", 0UL, 102u);
    bp_add_item(theme_menu, "Monokai Pro", "", 0UL, 103u);
    bp_add_item(theme_menu, "Solarized Dark", "", 0UL, 104u);
    bp_add_sep(theme_menu);
    bp_add_item(theme_menu, "Boreal Aurora (GPU)", "", 0UL, 105u);
    bp_add_item(theme_menu, "Plastic Blood (GPU)", "", 0UL, 106u);
    bp_add_item(theme_menu, "Bioluminescent Abyss (GPU)", "", 0UL, 107u);
    bp_add_item(theme_menu, "Volcanic Forge (GPU)", "", 0UL, 108u);
    bp_add_item(theme_menu, "Sakura Twilight (GPU)", "", 0UL, 109u);
    bp_add_item(theme_menu, "Synthwave Horizon (GPU)", "", 0UL, 110u);
    bp_add_item(theme_menu, "Solar Silk — Light (GPU)", "", 0UL, 111u);
    bp_attach_submenu(view_menu, "Theme", theme_menu);

    bp_add_sep(view_menu);
    bp_add_item(view_menu, "Zoom In", "=", BP_MOD_COMMAND, 86u);
    bp_add_item(view_menu, "Zoom Out", "-", BP_MOD_COMMAND, 87u);
    bp_add_item(view_menu, "Reset Zoom", "0", BP_MOD_COMMAND, 88u);
    bp_add_sep(view_menu);
    bp_add_item(view_menu, "Inspect Syntax Scope\xe2\x80\xa6", "", 0UL, 89u);
    bp_add_item(view_menu, "Developer Tools", "i", BP_MOD_COMMAND | BP_MOD_OPTION, 90u);
    bp_attach_submenu(main_bar, "View", view_menu);

    // 7. Language (dynamically populated from `state.grammars` including pluggable grammars)
    id lang_menu = bp_make_menu("Language");
    g_lang_menu = lang_menu;
    bp_add_item(lang_menu, "Load Syntax Grammar\xe2\x80\xa6", "", 0UL, 119u);
    bp_add_item(lang_menu, "Reload Grammars Folder", "", 0UL, 120u);
    bp_attach_submenu(main_bar, "Language", lang_menu);

    // 8. Window (native macOS window actions)
    id win_menu = bp_make_menu("Window");
    bp_add_selector_item(win_menu, "Minimize", "performMiniaturize:", NULL, "m", BP_MOD_COMMAND);
    bp_add_selector_item(win_menu, "Zoom", "performZoom:", NULL, "", 0UL);
    bp_add_sep(win_menu);
    bp_add_selector_item(win_menu, "Toggle Full Screen", "toggleFullScreen:", NULL, "f", BP_MOD_COMMAND | BP_MOD_CONTROL);
    bp_attach_submenu(main_bar, "Window", win_menu);

    bp_msg1_id(nsapp, "setMainMenu:", main_bar);
    bp_msg1_id(nsapp, "setWindowsMenu:", win_menu);
    bp_register_file_drop(nsapp);
    g_installed = 1;
    return 1u;
}

uint64_t bloodpad_macos_menu_poll_drop(uint8_t *out_buf, size_t out_cap) {
    if (!out_buf || out_cap == 0u) return 0u;
    uint32_t head = atomic_load_explicit(&g_drop_head, memory_order_relaxed);
    uint32_t tail = atomic_load_explicit(&g_drop_tail, memory_order_acquire);
    if (head == tail) return 0u;
    size_t len = 0u;
    while (len < out_cap && len + 1u < BP_DROP_PATH_MAX && g_drop_ring[head][len] != '\0') {
        out_buf[len] = (uint8_t)g_drop_ring[head][len];
        len++;
    }
    atomic_store_explicit(&g_drop_head, (head + 1u) & BP_DROP_RING_MASK, memory_order_release);
    return (uint64_t)len;
}

uint32_t bloodpad_macos_menu_poll(void) {
    uint32_t head = atomic_load_explicit(&g_cmd_head, memory_order_relaxed);
    uint32_t tail = atomic_load_explicit(&g_cmd_tail, memory_order_acquire);
    if (head == tail) return 0u;
    uint32_t cmd = atomic_load_explicit(&g_cmd_ring[head], memory_order_relaxed);
    atomic_store_explicit(&g_cmd_head, (head + 1u) & BP_CMD_RING_MASK, memory_order_release);
    return cmd;
}

void bloodpad_macos_menu_set_check(uint32_t tag, uint32_t checked) {
    if (!g_installed || tag == 0u || tag >= BP_MAX_MENU_TAG) return;
    id item = g_items[tag];
    if (!item) return;
    bp_msg1_long(item, "setState:", checked ? 1L : 0L);
}

void bloodpad_macos_menu_set_enabled(uint32_t tag, uint32_t enabled) {
    if (!g_installed || tag == 0u || tag >= BP_MAX_MENU_TAG) return;
    id item = g_items[tag];
    if (!item) return;
    ((void (*)(id, SEL, signed char))objc_msgSend)(item, sel_registerName("setEnabled:"), enabled ? 1 : 0);
}

void bloodpad_macos_menu_set_languages(const uint8_t *names_buf, size_t names_len) {
    if (!g_installed || !g_lang_menu) return;
    bp_msg0(g_lang_menu, "removeAllItems");
    for (uint32_t t = BP_LANG_TAG_BASE; t <= BP_LANG_TAG_MAX; t++) {
        g_items[t] = NULL;
    }
    char line[256];
    uint32_t idx = 0u;
    size_t pos = 0u;
    while (pos < names_len && (BP_LANG_TAG_BASE + idx) <= BP_LANG_TAG_MAX) {
        size_t start = pos;
        while (pos < names_len && names_buf[pos] != (uint8_t)'\n') pos++;
        size_t len = pos - start;
        if (pos < names_len && names_buf[pos] == (uint8_t)'\n') pos++;
        if (len == 0u) continue;
        if (len >= sizeof(line)) len = sizeof(line) - 1u;
        for (size_t k = 0u; k < len; k++) line[k] = (char)names_buf[start + k];
        line[len] = '\0';
        bp_add_item(g_lang_menu, line, "", 0UL, BP_LANG_TAG_BASE + idx);
        idx++;
    }
    bp_add_sep(g_lang_menu);
    bp_add_item(g_lang_menu, "Load Syntax Grammar\xe2\x80\xa6", "", 0UL, 119u);
    bp_add_item(g_lang_menu, "Reload Grammars Folder", "", 0UL, 120u);
}

void bloodpad_macos_menu_set_recents(const uint8_t *names_buf, size_t names_len) {
    if (!g_installed || !g_recent_menu) return;
    bp_msg0(g_recent_menu, "removeAllItems");
    for (uint32_t t = BP_RECENT_TAG_BASE; t <= BP_RECENT_TAG_MAX; t++) {
        g_items[t] = NULL;
    }
    g_items[BP_RECENT_CLEAR_TAG] = NULL;
    char line[512];
    uint32_t idx = 0u;
    size_t pos = 0u;
    while (pos < names_len && (BP_RECENT_TAG_BASE + idx) <= BP_RECENT_TAG_MAX) {
        size_t start = pos;
        while (pos < names_len && names_buf[pos] != (uint8_t)'\n') pos++;
        size_t len = pos - start;
        if (pos < names_len && names_buf[pos] == (uint8_t)'\n') pos++;
        if (len == 0u) continue;
        if (len >= sizeof(line)) len = sizeof(line) - 1u;
        for (size_t k = 0u; k < len; k++) line[k] = (char)names_buf[start + k];
        line[len] = '\0';
        bp_add_item(g_recent_menu, line, "", 0UL, BP_RECENT_TAG_BASE + idx);
        idx++;
    }
    if (idx == 0u) {
        id empty_it = bp_add_item(g_recent_menu, "No Recent Files", "", 0UL, 0u);
        if (empty_it) ((void (*)(id, SEL, signed char))objc_msgSend)(empty_it, sel_registerName("setEnabled:"), 0);
    } else {
        bp_add_sep(g_recent_menu);
        bp_add_item(g_recent_menu, "Clear Menu", "", 0UL, BP_RECENT_CLEAR_TAG);
    }
}

/// Returns packed macOS window chrome metrics from the live `NSWindow`:
///   bit 32      : `is_fullscreen` (`NSWindowStyleMaskFullScreen`)
///   bits 16..31 : `left_inset_pt` (exact safe inset right of green traffic light, or 12pt in fullscreen)
///   bits  0..15 : `titlebar_h_tenths` (`2 * traffic_light_center_y * 10`, or 380 = 38.0pt in fullscreen)
uint64_t bloodpad_macos_menu_chrome_metrics(void) {
    if (!g_installed) return 0u;
    Class app_cls = objc_getClass("NSApplication");
    if (!app_cls) return 0u;
    id nsapp = bp_msg0((id)app_cls, "sharedApplication");
    if (!nsapp) return 0u;
    id win = bp_msg0(nsapp, "mainWindow");
    if (!win) {
        id wins = bp_msg0(nsapp, "windows");
        if (wins) {
            unsigned long cnt = ((unsigned long (*)(id, SEL))objc_msgSend)(wins, sel_registerName("count"));
            if (cnt > 0UL) {
                win = ((id (*)(id, SEL, unsigned long))objc_msgSend)(wins, sel_registerName("objectAtIndex:"), 0UL);
            }
        }
    }
    if (!win) return 0u;
    unsigned long mask = ((unsigned long (*)(id, SEL))objc_msgSend)(win, sel_registerName("styleMask"));
    int is_fs = (mask & (1UL << 14)) != 0UL ? 1 : 0;
    if (is_fs) {
        return (1ULL << 32) | (12ULL << 16) | 380ULL;
    }
#if defined(__aarch64__)
    bp_rect_t wf = ((bp_rect_t (*)(id, SEL))objc_msgSend)(win, sel_registerName("frame"));
    // NSWindowZoomButton = 2 (rightmost green traffic light)
    id zoom_btn = ((id (*)(id, SEL, long))objc_msgSend)(win, sel_registerName("standardWindowButton:"), 2L);
    if (zoom_btn && wf.h > 100.0) {
        bp_rect_t bnd = ((bp_rect_t (*)(id, SEL))objc_msgSend)(zoom_btn, sel_registerName("bounds"));
        bp_rect_t in_win = ((bp_rect_t (*)(id, SEL, bp_rect_t, id))objc_msgSend)(
            zoom_btn, sel_registerName("convertRect:toView:"), bnd, (id)NULL
        );
        double right_x = in_win.x + in_win.w;
        double center_y_top = wf.h - (in_win.y + in_win.h * 0.5);
        if (right_x >= 40.0 && right_x <= 140.0 && center_y_top >= 12.0 && center_y_top <= 34.0) {
            uint64_t inset = (uint64_t)(right_x + 16.0);
            uint64_t bar_tenths = (uint64_t)(center_y_top * 20.0 + 0.5);
            if (bar_tenths < 420ULL) bar_tenths = 420ULL;
            if (bar_tenths > 560ULL) bar_tenths = 560ULL;
            return (inset << 16) | bar_tenths;
        }
    }
#endif
    return (90ULL << 16) | 480ULL;
}

#else

uint32_t bloodpad_macos_menu_install(uint64_t host_handle) {
    (void)host_handle;
    return 0u;
}

uint32_t bloodpad_macos_menu_poll(void) {
    return 0u;
}

uint64_t bloodpad_macos_menu_poll_drop(uint8_t *out_buf, size_t out_cap) {
    (void)out_buf;
    (void)out_cap;
    return 0u;
}

void bloodpad_macos_menu_set_check(uint32_t tag, uint32_t checked) {
    (void)tag;
    (void)checked;
}

void bloodpad_macos_menu_set_enabled(uint32_t tag, uint32_t enabled) {
    (void)tag;
    (void)enabled;
}

void bloodpad_macos_menu_set_languages(const uint8_t *names_buf, size_t names_len) {
    (void)names_buf;
    (void)names_len;
}

void bloodpad_macos_menu_set_recents(const uint8_t *names_buf, size_t names_len) {
    (void)names_buf;
    (void)names_len;
}

uint64_t bloodpad_macos_menu_chrome_metrics(void) {
    return 0u;
}

#endif

// =============================================================================
// Cross-platform OS Memory & CPU Telemetry for pure-Blood `--perf-report`
// =============================================================================
#if defined(__APPLE__)
#include <mach/mach.h>
#include <mach-o/dyld.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <unistd.h>

uint64_t bloodpad_sys_exe_size_bytes(void) {
    char path[4096];
    uint32_t sz = (uint32_t)sizeof(path);
    if (_NSGetExecutablePath(path, &sz) == 0) {
        struct stat st;
        if (stat(path, &st) == 0 && st.st_size > 0) {
            return (uint64_t)st.st_size;
        }
    }
    return 0u;
}

uint64_t bloodpad_sys_rss_bytes(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        return (uint64_t)ru.ru_maxrss; // macOS reports bytes directly
    }
    return 0u;
}

uint64_t bloodpad_sys_footprint_bytes(void) {
    task_vm_info_data_t vm;
    mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&vm, &count) == KERN_SUCCESS) {
        return (uint64_t)vm.phys_footprint;
    }
    return bloodpad_sys_rss_bytes();
}

uint64_t bloodpad_sys_cpu_user_us(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        return (uint64_t)ru.ru_utime.tv_sec * 1000000ULL + (uint64_t)ru.ru_utime.tv_usec;
    }
    return 0u;
}

uint64_t bloodpad_sys_cpu_sys_us(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        return (uint64_t)ru.ru_stime.tv_sec * 1000000ULL + (uint64_t)ru.ru_stime.tv_usec;
    }
    return 0u;
}

uint32_t bloodpad_sys_cpu_cores(void) {
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? (uint32_t)n : 1u;
}

uint64_t bloodpad_sys_ram_mb(void) {
    uint64_t mem = 0;
    size_t len = sizeof(mem);
    if (sysctlbyname("hw.memsize", &mem, &len, NULL, 0) == 0) {
        return mem / (1024ULL * 1024ULL);
    }
    return 0u;
}

uint64_t bloodpad_sys_cpu_brand(uint8_t *out_buf, size_t out_cap) {
    if (!out_buf || out_cap < 2u) return 0u;
    size_t len = out_cap - 1u;
    if (sysctlbyname("machdep.cpu.brand_string", out_buf, &len, NULL, 0) == 0 && len > 0u) {
        while (len > 0u && out_buf[len - 1u] == 0u) len--;
        return (uint64_t)len;
    }
    return 0u;
}

static int bp_str_contains_ci(const char *hay, const char *needle) {
    if (!hay || !needle || !*needle) return 0;
    for (const char *h = hay; *h; h++) {
        const char *a = h;
        const char *b = needle;
        while (*a && *b) {
            char ca = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
            char cb = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
            if (ca != cb) break;
            a++;
            b++;
        }
        if (*b == '\0') return 1;
    }
    return 0;
}

/// Enumerates all installed macOS font families via NSFontManager, tagging fixed-pitch
/// monospace fonts as `1\t<Family>\n` and proportional fonts as `0\t<Family>\n`.
uint64_t bloodpad_sys_list_fonts(uint8_t *out_buf, size_t out_cap) {
    if (!out_buf || out_cap < 16u) return 0u;
    Class fm_cls = objc_getClass("NSFontManager");
    if (!fm_cls) return 0u;
    id fm = bp_msg0((id)fm_cls, "sharedFontManager");
    if (!fm) return 0u;
    id families = bp_msg0(fm, "availableFontFamilies");
    if (!families) return 0u;

    unsigned long count = ((unsigned long (*)(id, SEL))objc_msgSend)(families, sel_registerName("count"));
    size_t pos = 0u;
    SEL sel_obj_at = sel_registerName("objectAtIndex:");
    SEL sel_utf8 = sel_registerName("UTF8String");
    SEL sel_font_fam = sel_registerName("fontWithFamily:traits:weight:size:");
    SEL sel_fixed = sel_registerName("isFixedPitch");

    for (unsigned long i = 0; i < count; i++) {
        id fam_ns = ((id (*)(id, SEL, unsigned long))objc_msgSend)(families, sel_obj_at, i);
        if (!fam_ns) continue;
        const char *cname = ((const char *(*)(id, SEL))objc_msgSend)(fam_ns, sel_utf8);
        if (!cname || cname[0] == '\0' || cname[0] == '.') continue;

        int is_mono = 0;
        id font = ((id (*)(id, SEL, id, unsigned long, long, double))objc_msgSend)(
            fm, sel_font_fam, fam_ns, 0UL, 5L, 13.0
        );
        if (font) {
            signed char fp = ((signed char (*)(id, SEL))objc_msgSend)(font, sel_fixed);
            if (fp != 0) is_mono = 1;
        }
        if (!is_mono) {
            if (bp_str_contains_ci(cname, "mono") ||
                bp_str_contains_ci(cname, "menlo") ||
                bp_str_contains_ci(cname, "monaco") ||
                bp_str_contains_ci(cname, "courier") ||
                bp_str_contains_ci(cname, "consolas") ||
                bp_str_contains_ci(cname, "firacode") ||
                bp_str_contains_ci(cname, "fira code") ||
                bp_str_contains_ci(cname, "jetbrains") ||
                bp_str_contains_ci(cname, "iosevka") ||
                bp_str_contains_ci(cname, "hack") ||
                bp_str_contains_ci(cname, "source code") ||
                bp_str_contains_ci(cname, "inconsolata") ||
                bp_str_contains_ci(cname, "cascadia")) {
                is_mono = 1;
            }
        }

        size_t len = 0u;
        while (cname[len] != '\0') len++;
        if (pos + len + 3u >= out_cap) break;
        out_buf[pos++] = is_mono ? (uint8_t)'1' : (uint8_t)'0';
        out_buf[pos++] = (uint8_t)'\t';
        for (size_t k = 0u; k < len; k++) {
            uint8_t ch = (uint8_t)cname[k];
            if (ch != '\n' && ch != '\r' && ch != '\t') {
                out_buf[pos++] = ch;
            }
        }
        out_buf[pos++] = (uint8_t)'\n';
    }
    return (uint64_t)pos;
}

#elif defined(__linux__)
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

uint64_t bloodpad_sys_exe_size_bytes(void) {
    char path[4096];
    ssize_t n = readlink("/proc/self/exe", path, sizeof(path) - 1u);
    if (n > 0) {
        path[n] = '\0';
        struct stat st;
        if (stat(path, &st) == 0 && st.st_size > 0) {
            return (uint64_t)st.st_size;
        }
    }
    return 0u;
}

uint64_t bloodpad_sys_rss_bytes(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        return (uint64_t)ru.ru_maxrss * 1024ULL; // Linux reports KiB
    }
    return 0u;
}

uint64_t bloodpad_sys_footprint_bytes(void) {
    return bloodpad_sys_rss_bytes();
}

uint64_t bloodpad_sys_cpu_user_us(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        return (uint64_t)ru.ru_utime.tv_sec * 1000000ULL + (uint64_t)ru.ru_utime.tv_usec;
    }
    return 0u;
}

uint64_t bloodpad_sys_cpu_sys_us(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        return (uint64_t)ru.ru_stime.tv_sec * 1000000ULL + (uint64_t)ru.ru_stime.tv_usec;
    }
    return 0u;
}

uint32_t bloodpad_sys_cpu_cores(void) {
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? (uint32_t)n : 1u;
}

uint64_t bloodpad_sys_ram_mb(void) {
    long pages = sysconf(_SC_PHYS_PAGES);
    long ps = sysconf(_SC_PAGE_SIZE);
    if (pages > 0 && ps > 0) {
        return ((uint64_t)pages * (uint64_t)ps) / (1024ULL * 1024ULL);
    }
    return 0u;
}

uint64_t bloodpad_sys_list_fonts(uint8_t *out_buf, size_t out_cap) {
    (void)out_buf;
    (void)out_cap;
    return 0u;
}

uint64_t bloodpad_sys_cpu_brand(uint8_t *out_buf, size_t out_cap) {
    (void)out_buf;
    (void)out_cap;
    return 0u;
}

#else

uint64_t bloodpad_sys_exe_size_bytes(void) { return 0u; }
uint64_t bloodpad_sys_rss_bytes(void) { return 0u; }
uint64_t bloodpad_sys_footprint_bytes(void) { return 0u; }
uint64_t bloodpad_sys_cpu_user_us(void) { return 0u; }
uint64_t bloodpad_sys_cpu_sys_us(void) { return 0u; }
uint32_t bloodpad_sys_cpu_cores(void) { return 1u; }
uint64_t bloodpad_sys_ram_mb(void) { return 0u; }
uint64_t bloodpad_sys_list_fonts(uint8_t *out_buf, size_t out_cap) {
    (void)out_buf;
    (void)out_cap;
    return 0u;
}
uint64_t bloodpad_sys_cpu_brand(uint8_t *out_buf, size_t out_cap) {
    (void)out_buf;
    (void)out_cap;
    return 0u;
}

#endif
