// The game, build 1.0.2.1: memory, natives, outfits, models, body controls. Included inside soulswapper.cpp's namespace.
// From Modmee 0.41.1 (functions copied as they are where possible); layouts by KLVS and Z-ROX (GPL-3.0).
#define SOULSWAPPER_VERSION "0.10.0"

vise::Host g_host(nullptr);
std::filesystem::path g_dir;
FILE* g_log = nullptr;
double g_now = 0;
uintptr_t g_base = 0;

void logf(const char* fmt, ...)
{
    if (!g_log)
        return;
    static std::mutex mx;
    static long written = 0;
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    std::lock_guard<std::mutex> lk(mx);
    if (written > 8 << 20)
        return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    const int n = fprintf(g_log, "%02d:%02d:%02d.%03d [%8.2f] %s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, g_now, buf);
    written += n > 0 ? n : 0;
    fflush(g_log);
}

// ---- Memory
bool safe_read(uintptr_t a, void* out, size_t n)
{
    __try {
        memcpy(out, reinterpret_cast<const void*>(a), n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
template <class T>
bool rd(uintptr_t a, T& v)
{
    return a > 0x10000 && safe_read(a, &v, sizeof(T));
}
bool site_at(uintptr_t base, const Site& s)
{
    uint8_t b[32] = {};
    return base && s.bytes.size() <= sizeof b && safe_read(base + s.rva, b, s.bytes.size()) && !memcmp(b, s.bytes.data(), s.bytes.size());
}
bool site_ok(const Site& s) { return site_at(g_base, s); }
// A routine whose first bytes are not the build's: is it another mod's jump? Follows the jump (and a few after it) and
// names whose code it ends in: a file's name, or "memory of another mod". "": no jump into code stands there.
std::string detour_of(uintptr_t at)
{
    int hops = 0;
    for (; hops < 4; ++hops) {
        uint8_t b[16] = {};
        uintptr_t to = 0;
        int32_t rel = 0;
        if (!safe_read(at, b, sizeof b))
            return "";
        if (b[0] == 0xE9)  // jmp rel32
            memcpy(&rel, b + 1, 4), to = at + 5 + rel;
        else if (b[0] == 0xFF && b[1] == 0x25) {  // jmp [rip + rel32]
            memcpy(&rel, b + 2, 4);
            if (!rd(at + 6 + rel, to))
                return "";
        } else if ((b[0] == 0x48 && b[1] == 0xB8 && b[10] == 0xFF && b[11] == 0xE0) || (b[0] == 0x49 && b[1] == 0xBB && b[10] == 0x41 && b[11] == 0xFF && b[12] == 0xE3))
            memcpy(&to, b + 2, 8);  // mov rax / r11, address; jmp rax / r11
        else
            break;
        at = to;
    }
    MEMORY_BASIC_INFORMATION m{};
    if (!hops || !VirtualQuery(reinterpret_cast<const void*>(at), &m, sizeof m) || m.State != MEM_COMMIT ||
        !(m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
        return "";
    wchar_t file[MAX_PATH] = {};
    if (m.Type == MEM_IMAGE && GetModuleFileNameW(static_cast<HMODULE>(m.AllocationBase), file, MAX_PATH)) {
        const std::wstring name = std::filesystem::path(file).filename().wstring();
        std::string out;
        for (const wchar_t c : name)
            out += c < 128 ? static_cast<char>(c) : '?';
        return out;
    }
    return "memory of another mod";
}
// The build's own bytes, or another mod's jump in front of them (LarpMoreBetter has a lock of its own there): a call at
// the same place still does the routine's work. Found and first fixed by albert79711 (pull request 2).
bool site_or_jump(uintptr_t base, const Site& s) { return site_at(base, s) || !detour_of(base + s.rva).empty(); }
bool find_image()
{
    uintptr_t cur = 0x10000;
    MEMORY_BASIC_INFORMATION m{};
    while (VirtualQuery(reinterpret_cast<const void*>(cur), &m, sizeof m)) {
        const auto b = reinterpret_cast<uintptr_t>(m.BaseAddress), next = b + m.RegionSize;
        if (m.State == MEM_COMMIT && m.AllocationBase == m.BaseAddress && !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS))) {
            uint16_t mz = 0;
            int32_t at = 0;
            uint32_t pe = 0, size = 0;
            if (rd(b, mz) && mz == 0x5A4D && rd(b + 0x3C, at) && at > 0 && at < 0x1000 && rd(b + at, pe) && pe == 0x4550 && rd(b + at + 80, size) &&
                size > S_MODEL_REQUEST_RELEASE.rva && site_at(b, S_OUTFIT_LOOKUP) && site_or_jump(b, S_LOCK_ENTER) && site_or_jump(b, S_LOCK_LEAVE)) {
                g_base = b;
                logf("game 1.0.2.1 found at %p", reinterpret_cast<void*>(b));
                return true;
            }
        }
        if (next <= cur)
            break;
        cur = next;
    }
    return false;
}

// ---- Natives
namespace nat {
constexpr uint64_t REQUEST_OUTFIT_COLLECTION = 0xF3C87E2F9F2FF6B1ULL;     // () -> u32
constexpr uint64_t COPY_PED_OUTFIT_TO_COLLECTION = 0xB50C7619AE6B8700ULL;  // (Ped, u32) -> b
constexpr uint64_t INSERT_OUTFIT_COLLECTION_ITEM = 0x702229C7017811F7ULL;  // (u32, u64 pair) -> b
constexpr uint64_t RELEASE_OUTFIT_COLLECTION = 0x8D7FC24751107432ULL;      // (u32)
constexpr uint64_t APPLY_INVENTORY_ITEM_TO_PED = 0x33E80177B03DA5B6ULL;    // (Ped, u64, u64, b) -> b
constexpr uint64_t DOES_ENTITY_EXIST = 0xD1F0E9882BD42914ULL;              // (Entity) -> b
constexpr uint64_t GET_IS_LOADING_SCREEN_ACTIVE = 0x6F9A64F38E2B40A7ULL;   // () -> b
constexpr uint64_t IS_SCREEN_FADED_OUT = 0x20D007B80AB8D37FULL;            // () -> b
constexpr uint64_t IS_SAVE_IN_PROGRESS = 0xF5B05E48C919637EULL;            // () -> b
constexpr uint64_t IS_AUTOSAVE_QUEUED = 0x0F62045B14D3B3B1ULL;             // () -> b
constexpr uint64_t IS_CUTSCENE_PLAYING = 0x5729033625EDA6F2ULL;            // () -> b
constexpr uint64_t GET_ENTITY_COORDS = 0x6C660BB25792A0F9ULL;              // (Entity, b) -> Vec3
constexpr uint64_t GET_EQUIPPED_OUTFIT_FOR_PED = 0xC876053467457493ULL;    // (Ped) -> u32
}  // namespace nat
bool call(uint64_t hash, vise::NativeCall& nc) { return g_host.invoke_native(hash, nc) == VISE_OK; }
bool exists(vise::NativeHandle h)
{
    vise::NativeCall nc{};
    nc.push_handle(h);
    return h.valid() && call(nat::DOES_ENTITY_EXIST, nc) && nc.return_bool();
}

// ---- Outfits
constexpr uint32_t RVA_OUTFIT_LOCK = 0x07895AB8, RVA_PLAYER_PED = 0x0AB56E38, RVA_PED_POOL = 0x0ABB6918;
constexpr uint32_t RVA_TYPE3 = 0x0ABC3B18, RVA_TYPE1 = 0x099A9FE8, RVA_TYPE2 = 0x0A95DF30;
constexpr uint32_t OUTFIT_ITEM_COUNT = 76, OUTFIT_ITEMS = 80, OUTFIT_MAX = 255;
constexpr int32_t OWNER_SCRIPT = 6;
constexpr uint32_t DOF_BODY = 0x2DEEFADD, INVALID_MODEL = 0x3FFFFF, NO_COLL = 0xFFFFFFFF;
constexpr uint8_t MODEL_REQUEST_FLAGS_SCRIPT = 6;
constexpr uint16_t MODEL_REQUEST_INDEX_MASK = 0x3FFF;
constexpr uintptr_t RVA_CT_SET = 0x078A94D8, RVA_CATALOGUE = 0x0AB566C0;
constexpr uint64_t CT_WOMEN_LOWER = 0xE70F1EC058679A99ULL;  // the women's lower layer: ours only while Lucia wears a vulva

using GtAlloc = void (*)(uint32_t*, uint8_t*, uint8_t);
using GtOnState = void (*)(uint32_t);
using GtAdd = uint8_t (*)(const uint32_t*, uint32_t, uint8_t, uint8_t);
using GtAddLook = uint8_t (*)(uint32_t, const uint8_t*, uint8_t, uint8_t);
using GtLookup = uintptr_t (*)(uint32_t);
using GtLock = void (*)(uintptr_t);
using GtRecordOf = uintptr_t (*)(const uint8_t*);
using GtMaskOk = uint8_t (*)(uint8_t, uint8_t);
using GtRequest = bool (*)(uint32_t, int32_t, const uint64_t*, const uint64_t*);

// The pieces of an outfit the game asks for: put into an empty state of ours and read back (raw: no C++ objects here).
bool read_raw(const uint8_t* look, Item* out, uint32_t* n)
{
    const auto enter = reinterpret_cast<GtLock>(g_base + S_LOCK_ENTER.rva);
    const auto leave = reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva);
    const auto alloc = reinterpret_cast<GtAlloc>(g_base + S_C_ALLOC.rva);
    const auto release = reinterpret_cast<GtOnState>(g_base + S_C_RELEASE.rva);
    const auto clear = reinterpret_cast<GtOnState>(g_base + S_C_CLEAR.rva);
    const auto add_look = reinterpret_cast<GtAddLook>(g_base + S_C_ADD_LOOK.rva);
    const auto lookup = reinterpret_cast<GtLookup>(g_base + S_OUTFIT_LOOKUP.rva);
    const uintptr_t lock = g_base + RVA_OUTFIT_LOCK;
    volatile bool locked = false;
    volatile uint32_t state = 0;
    *n = 0;
    __try {
        enter(lock);
        locked = true;
        uint32_t s = 0;
        uint8_t reused = 0;
        alloc(&s, &reused, 1);
        bool ok = false;
        if (s && s != 0xFFFFFFFFu && (s & 0xFFFF) != 0xFFFF) {
            state = s;
            clear(s);
            add_look(s, look, 0, 0);
            const uintptr_t e = lookup(s);
            uint32_t cnt = 0;
            uintptr_t pairs = 0;
            if (e > 0x10000 && rd(e + OUTFIT_ITEM_COUNT, cnt) && rd(e + OUTFIT_ITEMS, pairs) && cnt <= OUTFIT_MAX && (cnt == 0 || pairs > 0x10000)) {
                ok = cnt == 0 || safe_read(pairs, out, cnt * sizeof(Item));
                if (ok)
                    *n = cnt;
            }
            clear(s);
            release(s);
            state = 0;
        }
        leave(lock);
        locked = false;
        return ok;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        __try {
            if (state) {
                clear(state);
                release(state);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        if (locked) {
            __try {
                leave(lock);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        *n = 0;
        return false;
    }
}

// An outfit put together by the game's own routines in a state of ours and asked for: its 12 bytes, as the dress
// routine takes them. 1 made, 0 failed, -1 a piece refused (raw).
int make_raw(const Item* items, uint32_t n, uint8_t* look12, uint32_t* state_out, uint32_t* refused_at)
{
    const auto enter = reinterpret_cast<GtLock>(g_base + S_LOCK_ENTER.rva);
    const auto leave = reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva);
    const auto alloc = reinterpret_cast<GtAlloc>(g_base + S_C_ALLOC.rva);
    const auto release = reinterpret_cast<GtOnState>(g_base + S_C_RELEASE.rva);
    const auto clear = reinterpret_cast<GtOnState>(g_base + S_C_CLEAR.rva);
    const auto add = reinterpret_cast<GtAdd>(g_base + S_C_ADD.rva);
    const auto lookup = reinterpret_cast<GtLookup>(g_base + S_OUTFIT_LOOKUP.rva);
    const auto request = reinterpret_cast<GtRequest>(g_base + S_OUTFIT_REQUEST.rva);
    const uintptr_t lock = g_base + RVA_OUTFIT_LOCK;
    volatile bool locked = false;
    volatile uint32_t state = 0;
    *state_out = 0;
    __try {
        enter(lock);
        locked = true;
        uint32_t s = 0;
        uint8_t reused = 0;
        alloc(&s, &reused, 1);
        if (!s || s == 0xFFFFFFFFu || (s & 0xFFFF) == 0xFFFF) {
            leave(lock);
            locked = false;
            return 0;
        }
        state = s;
        clear(s);
        for (uint32_t i = 0; i < n; ++i) {
            const uint32_t pair[2] = {items[i].h, items[i].v};
            if (!add(pair, s, 0, 0)) {
                *refused_at = i;
                clear(s);
                release(s);
                state = 0;
                leave(lock);
                locked = false;
                return -1;
            }
        }
        leave(lock);
        locked = false;
        // the game's own request routine: works the outfit out, makes its record and asks for its files
        const uint64_t done[4] = {}, failed[4] = {};
        if (!request(s, OWNER_SCRIPT, done, failed)) {
            enter(lock);
            locked = true;
            clear(s);
            release(s);
            state = 0;
            leave(lock);
            locked = false;
            return 0;
        }
        enter(lock);
        locked = true;
        const uintptr_t e = lookup(s);
        const bool got = e > 0x10000 && safe_read(e, look12, 12);
        leave(lock);
        locked = false;
        if (!got) {
            enter(lock);
            locked = true;
            clear(s);
            release(s);
            state = 0;
            leave(lock);
            locked = false;
            return 0;
        }
        *state_out = s;
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (!locked) {
            __try {
                enter(lock);
                locked = true;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        __try {
            if (state) {
                clear(state);
                release(state);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        if (locked) {
            __try {
                leave(lock);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        *state_out = 0;
        return 0;
    }
}

// Does the game know every one of these pieces right now? Asked the way it refuses them: each put into an empty state of
// ours, nothing requested. -1 all known, else the place of the first it refuses; -2 cannot tell.
int refused_raw(const Item* items, uint32_t n)
{
    const auto enter = reinterpret_cast<GtLock>(g_base + S_LOCK_ENTER.rva);
    const auto leave = reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva);
    const auto alloc = reinterpret_cast<GtAlloc>(g_base + S_C_ALLOC.rva);
    const auto release = reinterpret_cast<GtOnState>(g_base + S_C_RELEASE.rva);
    const auto clear = reinterpret_cast<GtOnState>(g_base + S_C_CLEAR.rva);
    const auto add = reinterpret_cast<GtAdd>(g_base + S_C_ADD.rva);
    const uintptr_t lock = g_base + RVA_OUTFIT_LOCK;
    volatile bool locked = false;
    volatile uint32_t state = 0;
    int bad = -2;
    __try {
        enter(lock);
        locked = true;
        uint32_t s = 0;
        uint8_t reused = 0;
        alloc(&s, &reused, 1);
        if (s && s != 0xFFFFFFFFu && (s & 0xFFFF) != 0xFFFF) {
            state = s;
            clear(s);
            bad = -1;
            for (uint32_t i = 0; i < n && bad < 0; ++i) {
                const uint32_t pair[2] = {items[i].h, items[i].v};
                if (!add(pair, s, 0, 0))
                    bad = static_cast<int>(i);
            }
            clear(s);
            release(s);
            state = 0;
        }
        leave(lock);
        locked = false;
        return bad;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        __try {
            if (state) {
                clear(state);
                release(state);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        if (locked) {
            __try {
                leave(lock);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        return -2;
    }
}
bool state_look(uint32_t s, uint8_t* look12)  // the 12 bytes of the outfit in this state
{
    const uintptr_t lock = g_base + RVA_OUTFIT_LOCK;
    volatile bool locked = false;
    __try {
        reinterpret_cast<GtLock>(g_base + S_LOCK_ENTER.rva)(lock);
        locked = true;
        const uintptr_t e = reinterpret_cast<GtLookup>(g_base + S_OUTFIT_LOOKUP.rva)(s);
        const bool ok = e > 0x10000 && safe_read(e, look12, 12);
        reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva)(lock);
        locked = false;
        return ok;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (locked) {
            __try {
                reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva)(lock);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        return false;
    }
}
// Is it still that outfit? A load empties the game's states and gives their places to others.
bool state_is(uint32_t s, const uint8_t* look12)
{
    uint8_t now[12] = {};
    return state_look(s, now) && !memcmp(now, look12, 12);
}

void release_raw(uint32_t s)
{
    const auto enter = reinterpret_cast<GtLock>(g_base + S_LOCK_ENTER.rva);
    const auto leave = reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva);
    const auto release = reinterpret_cast<GtOnState>(g_base + S_C_RELEASE.rva);
    const auto clear = reinterpret_cast<GtOnState>(g_base + S_C_CLEAR.rva);
    const uintptr_t lock = g_base + RVA_OUTFIT_LOCK;
    volatile bool locked = false;
    __try {
        enter(lock);
        locked = true;
        clear(s);
        release(s);
        leave(lock);
        locked = false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (locked) {
            __try {
                leave(lock);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
    }
}

// The dress routine's own first checks, made on our outfit before it is handed over: 1 fits, 0 no record, -1 its files
// are still loading, -2 not this caller's token (token null: not asked), -3 fault.
int fits_raw(const uint8_t* look12, const uint64_t* token)
{
    __try {
        const uintptr_t rec = reinterpret_cast<GtRecordOf>(g_base + S_RECORD_OF.rva)(look12);
        uint8_t loaded = 0;
        uint64_t tok = 0;
        if (rec < 0x10000 || !rd(rec + 0x39, loaded) || !rd(rec + 0x3D8, tok))
            return 0;
        if (!(reinterpret_cast<GtMaskOk>(g_base + S_MASK_OK.rva)(loaded, look12[10]) & 1))
            return -1;
        return token && tok != *token ? -2 : 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -3;
    }
}
bool request_raw(uint32_t c)
{
    const uint64_t done[4] = {}, failed[4] = {};
    return reinterpret_cast<GtRequest>(g_base + S_OUTFIT_REQUEST.rva)(c, OWNER_SCRIPT, done, failed);
}

// Some pieces carry a tag that must be on, or the game leaves them out of an outfit.
std::vector<uint64_t> g_tags;
bool g_lower_tag = false;  // CT_WOMEN_LOWER switched on by us (the game's own say when it was on already)
bool g_nude_bare = false;  // Jason stands there nude now (soulswapper.cpp, look_at)
std::vector<uint64_t> g_man_tags;  // of a man's lower piece, switched on by us: only while Jason stands there nude
bool tag_on(uint64_t tag)
{
    uint32_t n = 0;
    uintptr_t data = 0;
    if (!rd(g_base + RVA_CT_SET + 4, n) || n > 4096 || (n && !rd(g_base + RVA_CT_SET + 8, data)))
        return true;  // cannot tell: leave it
    for (uint32_t i = 0; i < n; ++i) {
        uint64_t t = 0;
        if (!rd(data + size_t(i) * 8, t) || t == tag)
            return true;
    }
    return false;
}
void tag_allow(uint32_t h, uint32_t v)
{
    const uintptr_t e = reinterpret_cast<uintptr_t (*)(uint32_t, uint32_t, uint32_t)>(g_base + S_CT_PIECE.rva)(h, v, 0);
    uint64_t tag = 0;
    if (!rd(e + 8, tag) || !tag || tag_on(tag) || (tag == CT_WOMEN_LOWER && (g_lower_tag || !rule::lower_piece(h))))
        return;
    if (rule::man_piece(h) && !g_nude_bare)  // the game's own say but in Jason's nude view
        return;
    reinterpret_cast<void (*)(uint64_t)>(g_base + S_CT_ENABLE.rva)(tag);
    if (rule::man_piece(h)) {  // "all pieces on all people", like the women's lower layer: ours only while he is bare there
        g_man_tags.push_back(tag);
        logf("piece %08x needs tag %016llx: on while he is bare there", h, static_cast<unsigned long long>(tag));
        return;
    }
    if (tag == CT_WOMEN_LOWER) {
        g_lower_tag = true;
        logf("piece %08x needs the women's lower layer: on while she wears it", h);
        return;
    }
    if (std::find(g_tags.begin(), g_tags.end(), tag) == g_tags.end()) {
        g_tags.push_back(tag);
        logf("piece %08x needs tag %016llx: on", h, static_cast<unsigned long long>(tag));
    }
}
void lower_tag_off()
{
    if (g_lower_tag && tag_on(CT_WOMEN_LOWER))
        reinterpret_cast<void (*)(uint64_t)>(g_base + S_CT_DISABLE.rva)(CT_WOMEN_LOWER);
    g_lower_tag = false;
}
void man_tags_off()
{
    for (const uint64_t t : g_man_tags)
        if (tag_on(t))
            reinterpret_cast<void (*)(uint64_t)>(g_base + S_CT_DISABLE.rva)(t);
    g_man_tags.clear();
}
void tags_off()
{
    lower_tag_off();
    man_tags_off();
    for (const uint64_t t : g_tags)
        if (tag_on(t))
            reinterpret_cast<void (*)(uint64_t)>(g_base + S_CT_DISABLE.rva)(t);
    g_tags.clear();
}

// The style of the first worn piece whose item hash is in `items`, read live from MetaPed, or 0 if none is worn.
uint32_t ped_item_style_in(uintptr_t ped, const std::unordered_set<uint32_t>& items)
{
    uint32_t style = 0;
    __try {
        uint32_t ecs = 0;
        if (!ped || !rd(ped + 0x9C, ecs) || !ecs)
            return 0;
        const auto meta = reinterpret_cast<uintptr_t (*)(uint32_t)>(g_base + 0xFE83B0)(ecs);
        uint32_t count = 0;
        if (!meta || !rd(meta + 0x160, count) || count > 512)
            return 0;
        for (uint32_t i = 0; i < count; ++i) {
            uintptr_t block = 0;
            if (!rd(meta + 0x168 + size_t(i / 3) * 8, block) || !block)
                continue;
            const uintptr_t at = block + size_t(i % 3) * 0x28;
            uintptr_t kit = 0, record = 0;
            uint32_t item = 0, st = 0;
            if (!rd(at, kit) || !kit || !rd(kit + 0x50, item) || !items.count(item) || !rd(at + 8, record) || !record)
                continue;
            uint32_t ri = 0;
            if (rd(record, ri) && ri == item && rd(record + 4, st) && st)
                return st;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return style;
}
bool coll_valid(uint32_t c) { return (c & 0xFFFF) != 0xFFFF; }
uint32_t coll_new()
{
    vise::NativeCall nc{};
    return call(nat::REQUEST_OUTFIT_COLLECTION, nc) ? static_cast<uint32_t>(nc.return_u64()) : NO_COLL;
}
void coll_release(uint32_t c)
{
    if (!coll_valid(c))
        return;
    vise::NativeCall nc{};
    nc.push_u32(c);
    call(nat::RELEASE_OUTFIT_COLLECTION, nc);
}
bool coll_insert(uint32_t c, const Item& i)
{
    tag_allow(i.h, i.v);
    vise::NativeCall nc{};
    nc.push_u32(c);
    nc.push_u64((static_cast<uint64_t>(i.v) << 32) | i.h);
    return call(nat::INSERT_OUTFIT_COLLECTION_ITEM, nc) && nc.return_bool();
}
Row coll_items(uint32_t c)
{
    const auto enter = reinterpret_cast<GtLock>(g_base + S_LOCK_ENTER.rva), leave = reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva);
    const auto lookup = reinterpret_cast<GtLookup>(g_base + S_OUTFIT_LOOKUP.rva);
    Row out(OUTFIT_MAX);
    uint32_t n = 0;
    uintptr_t p = 0;
    enter(g_base + RVA_OUTFIT_LOCK);
    const uintptr_t e = lookup(c);
    const bool ok = rd(e + OUTFIT_ITEM_COUNT, n) && rd(e + OUTFIT_ITEMS, p) && n <= OUTFIT_MAX && p > 0x10000 && safe_read(p, out.data(), n * sizeof(Item));
    leave(g_base + RVA_OUTFIT_LOCK);
    out.resize(ok ? n : 0);
    return out;
}
Row capture(vise::NativeHandle ped)  // what she wears
{
    const uint32_t c = coll_new();
    if (!coll_valid(c))
        return {};
    Row out;
    vise::NativeCall nc{};
    nc.push_handle(ped);
    nc.push_u32(c);
    if (call(nat::COPY_PED_OUTFIT_TO_COLLECTION, nc) && nc.return_bool())
        out = coll_items(c);
    coll_release(c);
    return out;
}
// Hair, colours, makeup, nails, tattoos and clothing no table has a name for: known by their place in the game's catalogue.
void read_places(rule::Kinds& kinds)
{
    static uint32_t at = 0;
    static uintptr_t from = 0;
    static bool done = false;
    if (done)
        return;
    uintptr_t cat = 0, dense = 0, groups = 0;
    uint32_t count = 0, n = 0;
    uint8_t ready = 0;
    if (!rd(g_base + RVA_CATALOGUE, cat) || !rd(cat + 0x0C, count) || !rd(cat + 0x10, dense) || !rd(cat + 0x18, n) || !rd(cat + 0x20, groups) || !rd(cat + 0x28, ready) ||
        ready != 1 || !dense || !groups || !n || n > 200000 || !count || count > 1000000)
        return;
    if (from != groups)
        from = groups, at = 0;
    uint8_t g[0xD0];
    for (int budget = 200; budget > 0 && at < n; --budget, ++at) {
        if (!safe_read(groups + size_t(at) * 0xD0, g, sizeof g))
            continue;
        for (int k = 0; k < 16; ++k) {
            uint32_t h = 0, idx = 0, place = 0;
            memcpy(&h, g + 0x10 + k * 12, 4), memcpy(&idx, g + 0x14 + k * 12, 4);
            if (g[k] >= 0x80 || !h || idx >= count || !rd(dense + size_t(idx) * 0x58 + 0x18, place))
                continue;
            if (place == 0xd49a5421u && !rule::clothing(h))
                kinds.eyewear.insert(h);
            if (rule::headwear_place(place) && !rule::clothing(h))
                kinds.headwear.insert(h);
            if (place == 0xea24b45e && !rule::clothing(h)) {
                kinds.eyes.insert(h);  // eye/face looks: a mod's eye colours are these
                kinds.clothes.erase(h);
            }
            for (const auto& p : LOOK_PLACES)
                if (p.place == place && !rule::clothing(h)) {
                    // a remembered entry may have an old nail kind: the game's place now says which it is
                    if (kinds.live.count(h))
                        kinds.live[h] = p.kind;
                    else if (kinds.of(h) < 0)
                        kinds.live[h] = p.kind;
                    kinds.clothes.erase(h);
                }
            if (rule::tattoo_place(place) && !rule::clothing(h)) {
                if (kinds.live.count(h))
                    kinds.live[h] = 20;
                else if (kinds.of(h) < 0)
                    kinds.live[h] = 20;  // a mod's tattoo, or one the tables do not have
                kinds.clothes.erase(h);
            }
            if (!rule::clothing(h) && !kinds.eyes.count(h) && kinds.of(h) < 0 && !rule::look_place(place) && !rule::tattoo_place(place) &&
                rule::place_kind(place) == 3 && !rule::anatomy_piece(h) && !rule::in(tables::HEADS, h) && !rule::in(tables::BODY_MESHES, h) &&
                !rule::in(tables::CHILD, h))
                kinds.clothes.insert(h);
        }
    }
    if (at >= n)
        done = true, logf("the game's catalogue read: %zu more hair, colour, makeup, nail and tattoo pieces, %zu clothing pieces known", kinds.live.size(), kinds.clothes.size());
}

// ---- Models
struct alignas(16) IdOut {
    uint32_t v[4];
};
struct alignas(16) Zero16 {
    uint8_t b[16];
};
uint32_t model_id_of(uint64_t hash)
{
    auto f = reinterpret_cast<uintptr_t (*)(uint64_t, uint32_t*, uint8_t)>(g_base + S_ARCHETYPE_FROM_HASH.rva);
    uint32_t id = INVALID_MODEL;
    const uintptr_t arch = f(hash, &id, 0);
    if (!arch || (id & INVALID_MODEL) == INVALID_MODEL)
        return INVALID_MODEL;
    return id;
}
bool model_outfit_id(uint32_t model_id, uint32_t outfit, IdOut& out)
{
    auto f = reinterpret_cast<uintptr_t (*)(IdOut*, uint32_t, uint32_t)>(g_base + S_PED_OUTFIT_ID.rva);
    out = {};
    f(&out, model_id, outfit);
    return out.v[0] != 0;
}
uint16_t request_model_wearing(uint32_t model_id, const IdOut& outfit)
{
    auto f = reinterpret_cast<void (*)(uint16_t*, const uint32_t*, const IdOut*, const uint32_t*, uint8_t, uint8_t, uint8_t, const Zero16*)>(
        g_base + S_MODEL_REQUEST.rva);
    uint16_t word = 0;
    const uint32_t zero = 0;
    const Zero16 extra{};
    IdOut o = outfit;
    o.v[3] = 0;
    f(&word, &model_id, &o, &zero, MODEL_REQUEST_FLAGS_SCRIPT, 1, 1, &extra);
    return word;
}
bool model_outfit_loaded(uint32_t model_id, const IdOut& outfit)
{
    if (!outfit.v[0])
        return false;
    auto f = reinterpret_cast<uint8_t (*)(uint32_t, const IdOut*, uint32_t)>(g_base + S_PED_OUTFIT_LOADED.rva);
    IdOut o = outfit;
    o.v[3] = 0;
    return f(model_id, &o, 0) != 0;
}
uint32_t first_outfit(uint64_t model, uint32_t like)  // that outfit of the model's, or its first; 0: none known
{
    const uintptr_t list = reinterpret_cast<uintptr_t (*)(uint64_t)>(g_base + S_PED_OUTFIT_LIST.rva)(model);
    uint32_t n = 0, first = 0, h = 0;
    uintptr_t data = 0;
    if (!list || !rd(list + 4, n) || !rd(list + 8, data) || !data || n > 1024)
        return 0;
    for (uint32_t i = 0; i < n && rd(data + 0x20 * size_t(i), h); ++i) {
        if (h == like)
            return h;
        first = first ? first : h;
    }
    return first;
}
void release_model(uint16_t& word)
{
    if (word)
        reinterpret_cast<void (*)(uint16_t*)>(g_base + S_MODEL_REQUEST_RELEASE.rva)(&word);
    word = 0;
}

// ---- People
constexpr uint64_t LUCIA_MODEL = 0x6B13B6B43F959856ull;  // the story's
uintptr_t g_lucia[2] = {};  // her model records: the story's, and "player_lucia"
uintptr_t g_jason[2] = {};  // ... and his
int g_side = 0;             // whom the mod is at work on: 0 Lucia, 1 Jason (both.hpp)
bool find_lucia()
{
    const auto arch = reinterpret_cast<uintptr_t (*)(uint64_t, uint32_t*, uint8_t)>(g_base + S_ARCHETYPE_FROM_HASH.rva);
    uint32_t id = 0;
    g_lucia[1] = arch(vise::game::model_hash64("player_lucia"), &id, 0);
    g_lucia[0] = arch(LUCIA_MODEL, &id, 0);
    g_jason[1] = arch(vise::game::model_hash64(JASON_WHO.player), &id, 0);
    g_jason[0] = arch(JASON_WHO.model, &id, 0);
    return g_lucia[0] != 0;
}
int side_of(uintptr_t ped)  // 0 Lucia, 1 Jason, -1 somebody else
{
    uintptr_t a = 0;
    if (!rd(ped + 0x20, a) || !a)
        return -1;
    return a == g_lucia[0] || a == g_lucia[1] ? 0 : a == g_jason[0] || a == g_jason[1] ? 1 : -1;
}
bool is_lucia(uintptr_t ped) { return side_of(ped) == 0; }
bool is_mine(uintptr_t ped) { return side_of(ped) == g_side; }
uintptr_t player_ptr()
{
    uintptr_t p = 0;
    rd(g_base + RVA_PLAYER_PED, p);
    return p;
}
struct RawPool {
    uintptr_t storage;
    uint32_t stride;
    uint32_t capacity;
    uint32_t used;
    uint32_t reserved;
    uintptr_t pages;
    uint64_t free_head;
    uintptr_t slots;
    uint32_t mask;
    uint32_t padding;
};
static_assert(sizeof(RawPool) == 0x38);
// A person in a used slot of the game's ped pool, found with memory reads only: one the game has let go of is never
// handed to its routines.
bool ped_live(uintptr_t ped)
{
    uintptr_t pp = 0;
    RawPool raw{};
    if (!ped || !rd(g_base + RVA_PED_POOL, pp) || pp < 0x10000 || !rd(pp, raw) || raw.storage < 0x10000 || raw.slots < 0x10000 || raw.stride < 0x40 ||
        raw.stride > 0x4000 || !raw.capacity || raw.capacity > 16384 || !raw.mask)
        return false;
    if (ped < raw.storage || ped >= raw.storage + static_cast<uintptr_t>(raw.capacity) * raw.stride || (ped - raw.storage) % raw.stride)
        return false;
    uint32_t st = 0;
    return rd(raw.slots + (ped - raw.storage) / raw.stride * 4, st) && (st & raw.mask) == raw.mask;
}
// Who is in the world, each with the state of the slot: it counts up whenever the slot goes to somebody else. The game fills
// a slot again within a moment (to make room for a person we ask for it sends one away, and ours gets that very slot).
struct InSlot {
    uintptr_t ped;
    uint32_t state;
    bool operator==(const InSlot&) const = default;
};
std::vector<InSlot> ped_slots()
{
    std::vector<InSlot> out;
    uintptr_t pp = 0;
    RawPool raw{};
    if (!rd(g_base + RVA_PED_POOL, pp) || !rd(pp, raw) || raw.storage < 0x10000 || raw.slots < 0x10000 || raw.stride < 0x40 || raw.stride > 0x4000 || !raw.capacity ||
        raw.capacity > 16384 || !raw.mask)
        return out;
    std::vector<uint32_t> st(raw.capacity);
    if (!safe_read(raw.slots, st.data(), st.size() * 4))
        return out;
    for (size_t i = 0; i < st.size(); ++i)
        if ((st[i] & raw.mask) == raw.mask)
            out.push_back({raw.storage + i * raw.stride, st[i]});
    return out;
}
std::vector<uintptr_t> live_peds()
{
    std::vector<uintptr_t> out;
    for (const InSlot& s : ped_slots())
        out.push_back(s.ped);
    return out;
}
std::vector<uintptr_t> came_since(const std::vector<InSlot>& before)
{
    std::vector<uintptr_t> out;
    for (const InSlot& s : ped_slots())
        if (std::find(before.begin(), before.end(), s) == before.end())
            out.push_back(s.ped);
    return out;
}
vise::NativeHandle entity_guid(uintptr_t ent)
{
    alignas(16) vise::NativeHandle out{};
    __try {
        reinterpret_cast<void (*)(void*, vise::NativeHandle*, int)>(g_base + S_ENTITY_TO_GUID.rva)(reinterpret_cast<void*>(ent), &out, 2);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return {};
    }
    return out;
}

// ---- Body controls
struct Dof {
    uint32_t id;
    float value;
    bool has;
};
uintptr_t slot_of(uintptr_t obj, size_t t)
{
    for (int k = 0; k < 6; ++k) {
        uint8_t s = 0;
        if (!rd(obj + 0x18 + t * 6 + k, s))
            return 0;
        if (s != 0x1E) {
            uintptr_t v = 0;
            if (rd(obj + 0xA0 + size_t(s) * 8, v) && v)
                return v;
            return 0;
        }
    }
    return 0;
}
uintptr_t store_of(uintptr_t ped)
{
    if (!ped)
        return 0;
    uint32_t eid = 0;
    if (!rd(ped + 0x9C, eid))
        return 0;
    auto from_id = reinterpret_cast<uintptr_t (*)(uint32_t)>(g_base + S_ENTITY_FROM_ID.rva);
    const uintptr_t ent = from_id(eid);
    if (!ent)
        return 0;
    uint8_t t3 = 0, t1 = 0, t2 = 0;
    if (!rd(g_base + RVA_TYPE3, t3) || !rd(g_base + RVA_TYPE1, t1) || !rd(g_base + RVA_TYPE2, t2))
        return 0;
    const uintptr_t x = slot_of(ent, t3);
    uintptr_t obj = 0;
    if (!x || !rd(x + 8, obj) || !obj)
        return 0;
    const uintptr_t a = slot_of(obj, t1);
    uintptr_t c = 0;
    if (!a || !rd(a + 0x18, c) || !c)
        return 0;
    uint8_t i = 0xFF;
    if (!rd(c + 0xC0 + t2, i) || i == 0xFF)
        return 0;
    uintptr_t s = 0;
    if (!rd(c + 0x10 + size_t(i) * 8, s))
        return 0;
    return s;
}
std::vector<Dof> controls_of(uintptr_t s)
{
    std::vector<Dof> out;
    uintptr_t list = 0, frame = 0;
    uint32_t n = 0;
    if (!rd(s + 0x20, list) || !rd(s + 0x50, n) || !n || n > 50000)
        return out;
    rd(s + 0x68, frame);
    static std::vector<uint8_t> raw;  // (the tick only)
    raw.resize(size_t(n) * 12);
    if (!safe_read(list, raw.data(), raw.size()))
        return out;
    for (uint32_t k = 0; k < n; ++k) {
        uint32_t id = 0, type = 0;
        uint16_t slot = 0;
        memcpy(&id, &raw[k * 12], 4), memcpy(&type, &raw[k * 12 + 4], 4), memcpy(&slot, &raw[k * 12 + 10], 2);
        if (type != DOF_BODY)
            continue;
        Dof d{id, 0.f, false};
        d.has = frame && rd(frame + size_t(slot) * 4, d.value) && std::isfinite(d.value);
        if (!d.has)
            d.value = 0.f;
        out.push_back(d);
    }
    return out;
}
void set_param(uintptr_t s, uint32_t id, float v) { reinterpret_cast<void (*)(uintptr_t, uint32_t, float)>(g_base + S_SET_FLOAT_PARAM.rva)(s, id, v); }
