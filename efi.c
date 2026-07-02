/* JOS - a tiny shell running as a UEFI application.
 * No kernel: builtins run directly on firmware services.
 * Builtins: help echo clear ver ls cat mem cpu date reboot snake, gfx <mode>. */

typedef unsigned short     CHAR16;
typedef unsigned int       UINT32;
typedef int                INT32;
typedef unsigned long long UINT64;
typedef long long          INT64;
typedef unsigned long long UINTN;
typedef unsigned char      BOOLEAN;
typedef unsigned short     UINT16;
typedef void  *EFI_HANDLE;
typedef UINTN  EFI_STATUS;

#define EFI_SUCCESS 0
#define EFI_RESET_COLD 0

#define SCAN_UP 0x01
#define SCAN_DOWN 0x02
#define SCAN_RIGHT 0x03
#define SCAN_LEFT 0x04
#define SCAN_F1 0x0B
#define SCAN_ESC 0x17

/* --- Simple Text Output Protocol --- */
typedef struct { INT32 MaxMode, Mode, Attribute, CursorColumn, CursorRow;
                 BOOLEAN CursorVisible; } SIMPLE_TEXT_OUTPUT_MODE;
struct _OUT;
typedef EFI_STATUS (*FN_RESET)  (struct _OUT *, BOOLEAN);
typedef EFI_STATUS (*FN_STRING) (struct _OUT *, CHAR16 *);
typedef EFI_STATUS (*FN_TEST)   (struct _OUT *, CHAR16 *);
typedef EFI_STATUS (*FN_QUERY)  (struct _OUT *, UINTN, UINTN *, UINTN *);
typedef EFI_STATUS (*FN_SETMODE)(struct _OUT *, UINTN);
typedef EFI_STATUS (*FN_ATTR)   (struct _OUT *, UINTN);
typedef EFI_STATUS (*FN_CLEAR)  (struct _OUT *);
typedef EFI_STATUS (*FN_CURSOR) (struct _OUT *, UINTN, UINTN);
typedef EFI_STATUS (*FN_ENABLE) (struct _OUT *, BOOLEAN);
typedef struct _OUT {
    FN_RESET Reset; FN_STRING OutputString; FN_TEST TestString;
    FN_QUERY QueryMode; FN_SETMODE SetMode; FN_ATTR SetAttribute;
    FN_CLEAR ClearScreen; FN_CURSOR SetCursorPosition; FN_ENABLE EnableCursor;
    SIMPLE_TEXT_OUTPUT_MODE *Mode;
} EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

/* --- Simple Text Input Protocol --- */
typedef struct { UINT16 ScanCode; CHAR16 UnicodeChar; } EFI_INPUT_KEY;
struct _IN;
typedef EFI_STATUS (*FN_IRESET)(struct _IN *, BOOLEAN);
typedef EFI_STATUS (*FN_RDKEY) (struct _IN *, EFI_INPUT_KEY *);
typedef struct _IN {
    FN_IRESET Reset; FN_RDKEY ReadKeyStroke; void *WaitForKey;
} EFI_SIMPLE_TEXT_INPUT_PROTOCOL;

/* --- Runtime Services (GetTime @24, ResetSystem @104) --- */
typedef struct { UINT16 Year; unsigned char Month, Day, Hour, Minute, Second, Pad1;
                 UINT32 Nanosecond; short TimeZone; unsigned char Daylight, Pad2; } EFI_TIME;
typedef EFI_STATUS (*FN_GETTIME)(EFI_TIME *, void *);
typedef void (*FN_RESET_SYSTEM)(UINTN, EFI_STATUS, UINTN, void *);
typedef struct {
    char _hdr[24];
    FN_GETTIME GetTime;        /* offset 24 */
    char _fns[72];             /* SetTime..GetNextHighMonotonicCount */
    FN_RESET_SYSTEM ResetSystem; /* offset 104 */
} EFI_RUNTIME_SERVICES;

/* --- Boot Services (GetMemoryMap @56, HandleProtocol @152, Stall @248, LocateProtocol @320) --- */
typedef EFI_STATUS (*FN_GETMMAP)(UINTN*, void*, UINTN*, UINTN*, UINT32*);
typedef EFI_STATUS (*FN_ALLOCATEPOOL)(UINT32, UINTN, void**);
typedef EFI_STATUS (*FN_FREEPOOL)(void*);
typedef EFI_STATUS (*FN_HANDLEPROTO)(EFI_HANDLE, void*, void**);
typedef EFI_STATUS (*FN_LOADIMAGE)(BOOLEAN, EFI_HANDLE, void *, void *, UINTN, EFI_HANDLE *);
typedef EFI_STATUS (*FN_STARTIMAGE)(EFI_HANDLE, UINTN *, CHAR16 **);
typedef EFI_STATUS (*FN_STALL)(UINTN);
typedef EFI_STATUS (*FN_OPENPROTOCOL)(EFI_HANDLE, void *, void **, EFI_HANDLE, EFI_HANDLE, UINT32);
typedef EFI_STATUS (*FN_LOCATEHANDLEBUFFER)(UINT32, void *, void *, UINTN *, EFI_HANDLE **);
typedef EFI_STATUS (*FN_LOCATEPROTO)(void *, void *, void **);
typedef struct {
    char _hdr[24];
    char _p1[32];
    FN_GETMMAP     GetMemoryMap;   /* 56 */
    FN_ALLOCATEPOOL AllocatePool;  /* 64 */
    FN_FREEPOOL     FreePool;      /* 72 */
    char _p2[72];
    FN_HANDLEPROTO HandleProtocol; /* 152 */
    char _pa[40];
    FN_LOADIMAGE   LoadImage;      /* 200 */
    FN_STARTIMAGE  StartImage;     /* 208 */
    char _pb[32];
    FN_STALL       Stall;          /* 248 */
    char _p3b1[24];
    FN_OPENPROTOCOL OpenProtocol;  /* 280 */
    char _p3b2[24];
    FN_LOCATEHANDLEBUFFER LocateHandleBuffer; /* 312 */
    FN_LOCATEPROTO LocateProtocol; /* 320 */
} EFI_BOOT_SERVICES;

typedef struct { UINT32 a; UINT16 b; UINT16 c; unsigned char d[8]; } EFI_GUID;

typedef struct {
    char _hdr[24];
    CHAR16     *FirmwareVendor;
    UINT32      FirmwareRevision;
    EFI_HANDLE  ConsoleInHandle;
    EFI_SIMPLE_TEXT_INPUT_PROTOCOL  *ConIn;
    EFI_HANDLE  ConsoleOutHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;
    EFI_HANDLE  StandardErrorHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *StdErr;
    EFI_RUNTIME_SERVICES *RuntimeServices;
    EFI_BOOT_SERVICES    *BootServices;
    UINTN       NumberOfTableEntries;
    struct { EFI_GUID VendorGuid; void *VendorTable; } *ConfigurationTable;
} EFI_SYSTEM_TABLE;

/* --- GUIDs + protocols --- */
static EFI_GUID LOADED_IMAGE_GUID = {0x5B1B31A1,0x9562,0x11d2,{0x8E,0x3F,0x00,0xA0,0xC9,0x69,0x72,0x3B}};
static EFI_GUID FS_GUID           = {0x964e5b22,0x6459,0x11d2,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}};
static EFI_GUID GOP_GUID          = {0x9042a9de,0x23dc,0x4a38,{0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a}};
static EFI_GUID SMBIOS_TABLE_GUID = {0xeb9d2d31,0x2d88,0x11d3,{0x9a,0x16,0x0,0x90,0x27,0x3f,0xc1,0x4d}};
static EFI_GUID SMBIOS3_TABLE_GUID= {0xf2fd1544,0x9794,0x4a2c,{0x99,0x2e,0xe5,0xbb,0xcf,0x20,0xe3,0x94}};
static EFI_GUID PTR_GUID          = {0x31878c87,0x0b75,0x11d5,{0x9a,0x4f,0x00,0x90,0x27,0x3f,0xc1,0x4d}};

typedef struct { UINT32 Revision; char _pad[4]; EFI_HANDLE ParentHandle; void *SystemTable; EFI_HANDLE DeviceHandle; } EFI_LOADED_IMAGE;
struct _FILE;
typedef EFI_STATUS (*FN_OPEN) (struct _FILE *, struct _FILE **, CHAR16 *, UINT64, UINT64);
typedef EFI_STATUS (*FN_FCLOSE)(struct _FILE *);
typedef EFI_STATUS (*FN_FDEL) (struct _FILE *);
typedef EFI_STATUS (*FN_FREAD)(struct _FILE *, UINTN *, void *);
typedef EFI_STATUS (*FN_FWRITE)(struct _FILE *, UINTN *, void *);
typedef struct _FILE {
    UINT64 Revision; FN_OPEN Open; FN_FCLOSE Close; FN_FDEL Delete;
    FN_FREAD Read; FN_FWRITE Write;
} EFI_FILE_PROTOCOL;
#define FILE_MODE_RWC 0x8000000000000003ULL   /* CREATE | READ | WRITE */
#define FILE_MODE_RW  0x0000000000000003ULL
struct _SFS;
typedef EFI_STATUS (*FN_OPENVOL)(struct _SFS *, EFI_FILE_PROTOCOL **);
typedef struct _SFS { UINT64 Revision; FN_OPENVOL OpenVolume; } EFI_SIMPLE_FS;

/* --- Graphics Output Protocol --- */
typedef struct {
    UINT32 Version, HorizontalResolution, VerticalResolution, PixelFormat;
    UINT32 PixelInformation[4];
    UINT32 PixelsPerScanLine;
} GOP_MODE_INFO;
typedef struct {
    UINT32 MaxMode, Mode;
    GOP_MODE_INFO *Info;
    UINTN SizeOfInfo;
    UINT64 FrameBufferBase;
    UINTN FrameBufferSize;
} GOP_MODE;
typedef struct { void *QueryMode, *SetMode, *Blt; GOP_MODE *Mode; } EFI_GOP;

typedef struct {
    UINT64 ResolutionX;
    UINT64 ResolutionY;
    UINT64 ResolutionZ;
    BOOLEAN LeftButton;
    BOOLEAN RightButton;
} EFI_SIMPLE_POINTER_MODE;

typedef struct {
    INT32 RelativeMovementX;
    INT32 RelativeMovementY;
    INT32 RelativeMovementZ;
    BOOLEAN LeftButton;
    BOOLEAN RightButton;
} EFI_SIMPLE_POINTER_STATE;

struct _PTR;
typedef EFI_STATUS (*FN_PTR_RESET)(struct _PTR *, BOOLEAN);
typedef EFI_STATUS (*FN_PTR_GETSTATE)(struct _PTR *, EFI_SIMPLE_POINTER_STATE *);
typedef struct _PTR {
    FN_PTR_RESET Reset;
    FN_PTR_GETSTATE GetState;
    void *WaitForInput;
    EFI_SIMPLE_POINTER_MODE *Mode;
} EFI_SIMPLE_POINTER_PROTOCOL;

static UINTN ATTR = 0x0A;
#define LINE_MAX 128
#define HIST_MAX 8

static EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *o;
static EFI_SIMPLE_TEXT_INPUT_PROTOCOL  *in;
static EFI_RUNTIME_SERVICES *rt;
static EFI_BOOT_SERVICES    *bs;
static EFI_HANDLE image;
static CHAR16 *fw_vendor;
static EFI_SYSTEM_TABLE *systab;
static CHAR16 cwd[256];          /* current dir path from root, backslash-separated */

static void print(CHAR16 *s) {
    if (!o) return;
    o->Mode->Attribute = ATTR;
    o->OutputString(o, s);
}
static void putc(CHAR16 c)   { CHAR16 b[2]; b[0] = c; b[1] = 0; print(b); }
static void printa(const char *s) { while (*s) putc((CHAR16)(unsigned char)*s++); }
static void printn(UINT64 n) {
    CHAR16 t[24]; int i = 0;
    if (n == 0) { putc(u'0'); return; }
    while (n) { t[i++] = u'0' + (n % 10); n /= 10; }
    while (i--) putc(t[i]);
}
static void print2(UINT32 n) { putc(u'0' + (n / 10) % 10); putc(u'0' + n % 10); }
static void printhex(UINT32 v, int digits) {
    const char *H = "0123456789abcdef";
    for (int i = digits - 1; i >= 0; i--) putc((CHAR16)H[(v >> (i * 4)) & 0xf]);
}
static int streq(const CHAR16 *a, const CHAR16 *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static UINT32 rseed = 2463534242u;
static UINT32 rnd(void) { rseed ^= rseed << 13; rseed ^= rseed >> 17; rseed ^= rseed << 5; return rseed; }

/* --- mem --- */
static UINT64 mem_mb(void) {
    static char buf[32768];
    UINTN sz = sizeof(buf), key, dsz; UINT32 dver;
    if (bs->GetMemoryMap(&sz, buf, &key, &dsz, &dver) != EFI_SUCCESS) return 0;
    UINT64 pages = 0;
    for (UINTN off = 0; off < sz; off += dsz)
        if (*(UINT32 *)(buf + off) == 7)         /* EfiConventionalMemory */
            pages += *(UINT64 *)(buf + off + 24);
    return pages * 4096 / 1024 / 1024;
}
static void cmd_mem(void) { printn(mem_mb()); print(u" MB free RAM\r\n"); }

/* --- cpu (CPUID brand string) --- */
static void cpuid(UINT32 leaf, UINT32 *a, UINT32 *b, UINT32 *c, UINT32 *d) {
    __asm__ volatile("cpuid" : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d) : "a"(leaf), "c"(0));
}
static void put_cpu_brand(void) {          /* no trailing newline */
    UINT32 a, b, c, d;
    cpuid(0x80000000, &a, &b, &c, &d);
    if (a >= 0x80000004) {
        UINT32 regs[12]; int idx = 0;
        for (UINT32 leaf = 0x80000002; leaf <= 0x80000004; leaf++) {
            cpuid(leaf, &a, &b, &c, &d);
            regs[idx++] = a; regs[idx++] = b; regs[idx++] = c; regs[idx++] = d;
        }
        char *cp = (char *)regs;
        for (int i = 0; i < 48 && cp[i]; i++) putc((CHAR16)(unsigned char)cp[i]);
    } else {
        char v[13];
        cpuid(0, &a, &b, &c, &d);
        *(UINT32 *)v = b; *(UINT32 *)(v + 4) = d; *(UINT32 *)(v + 8) = c; v[12] = 0;
        printa(v);
    }
}
static UINT32 cpu_cores(void) {
    UINT32 a, b, c, d; cpuid(1, &a, &b, &c, &d);
    UINT32 n = (b >> 16) & 0xff; return n ? n : 1;   /* logical processors */
}

/* --- date (RTC) --- */
static void cmd_date(void) {
    EFI_TIME t;
    if (rt->GetTime(&t, 0) != EFI_SUCCESS) { print(u"date: failed\r\n"); return; }
    printn(t.Year); putc(u'-'); print2(t.Month); putc(u'-'); print2(t.Day);
    putc(u' '); print2(t.Hour); putc(u':'); print2(t.Minute); putc(u':'); print2(t.Second);
    print(u"\r\n");
}

/* open the root directory of the boot volume; returns 0 on failure */
static EFI_FILE_PROTOCOL *open_root(void) {
    EFI_LOADED_IMAGE *li; EFI_SIMPLE_FS *fs; EFI_FILE_PROTOCOL *root;
    if (bs->HandleProtocol(image, &LOADED_IMAGE_GUID, (void **)&li) != EFI_SUCCESS ||
        bs->HandleProtocol(li->DeviceHandle, &FS_GUID, (void **)&fs) != EFI_SUCCESS ||
        fs->OpenVolume(fs, &root) != EFI_SUCCESS)
        return 0;
    return root;
}

/* open the current working directory (root if cwd is empty) */
static EFI_FILE_PROTOCOL *open_cwd(void) {
    EFI_FILE_PROTOCOL *root = open_root();
    if (!root || cwd[0] == 0) return root;
    EFI_FILE_PROTOCOL *d;
    if (root->Open(root, &d, cwd, 1, 0) != EFI_SUCCESS) { root->Close(root); return 0; }
    root->Close(root);
    return d;
}

/* --- ls --- */
static void cmd_ls(void) {
    EFI_FILE_PROTOCOL *root = open_cwd();
    if (!root) { print(u"ls: no filesystem\r\n"); return; }
    for (;;) {
        static char fi[1024];
        UINTN n = sizeof(fi);
        if (root->Read(root, &n, fi) != EFI_SUCCESS || n == 0) break;
        print((CHAR16 *)(fi + 80)); print(u"\r\n");
    }
    root->Close(root);
}

/* --- cat (print a file, treated as ASCII text) --- */
static void cmd_cat(CHAR16 *name) {
    if (streq(name, u"")) { print(u"cat: need a filename\r\n"); return; }
    EFI_FILE_PROTOCOL *root = open_cwd();
    if (!root) { print(u"cat: no filesystem\r\n"); return; }
    EFI_FILE_PROTOCOL *f;
    if (root->Open(root, &f, name, 1, 0) != EFI_SUCCESS) {  /* mode 1 = read */
        print(u"cat: not found: "); print(name); print(u"\r\n");
        root->Close(root); return;
    }
    static char buf[512];
    for (;;) {
        UINTN n = sizeof(buf);
        if (f->Read(f, &n, buf) != EFI_SUCCESS || n == 0) break;
        for (UINTN i = 0; i < n; i++) {
            if (buf[i] == '\n') print(u"\r\n");
            else if (buf[i] != '\r') putc((CHAR16)(unsigned char)buf[i]);
        }
    }
    print(u"\r\n");
    f->Close(f); root->Close(root);
}

/* --- graphics helpers --- */
static UINT32 pix(GOP_MODE_INFO *inf, UINT32 r, UINT32 g, UINT32 b) {
    if (inf->PixelFormat == 0) return (b << 16) | (g << 8) | r;  /* RGB */
    return (r << 16) | (g << 8) | b;                            /* BGR (default) */
}
static void fill_rect(UINT32 *fb, UINT32 stride, UINT32 x0, UINT32 y0,
                      UINT32 w, UINT32 h, UINT32 c) {
    for (UINT32 y = 0; y < h; y++)
        for (UINT32 x = 0; x < w; x++)
            fb[(y0 + y) * stride + (x0 + x)] = c;
}

static void draw_mandel(GOP_MODE_INFO *inf, UINT32 w, UINT32 h, UINT32 stride, UINT32 *fb) {
    const INT64 S = 16384;          /* fixed-point scale */
    const int maxit = 64;
    for (UINT32 py = 0; py < h; py++) {
        INT64 ci = (INT64)py * (2 * S) / h - S;             /* [-1, 1] */
        for (UINT32 px = 0; px < w; px++) {
            INT64 cr = (INT64)px * (7 * S / 2) / w - 5 * S / 2;  /* [-2.5, 1] */
            INT64 zr = 0, zi = 0; int it = 0;
            while (it < maxit) {
                INT64 zr2 = zr * zr / S, zi2 = zi * zi / S;
                if (zr2 + zi2 > 4 * S) break;
                INT64 nzr = zr2 - zi2 + cr;
                zi = 2 * zr * zi / S + ci;
                zr = nzr;
                it++;
            }
            UINT32 c = (it == maxit) ? 0
                     : pix(inf, (it * 9) & 255, (it * 7) & 255, (it * 13) & 255);
            fb[py * stride + px] = c;
        }
    }
}

/* Windows XP "Bliss" gag: blue sky gradient over a green hill */
static void draw_bliss(GOP_MODE_INFO *inf, UINT32 w, UINT32 h, UINT32 stride, UINT32 *fb) {
    UINT32 horizon = h * 2 / 3;
    for (UINT32 y = 0; y < h; y++) {
        UINT32 c;
        if (y < horizon) {                          /* sky: deeper blue up top */
            UINT32 t = y * 255 / horizon;           /* 0..255 top->horizon */
            c = pix(inf, 60 + t / 3, 140 + t / 4, 235);
        } else {                                     /* hill: darker green lower */
            UINT32 t = (y - horizon) * 200 / (h - horizon);
            c = pix(inf, 70 + t / 4, 160 - t / 2, 40);
        }
        for (UINT32 x = 0; x < w; x++) fb[y * stride + x] = c;
    }
    /* ponytail: flat horizon, no rolling curve; add a sine offset if it must look real */
}

#define LX 96
#define LY 72
static void draw_life(GOP_MODE_INFO *inf, UINT32 w, UINT32 h, UINT32 stride, UINT32 *fb) {
    UINT32 cw = w / LX, ch = h / LY;
    UINT32 cell = (cw < ch) ? cw : ch;
    if (cell < 1) cell = 1;
    UINT32 ox = (w - cell * LX) / 2, oy = (h - cell * LY) / 2;
    static unsigned char state[LX * LY], next[LX * LY];
    for (int i = 0; i < LX * LY; i++) state[i] = rnd() & 1;
    
    fill_rect(fb, stride, 0, 0, w, h, 0);
    for (int y = 0; y < LY; y++)
        for (int x = 0; x < LX; x++)
            fill_rect(fb, stride, ox + x*cell, oy + y*cell, cell-1, cell-1, state[y * LX + x] ? pix(inf, 0, 255, 128) : 0);

    in->Reset(in, 0);
    
    EFI_SIMPLE_POINTER_PROTOCOL *ptr = 0;
    bs->LocateProtocol(&PTR_GUID, 0, (void **)&ptr);
    if (ptr) ptr->Reset(ptr, 0);

    int mx = w / 2, my = h / 2;
    int paused = 0, last_right = 0;
    int draw_mx = mx, draw_my = my;
    UINT32 cursor_bg[16];

    /* Save initial cursor background */
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            cursor_bg[i * 4 + j] = fb[(my + i) * stride + (mx + j)];

    for (;;) {
        if (ptr) {
            /* Restore old pixels */
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++)
                    fb[(draw_my + i) * stride + (draw_mx + j)] = cursor_bg[i * 4 + j];
        }

        EFI_INPUT_KEY k;
        if (in->ReadKeyStroke(in, &k) == EFI_SUCCESS) {
            if (k.ScanCode == SCAN_ESC || k.UnicodeChar == u'q') break;
            if (k.UnicodeChar == u' ') paused = !paused;
            if (k.UnicodeChar == u'c') {
                for (int i = 0; i < LX * LY; i++) state[i] = 0;
                paused = 1;
                fill_rect(fb, stride, 0, 0, w, h, 0);
            }
        }
        
        if (ptr) {
            EFI_SIMPLE_POINTER_STATE ms;
            if (ptr->GetState(ptr, &ms) == EFI_SUCCESS) {
                int dx = ms.RelativeMovementX, dy = ms.RelativeMovementY;
                if (dx > 100 || dx < -100) dx /= 1000;
                if (dy > 100 || dy < -100) dy /= 1000;
                
                mx += dx; my += dy;
                if (mx < 0) mx = 0; if (mx >= (int)w - 4) mx = w - 4;
                if (my < 0) my = 0; if (my >= (int)h - 4) my = h - 4;
                
                if (ms.LeftButton) {
                    int cx = (mx - (int)ox) / (int)cell;
                    int cy = (my - (int)oy) / (int)cell;
                    if (cx >= 0 && cx < LX && cy >= 0 && cy < LY) {
                        state[cy * LX + cx] = 1;
                        fill_rect(fb, stride, ox + cx*cell, oy + cy*cell, cell-1, cell-1, pix(inf, 0, 255, 128));
                    }
                }
                if (ms.RightButton && !last_right) {
                    paused = !paused;
                }
                last_right = ms.RightButton;
            }
        }

        if (!paused) {
            for (int y = 0; y < LY; y++) {
                for (int x = 0; x < LX; x++) {
                    int n = 0;
                    for (int dy = -1; dy <= 1; dy++)
                        for (int dx = -1; dx <= 1; dx++) {
                            if (dx == 0 && dy == 0) continue;
                            int nx = (x + dx + LX) % LX, ny = (y + dy + LY) % LY;
                            n += state[ny * LX + nx];
                        }
                    int alive = state[y * LX + x];
                    next[y * LX + x] = (alive && (n == 2 || n == 3)) || (!alive && n == 3);
                }
            }
            for (int i = 0; i < LX * LY; i++) {
                 if (state[i] != next[i]) {
                     state[i] = next[i];
                     int x = i % LX, y = i / LX;
                     fill_rect(fb, stride, ox + x*cell, oy + y*cell, cell-1, cell-1, state[i] ? pix(inf, 0, 255, 128) : 0);
                 }
            }
        }
        
        if (ptr) {
            /* Save new pixels and draw cursor */
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++) {
                    cursor_bg[i * 4 + j] = fb[(my + i) * stride + (mx + j)];
                    fb[(my + i) * stride + (mx + j)] = pix(inf, 255, 0, 0);
                }
        }
        draw_mx = mx; draw_my = my;

        bs->Stall(50000);
    }
}

static EFI_GOP *get_gop(void) {
    EFI_GOP *g;
    if (bs->LocateProtocol(&GOP_GUID, 0, (void **)&g) != EFI_SUCCESS) return 0;
    return g;
}

static void cmd_gfx(CHAR16 *arg) {
    EFI_GOP *g = get_gop();
    if (!g) { print(u"gfx: no GOP\r\n"); return; }
    GOP_MODE_INFO *inf = g->Mode->Info;
    UINT32 w = inf->HorizontalResolution, h = inf->VerticalResolution;
    UINT32 stride = inf->PixelsPerScanLine;
    UINT32 *fb = (UINT32 *)g->Mode->FrameBufferBase;

    if (streq(arg, u"clean")) {
        fill_rect(fb, stride, 0, 0, w, h, 0);
        o->SetAttribute(o, ATTR);
        o->ClearScreen(o); o->SetCursorPosition(o, 0, 0);
        return;
    }
    if (streq(arg, u"mandel")) {
        draw_mandel(inf, w, h, stride, fb);
    } else if (streq(arg, u"bliss")) {
        draw_bliss(inf, w, h, stride, fb);
    } else if (streq(arg, u"life")) {
        draw_life(inf, w, h, stride, fb);
    } else {
        UINT32 rr[7] = {255,255,255,  0,  0, 75,148};
        UINT32 gg[7] = {  0,127,255,255,  0,  0,  0};
        UINT32 bb[7] = {  0,  0,  0,  0,255,130,211};
        int rainbow = streq(arg, u"rainbow");
        UINT32 r = 0, gr = 0, b = 255;
        if      (streq(arg, u"red"))    { r=255; gr=0;   b=0;   ATTR = 0x0C; }
        else if (streq(arg, u"purple")) { r=128; gr=0;   b=128; ATTR = 0x0D; }
        else if (streq(arg, u"green"))  { r=0;   gr=255; b=0;   ATTR = 0x0A; }
        else if (streq(arg, u"blue"))   { r=0;   gr=0;   b=255; ATTR = 0x09; }
        else if (streq(arg, u"white"))  { r=255; gr=255; b=255; ATTR = 0x0F; }
        else if (streq(arg, u"yellow")) { r=255; gr=255; b=0;   ATTR = 0x0E; }
        else if (streq(arg, u"cyan"))   { r=0;   gr=255; b=255; ATTR = 0x0B; }
        else if (streq(arg, u"orange")) { r=255; gr=127; b=0;   ATTR = 0x06; }
        for (UINT32 y = 0; y < h; y++) {
            UINT32 c = rainbow ? pix(inf, rr[y*7/h > 6 ? 6 : y*7/h],
                                          gg[y*7/h > 6 ? 6 : y*7/h],
                                          bb[y*7/h > 6 ? 6 : y*7/h])
                               : pix(inf, r, gr, b);
            for (UINT32 x = 0; x < w; x++) fb[y * stride + x] = c;
        }
    }

    o->SetCursorPosition(o, 0, 0);
    print(u"res: "); printn(w); putc(u'x'); printn(h); print(u"  (press any key)\r\n");
    in->Reset(in, 0);
    EFI_INPUT_KEY k;
    while (in->ReadKeyStroke(in, &k) != EFI_SUCCESS) {}
    o->SetAttribute(o, ATTR);
    o->ClearScreen(o); o->SetCursorPosition(o, 0, 0);
}

/* --- snake game --- */
#define CX 32
#define CY 24
static void cmd_snake(void) {
    EFI_GOP *g = get_gop();
    if (!g) { print(u"snake: no GOP\r\n"); return; }
    GOP_MODE_INFO *inf = g->Mode->Info;
    UINT32 w = inf->HorizontalResolution, h = inf->VerticalResolution;
    UINT32 stride = inf->PixelsPerScanLine;
    UINT32 *fb = (UINT32 *)g->Mode->FrameBufferBase;

    UINT32 cell = (w / CX < h / CY) ? w / CX : h / CY;
    UINT32 ox = (w - cell * CX) / 2, oy = (h - cell * CY) / 2;
    UINT32 SNAKE = pix(inf, 0, 220, 0), FOOD = pix(inf, 230, 0, 0), BG = 0;
    UINT32 BORDER = pix(inf, 180, 180, 180);

    fill_rect(fb, stride, 0, 0, w, h, BG);

    /* border around the play area */
    UINT32 B = 4;
    if (B > ox) B = ox;
    if (B > oy) B = oy;
    if (B > 0) {
        UINT32 pw = cell * CX, ph = cell * CY;
        fill_rect(fb, stride, ox - B, oy - B, pw + 2*B, B, BORDER);   /* top */
        fill_rect(fb, stride, ox - B, oy + ph, pw + 2*B, B, BORDER);  /* bottom */
        fill_rect(fb, stride, ox - B, oy, B, ph, BORDER);            /* left */
        fill_rect(fb, stride, ox + pw, oy, B, ph, BORDER);           /* right */
    }

    static int sx[CX * CY], sy[CX * CY];
    int len = 3;
    sx[0] = CX / 2; sy[0] = CY / 2;
    sx[1] = sx[0] - 1; sy[1] = sy[0];
    sx[2] = sx[0] - 2; sy[2] = sy[0];
    int dx = 1, dy = 0;

    EFI_TIME t; rt->GetTime(&t, 0);
    UINT32 seed = t.Second * 1000u + (t.Nanosecond & 0xffff) + 1;
    #define RNG() (seed = seed * 1103515245u + 12345u, (seed >> 16) & 0x7fff)

    int fx = RNG() % CX, fy = RNG() % CY;

    for (int i = 0; i < len; i++)
        fill_rect(fb, stride, ox + sx[i]*cell, oy + sy[i]*cell, cell-1, cell-1, SNAKE);
    fill_rect(fb, stride, ox + fx*cell, oy + fy*cell, cell-1, cell-1, FOOD);

    in->Reset(in, 0);
    int status = 0;   /* 1 = lose, 2 = win, 3 = quit */
    while (status == 0) {
        EFI_INPUT_KEY k;
        if (in->ReadKeyStroke(in, &k) == EFI_SUCCESS) {
            if (k.ScanCode == SCAN_ESC) { status = 3; break; }
            if (k.ScanCode == SCAN_UP    && dy == 0) { dx = 0; dy = -1; }
            if (k.ScanCode == SCAN_DOWN  && dy == 0) { dx = 0; dy =  1; }
            if (k.ScanCode == SCAN_LEFT  && dx == 0) { dx = -1; dy = 0; }
            if (k.ScanCode == SCAN_RIGHT && dx == 0) { dx =  1; dy = 0; }
        }
        int nx = (sx[0] + dx + CX) % CX, ny = (sy[0] + dy + CY) % CY;  /* wrap edges */
        for (int i = 0; i < len; i++)
            if (sx[i] == nx && sy[i] == ny) { status = 1; break; }            /* self */
        if (status) break;

        int grow = (nx == fx && ny == fy);
        if (!grow) {
            fill_rect(fb, stride, ox + sx[len-1]*cell, oy + sy[len-1]*cell, cell-1, cell-1, BG);
        } else {
            len++;
            if (len >= CX * CY) { status = 2; }              /* board full = win */
            fx = RNG() % CX; fy = RNG() % CY;                /* new food */
            fill_rect(fb, stride, ox + fx*cell, oy + fy*cell, cell-1, cell-1, FOOD);
        }
        for (int i = len - 1; i > 0; i--) { sx[i] = sx[i-1]; sy[i] = sy[i-1]; }
        sx[0] = nx; sy[0] = ny;
        fill_rect(fb, stride, ox + nx*cell, oy + ny*cell, cell-1, cell-1, SNAKE);

        bs->Stall(110000);   /* ~110 ms per tick */
    }

    if (status != 3) {                                       /* win/lose: hold 5s */
        o->SetCursorPosition(o, 0, 0);
        print(status == 2 ? u"YOU WIN! length " : u"GAME OVER length "); printn(len);
        bs->Stall(5000000);                                  /* 5 seconds */
    }
    o->ClearScreen(o); o->SetCursorPosition(o, 0, 0);
}

/* --- write / rm (persistent files on the USB) --- */
static void cmd_write(CHAR16 *args) {
    CHAR16 *text = args;
    while (*text && *text != u' ') text++;
    if (*text) { *text = 0; text++; }
    if (streq(args, u"")) { print(u"usage: write FILE text\r\n"); return; }

    EFI_FILE_PROTOCOL *root = open_cwd();
    if (!root) { print(u"write: no filesystem\r\n"); return; }
    EFI_FILE_PROTOCOL *f;
    if (root->Open(root, &f, args, FILE_MODE_RW, 0) == EFI_SUCCESS) f->Delete(f); /* overwrite */
    if (root->Open(root, &f, args, FILE_MODE_RWC, 0) != EFI_SUCCESS) {
        print(u"write: cannot create\r\n"); root->Close(root); return;
    }
    static char buf[512];
    UINTN i = 0;
    while (text[i] && i < 510) { buf[i] = (char)text[i]; i++; }
    buf[i++] = '\n';
    f->Write(f, &i, buf);
    f->Close(f); root->Close(root);
    print(u"wrote "); print(args); print(u"\r\n");
}

static void cmd_rm(CHAR16 *name) {
    if (streq(name, u"")) { print(u"usage: rm FILE\r\n"); return; }
    EFI_FILE_PROTOCOL *root = open_cwd();
    if (!root) { print(u"rm: no filesystem\r\n"); return; }
    EFI_FILE_PROTOCOL *f;
    if (root->Open(root, &f, name, FILE_MODE_RW, 0) != EFI_SUCCESS) {
        print(u"rm: not found: "); print(name); print(u"\r\n"); root->Close(root); return;
    }
    f->Delete(f); root->Close(root);
    print(u"removed "); print(name); print(u"\r\n");
}

#define FILE_DIR 0x10                      /* EFI_FILE_DIRECTORY attribute */
static void cmd_mkdir(CHAR16 *name) {
    if (streq(name, u"")) { print(u"usage: mkdir DIR\r\n"); return; }
    EFI_FILE_PROTOCOL *root = open_cwd();
    if (!root) { print(u"mkdir: no filesystem\r\n"); return; }
    EFI_FILE_PROTOCOL *f;
    if (root->Open(root, &f, name, FILE_MODE_RWC, FILE_DIR) != EFI_SUCCESS) {
        print(u"mkdir: cannot create "); print(name); print(u"\r\n"); root->Close(root); return;
    }
    f->Close(f); root->Close(root);
    print(u"created "); print(name); print(u"\r\n");
}

/* --- text tools: grep / wc / head / touch --- */
static char fbuf[256 * 1024];
static INT64 read_file(CHAR16 *name) {          /* read a file into fbuf, return len or -1 */
    EFI_FILE_PROTOCOL *root = open_cwd();
    if (!root) return -1;
    EFI_FILE_PROTOCOL *f;
    if (root->Open(root, &f, name, 1, 0) != EFI_SUCCESS) { root->Close(root); return -1; }
    UINTN total = 0;
    while (total < sizeof(fbuf)) {
        UINTN n = sizeof(fbuf) - total;
        if (f->Read(f, &n, fbuf + total) != EFI_SUCCESS || n == 0) break;
        total += n;
    }
    f->Close(f); root->Close(root);
    return (INT64)total;
}
static void put_line(int a, int z) {            /* print fbuf[a,z) as text */
    for (int i = a; i < z; i++) if (fbuf[i] != '\r') putc((CHAR16)(unsigned char)fbuf[i]);
    print(u"\r\n");
}
static void cmd_grep(CHAR16 *args) {
    CHAR16 *file = args;
    while (*file && *file != u' ') file++;
    if (*file) { *file = 0; file++; }
    if (streq(args, u"") || streq(file, u"")) { print(u"usage: grep PATTERN FILE\r\n"); return; }
    INT64 n = read_file(file);
    if (n < 0) { print(u"grep: no file\r\n"); return; }
    int plen = 0; while (args[plen]) plen++;
    int start = 0;
    for (int i = 0; i <= (int)n; i++)
        if (i == (int)n || fbuf[i] == '\n') {
            int llen = i - start, hit = 0;
            for (int s = 0; s + plen <= llen && !hit; s++) {
                int k = 0; while (k < plen && (char)args[k] == fbuf[start + s + k]) k++;
                if (k == plen) hit = 1;
            }
            if (hit && llen > 0) put_line(start, i);
            start = i + 1;
        }
}
static void cmd_wc(CHAR16 *file) {
    if (streq(file, u"")) { print(u"usage: wc FILE\r\n"); return; }
    INT64 n = read_file(file);
    if (n < 0) { print(u"wc: no file\r\n"); return; }
    UINT64 lines = 0, words = 0; int inw = 0;
    for (int i = 0; i < (int)n; i++) {
        char c = fbuf[i];
        if (c == '\n') lines++;
        if (c == ' ' || c == '\n' || c == '\t' || c == '\r') inw = 0;
        else if (!inw) { inw = 1; words++; }
    }
    printn(lines); putc(u' '); printn(words); putc(u' '); printn((UINT64)n);
    putc(u' '); print(file); print(u"\r\n");
}
static void cmd_head(CHAR16 *file) {
    if (streq(file, u"")) { print(u"usage: head FILE\r\n"); return; }
    INT64 n = read_file(file);
    if (n < 0) { print(u"head: no file\r\n"); return; }
    int start = 0, shown = 0;
    for (int i = 0; i <= (int)n && shown < 10; i++)
        if (i == (int)n || fbuf[i] == '\n') { put_line(start, i); start = i + 1; shown++; }
}
static void cmd_hexdump(CHAR16 *file) {
    if (streq(file, u"")) { print(u"usage: hexdump FILE\r\n"); return; }
    INT64 n = read_file(file);
    if (n < 0) { print(u"hexdump: no file\r\n"); return; }
    for (int i = 0; i < (int)n; i += 16) {
        printhex(i, 8); print(u"  ");
        for (int j = 0; j < 16; j++) {
            if (i + j < (int)n) { printhex((unsigned char)fbuf[i+j], 2); putc(u' '); }
            else print(u"   ");
            if (j == 7) putc(u' ');
        }
        print(u" |");
        for (int j = 0; j < 16; j++) {
            if (i + j < (int)n) {
                char c = fbuf[i+j];
                putc((c >= 32 && c <= 126) ? (CHAR16)c : u'.');
            }
        }
        print(u"|\r\n");
    }
}
static void cmd_touch(CHAR16 *name) {
    if (streq(name, u"")) { print(u"usage: touch FILE\r\n"); return; }
    EFI_FILE_PROTOCOL *root = open_cwd();
    if (!root) { print(u"touch: no filesystem\r\n"); return; }
    EFI_FILE_PROTOCOL *f;
    if (root->Open(root, &f, name, FILE_MODE_RWC, 0) != EFI_SUCCESS) {
        print(u"touch: cannot create\r\n"); root->Close(root); return;
    }
    f->Close(f); root->Close(root);
    print(u"touched "); print(name); print(u"\r\n");
}

#define ED_MAX_LINES 2048
#define ED_MAX_COLS 128
static char ed_lines[ED_MAX_LINES][ED_MAX_COLS];

static void cmd_edit(CHAR16 *file) {
    if (streq(file, u"")) { print(u"usage: edit FILE\r\n"); return; }
    
    for (int i=0; i<ED_MAX_LINES; i++) ed_lines[i][0] = 0;
    int ed_num_lines = 1;
    int ed_cx = 0, ed_cy = 0, ed_off_y = 0;
    
    INT64 n = read_file(file);
    if (n > 0) {
        int l = 0, c = 0;
        for (int i=0; i<n; i++) {
            if (fbuf[i] == '\n') {
                ed_lines[l][c] = 0;
                l++; c = 0;
                if (l >= ED_MAX_LINES) break;
            } else if (fbuf[i] != '\r') {
                if (c < ED_MAX_COLS - 1) { ed_lines[l][c++] = fbuf[i]; }
            }
        }
        if (l < ED_MAX_LINES) ed_lines[l][c] = 0;
        ed_num_lines = l + 1;
        if (ed_num_lines > ED_MAX_LINES) ed_num_lines = ED_MAX_LINES;
    }

    UINTN cols = 80, rows = 25;
    o->QueryMode(o, o->Mode->Mode, &cols, &rows);
    int scr_h = (int)rows - 2;
    if (scr_h < 1) scr_h = 1;
    
    in->Reset(in, 0);
    int dirty_all = 1;
    int dirty_tail = 0;
    int dirty_line = 0;
    
    o->EnableCursor(o, 0);
    EFI_TIME t;
    int cursor_on = 1;
    
    for (;;) {
        int old_off_y = ed_off_y;
        if (ed_cy < ed_off_y) ed_off_y = ed_cy;
        if (ed_cy >= ed_off_y + scr_h) ed_off_y = ed_cy - scr_h + 1;
        if (ed_off_y != old_off_y) dirty_all = 1;
        
        if (dirty_all) {
            o->SetAttribute(o, ATTR);
            o->ClearScreen(o);
            o->SetAttribute(o, 0x70);
            o->SetCursorPosition(o, 0, 0);
            print(u" JOS Editor - "); print(file);
            int flen = 0; while (file[flen]) flen++;
            for (UINTN i = 14 + flen; i < cols; i++) putc(u' ');
            
            o->SetCursorPosition(o, 0, (UINT32)rows - 1);
            print(u" F1 Save    ESC Exit ");
            for (UINTN i = 21; i < cols; i++) putc(u' ');
            
            dirty_tail = 1;
        }
        
        if (dirty_all || dirty_tail) {
            o->SetAttribute(o, ATTR);
            int start_y = dirty_all ? 0 : (ed_cy - ed_off_y);
            for (int i = start_y; i < scr_h; i++) {
                int l = ed_off_y + i;
                o->SetCursorPosition(o, 0, i + 1);
                if (l < ed_num_lines) {
                    int j = 0;
                    for (; ed_lines[l][j] && j < (int)cols; j++) putc((CHAR16)ed_lines[l][j]);
                    for (; j < (int)cols; j++) putc(u' ');
                } else if (l == ed_num_lines) {
                    print(u"~");
                    for (int j = 1; j < (int)cols; j++) putc(u' ');
                } else {
                    for (int j = 0; j < (int)cols; j++) putc(u' ');
                }
            }
            dirty_all = 0; dirty_tail = 0; dirty_line = 0;
        } else if (dirty_line) {
            o->SetAttribute(o, ATTR);
            o->SetCursorPosition(o, 0, ed_cy - ed_off_y + 1);
            int j = 0;
            for (; ed_lines[ed_cy][j] && j < (int)cols; j++) putc((CHAR16)ed_lines[ed_cy][j]);
            for (; j < (int)cols; j++) putc(u' ');
            dirty_line = 0;
        }
        
        o->SetAttribute(o, 0x70);
        o->SetCursorPosition(o, cols - 18, (UINT32)rows - 1);
        print(u" L:"); printn(ed_cy + 1); print(u" C:"); printn(ed_cx + 1); print(u"   ");
        o->SetAttribute(o, ATTR);
        
        EFI_INPUT_KEY k;
        if (in->ReadKeyStroke(in, &k) != EFI_SUCCESS) {
            rt->GetTime(&t, 0);
            int blink = t.Second % 2;
            if (blink != cursor_on) {
                cursor_on = blink;
                o->SetCursorPosition(o, ed_cx, ed_cy - ed_off_y + 1);
                o->SetAttribute(o, cursor_on ? 0x70 : ATTR);
                CHAR16 ch = ed_lines[ed_cy][ed_cx];
                if (!ch) ch = u' ';
                putc(ch);
                o->SetAttribute(o, ATTR);
            }
            __asm__ volatile("hlt");
            continue;
        }
        
        /* Clear cursor block */
        o->SetCursorPosition(o, ed_cx, ed_cy - ed_off_y + 1);
        o->SetAttribute(o, ATTR);
        CHAR16 ch = ed_lines[ed_cy][ed_cx];
        if (!ch) ch = u' ';
        putc(ch);
        
        if (k.ScanCode == SCAN_UP) { if (ed_cy > 0) ed_cy--; }
        else if (k.ScanCode == SCAN_DOWN) { if (ed_cy < ed_num_lines - 1) ed_cy++; }
        else if (k.ScanCode == SCAN_LEFT) { if (ed_cx > 0) ed_cx--; }
        else if (k.ScanCode == SCAN_RIGHT) {
            int len = 0; while (ed_lines[ed_cy][len]) len++;
            if (ed_cx < len) ed_cx++;
        }
        else if (k.ScanCode == SCAN_F1) { /* F1 Save */
            EFI_FILE_PROTOCOL *root = open_cwd();
            if (root) {
                EFI_FILE_PROTOCOL *f;
                if (root->Open(root, &f, file, FILE_MODE_RW, 0) == EFI_SUCCESS) f->Delete(f);
                if (root->Open(root, &f, file, FILE_MODE_RWC, 0) == EFI_SUCCESS) {
                    for (int i=0; i<ed_num_lines; i++) {
                        int len = 0; while(ed_lines[i][len]) len++;
                        ed_lines[i][len] = '\n';
                        UINTN wl = len + 1;
                        f->Write(f, &wl, ed_lines[i]);
                        ed_lines[i][len] = 0;
                    }
                    f->Close(f);
                }
                root->Close(root);
            }
        }
        else if (k.ScanCode == SCAN_ESC) { /* ESC Exit */
            break;
        }
        else if (k.UnicodeChar == '\b') {
            if (ed_cx > 0) {
                int len = 0; while (ed_lines[ed_cy][len]) len++;
                for (int i = ed_cx; i <= len; i++) ed_lines[ed_cy][i-1] = ed_lines[ed_cy][i];
                ed_cx--; dirty_line = 1;
            } else if (ed_cy > 0) {
                int prev_len = 0; while (ed_lines[ed_cy-1][prev_len]) prev_len++;
                int cur_len = 0; while (ed_lines[ed_cy][cur_len]) cur_len++;
                if (prev_len + cur_len < ED_MAX_COLS - 1) {
                    for (int i=0; i<=cur_len; i++) ed_lines[ed_cy-1][prev_len+i] = ed_lines[ed_cy][i];
                    for (int i=ed_cy; i<ed_num_lines-1; i++) {
                        for(int j=0; j<ED_MAX_COLS; j++) ed_lines[i][j] = ed_lines[i+1][j];
                    }
                    ed_num_lines--;
                    ed_cy--; ed_cx = prev_len; dirty_tail = 1;
                }
            }
        }
        else if (k.UnicodeChar == '\r') {
            if (ed_num_lines < ED_MAX_LINES) {
                for (int i=ed_num_lines; i>ed_cy; i--) {
                    for(int j=0; j<ED_MAX_COLS; j++) ed_lines[i][j] = ed_lines[i-1][j];
                }
                ed_num_lines++;
                int len = 0; while (ed_lines[ed_cy][len]) len++;
                int nlen = 0;
                for (int i=ed_cx; i<=len; i++) { ed_lines[ed_cy+1][nlen++] = ed_lines[ed_cy][i]; }
                ed_lines[ed_cy][ed_cx] = 0;
                ed_cy++; ed_cx = 0; dirty_tail = 1;
            }
        }
        else if (k.UnicodeChar >= 32 && k.UnicodeChar <= 126) {
            int len = 0; while (ed_lines[ed_cy][len]) len++;
            if (len < ED_MAX_COLS - 1) {
                for (int i = len; i >= ed_cx; i--) ed_lines[ed_cy][i+1] = ed_lines[ed_cy][i];
                ed_lines[ed_cy][ed_cx] = (char)k.UnicodeChar;
                ed_cx++; dirty_line = 1;
            }
        }
        
        int clen = 0; while (ed_lines[ed_cy][clen]) clen++;
        if (ed_cx > clen) ed_cx = clen;
        
        // Immediate cursor draw
        o->SetCursorPosition(o, ed_cx, ed_cy - ed_off_y + 1);
        o->SetAttribute(o, 0x70);
        CHAR16 nch = ed_lines[ed_cy][ed_cx];
        if (!nch) nch = u' ';
        putc(nch);
        o->SetAttribute(o, ATTR);
        cursor_on = 1;
    }
    
    o->SetAttribute(o, ATTR);
    o->ClearScreen(o); o->SetCursorPosition(o, 0, 0);
}

/* cd: navigate directories. cwd stores the path from root; EFI resolves it. */
static void cmd_cd(CHAR16 *arg) {
    CHAR16 cand[256]; int n = 0;
    if (streq(arg, u"") || streq(arg, u"/")) {
        cand[0] = 0;
    } else if (streq(arg, u"..")) {                 /* up one level */
        int last = -1;
        for (int j = 0; cwd[j]; j++) if (cwd[j] == u'\\') last = j;
        if (last < 0) cand[0] = 0;
        else { for (int j = 0; j < last; j++) cand[j] = cwd[j]; cand[last] = 0; }
    } else {                                        /* append component */
        while (cwd[n]) { cand[n] = cwd[n]; n++; }
        if (n > 0) cand[n++] = u'\\';
        for (int j = 0; arg[j] && n < 254; j++) cand[n++] = arg[j];
        cand[n] = 0;
    }
    if (cand[0]) {                                  /* verify it exists */
        EFI_FILE_PROTOCOL *root = open_root();
        if (!root) { print(u"cd: no filesystem\r\n"); return; }
        EFI_FILE_PROTOCOL *d;
        if (root->Open(root, &d, cand, 1, 0) != EFI_SUCCESS) {
            print(u"cd: no such dir: "); print(arg); print(u"\r\n"); root->Close(root); return;
        }
        d->Close(d); root->Close(root);
    }
    int k = 0; while (cand[k]) { cwd[k] = cand[k]; k++; } cwd[k] = 0;
}

/* boot: chainload a real OS. linux.efi is a Unified Kernel Image
 * (kernel+initrd+cmdline in one PE), so LoadImage+StartImage is all it takes. */
static char kbuf[96 * 1024 * 1024];    /* ponytail: static buffer; AllocatePool if size varies */
static void cmd_boot(void) {
    EFI_FILE_PROTOCOL *root = open_root();      /* always from volume root */
    if (!root) { print(u"boot: no filesystem\r\n"); return; }
    EFI_FILE_PROTOCOL *f;
    if (root->Open(root, &f, u"linux.efi", 1, 0) != EFI_SUCCESS) {
        print(u"boot: linux.efi not found\r\n"); root->Close(root); return;
    }
    UINTN total = 0;
    while (total < sizeof(kbuf)) {
        UINTN n = sizeof(kbuf) - total;
        if (f->Read(f, &n, kbuf + total) != EFI_SUCCESS || n == 0) break;
        total += n;
    }
    f->Close(f); root->Close(root);
    if (total == sizeof(kbuf)) {
        print(u"boot: linux.efi >= kbuf size, truncated - bump kbuf\r\n"); return;
    }

    EFI_HANDLE img;
    if (bs->LoadImage(0, image, 0, kbuf, total, &img) != EFI_SUCCESS) {
        print(u"boot: LoadImage failed\r\n"); return;
    }
    print(u"booting Linux...\r\n");
    bs->StartImage(img, 0, 0);                  /* hands off; returns only if kernel exits */
    print(u"boot: kernel exited\r\n");
}

/* --- view (image viewer) --- */
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_STDLIB
#define STBI_NO_THREAD_LOCALS
#define STBI_ASSERT(x) ((void)(x))

int _fltused = 0;
void __chkstk(void) {}

static unsigned char *img_mem_pool = 0;
static UINTN img_mem_ptr = 0;
static void *stb_malloc(unsigned long long size) {
    size = (size + 7) & ~7;
    if (!img_mem_pool || img_mem_ptr + size > 32 * 1024 * 1024) return 0;
    void *p = img_mem_pool + img_mem_ptr;
    img_mem_ptr += size;
    return p;
}
static void stb_free(void *ptr) { }
void *memcpy(void *dest, const void *src, unsigned long long n);

static void *stb_realloc_sized(void *ptr, unsigned long long oldsz, unsigned long long newsz) {
    void *n = stb_malloc(newsz);
    if (n && ptr) memcpy(n, ptr, oldsz < newsz ? oldsz : newsz);
    return n;
}

#define STBI_MALLOC(sz) stb_malloc(sz)
#define STBI_REALLOC_SIZED(p,o,n) stb_realloc_sized(p,o,n)
#define STBI_FREE(p) stb_free(p)

double pow(double x, double y) { return 0; }
double ldexp(double x, int exp) { return 0; }
int abs(int j) { return j < 0 ? -j : j; }

void *memset(void *s, int c, unsigned long long n) {
    unsigned char *p = s;
    while (n--) *p++ = (unsigned char)c;
    return s;
}
void *memcpy(void *dest, const void *src, unsigned long long n) {
    unsigned char *d = dest;
    const unsigned char *s = src;
    while (n--) *d++ = *s++;
    return dest;
}
int strncmp(const char *s1, const char *s2, unsigned long long n) {
    while (n && *s1 && (*s1 == *s2)) { ++s1; ++s2; --n; }
    if (n == 0) return 0;
    return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

#include "stb_image.h"

static void cmd_view(CHAR16 *file) {
    if (streq(file, u"")) { print(u"usage: view FILE\r\n"); return; }
    EFI_FILE_PROTOCOL *root = open_cwd();
    if (!root) { print(u"view: no filesystem\r\n"); return; }
    EFI_FILE_PROTOCOL *f;
    if (root->Open(root, &f, file, 1, 0) != EFI_SUCCESS) {
        print(u"view: not found\r\n"); root->Close(root); return;
    }
    
    if (!img_mem_pool) {
        if (bs->AllocatePool(2, 32 * 1024 * 1024, (void **)&img_mem_pool) != EFI_SUCCESS) {
            print(u"view: out of memory for pool\r\n"); f->Close(f); root->Close(root); return;
        }
    }
    img_mem_ptr = 0;
    
    void *file_buf = stb_malloc(16 * 1024 * 1024);
    if (!file_buf) { print(u"view: OOM\r\n"); f->Close(f); root->Close(root); return; }
    
    UINTN total = 0;
    for (;;) {
        UINTN chunk = 1024 * 1024;
        if (f->Read(f, &chunk, (unsigned char *)file_buf + total) != EFI_SUCCESS || chunk == 0) break;
        total += chunk;
    }
    f->Close(f); root->Close(root);
    
    int w, h, channels;
    unsigned char *img = stbi_load_from_memory((unsigned char *)file_buf, total, &w, &h, &channels, 4);
    if (!img) { print(u"view: decode failed\r\n"); return; }
    
    EFI_GOP *g = get_gop();
    if (!g) { print(u"view: no GOP\r\n"); return; }
    GOP_MODE_INFO *inf = g->Mode->Info;
    UINT32 gw = inf->HorizontalResolution, gh = inf->VerticalResolution;
    UINT32 stride = inf->PixelsPerScanLine;
    UINT32 *fb = (UINT32 *)g->Mode->FrameBufferBase;
    
    fill_rect(fb, stride, 0, 0, gw, gh, 0);
    UINT32 ox = (gw > (UINT32)w) ? (gw - (UINT32)w) / 2 : 0;
    UINT32 oy = (gh > (UINT32)h) ? (gh - (UINT32)h) / 2 : 0;
    
    for (int y = 0; y < h && (oy + y) < gh; y++) {
        for (int x = 0; x < w && (ox + x) < gw; x++) {
            unsigned char *p = img + (y * w + x) * 4;
            fb[(oy + y) * stride + (ox + x)] = pix(inf, p[0], p[1], p[2]);
        }
    }
    
    in->Reset(in, 0);
    EFI_INPUT_KEY k;
    while (in->ReadKeyStroke(in, &k) != EFI_SUCCESS) {}
    o->SetAttribute(o, ATTR);
    o->ClearScreen(o); o->SetCursorPosition(o, 0, 0);
}

/* --- pci (enumerate devices via config space) --- */
static UINT32 inl(UINT16 p)  { UINT32 v; __asm__ volatile("inl %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static void   outl(UINT16 p, UINT32 v) { __asm__ volatile("outl %0,%1" :: "a"(v), "Nd"(p)); }
static UINT32 pci_read(UINT32 bus, UINT32 dev, UINT32 fn, UINT32 off) {
    outl(0xCF8, 0x80000000u | (bus << 16) | (dev << 11) | (fn << 8) | (off & 0xFC));
    return inl(0xCFC);
}
/* common PCI vendor IDs -> short name. Full pci.ids is ~3MB, out of place
 * for a bare-metal firmware app; this covers what actually shows up on
 * real desktops/laptops. Unknown vendors just print the hex. */
static CHAR16 *pci_vendor(UINT32 v) {
    switch (v) {
        case 0x8086: return u"Intel";
        case 0x1022: return u"AMD";
        case 0x1002: return u"AMD/ATI";
        case 0x10de: return u"NVIDIA";
        case 0x10ec: return u"Realtek";
        case 0x14e4: return u"Broadcom";
        case 0x168c: return u"Qualcomm Atheros";
        case 0x1969: return u"Qualcomm Atheros";
        case 0x15b3: return u"Mellanox";
        case 0x144d: return u"Samsung";
        case 0x1b21: return u"ASMedia";
        case 0x1b73: return u"Fresco Logic";
        case 0x1af4: return u"Red Hat (virtio)";
        case 0x1234: return u"QEMU/Bochs";
        case 0x8087: return u"Intel (Bluetooth/USB)";
        case 0x125f: return u"ADATA";
        case 0x1c5c: return u"SK hynix";
        case 0x1039: return u"SiS";
        case 0x1106: return u"VIA";
        case 0x11ab: return u"Marvell";
        case 0x197b: return u"JMicron";
        case 0x104c: return u"Texas Instruments";
        case 0x1912: return u"Renesas";
        case 0x1131: return u"Philips/NXP";
        case 0x1524: return u"ENE Technology";
        case 0x1180: return u"Ricoh";
        case 0x14c3: return u"MediaTek";
        case 0x17cb: return u"Qualcomm";
        case 0x1d6a: return u"Aquantia";
        case 0x1de1: return u"Tekram";
        case 0x1a03: return u"ASPEED";
        default: return 0;
    }
}
static void cmd_pci(void) {
    int count = 0;
    for (UINT32 bus = 0; bus < 256; bus++)
        for (UINT32 d = 0; d < 32; d++)
            for (UINT32 fn = 0; fn < 8; fn++) {
                UINT32 id = pci_read(bus, d, fn, 0);
                if ((id & 0xffff) == 0xffff) continue;       /* no device */
                printhex(bus, 2); putc(u':'); printhex(d, 2); putc(u'.'); printhex(fn, 1);
                print(u"  "); printhex(id & 0xffff, 4); putc(u':'); printhex(id >> 16, 4);
                CHAR16 *name = pci_vendor(id & 0xffff);
                if (name) { print(u"  "); print(name); }
                print(u"\r\n");
                count++;
            }
    print(u"total "); printn(count); print(u" devices\r\n");
}

/* --- smbios (DMI info) --- */
static void *get_smbios(void) {
    void *smbios = 0;
    for (UINTN i = 0; i < systab->NumberOfTableEntries; i++) {
        EFI_GUID *g = &systab->ConfigurationTable[i].VendorGuid;
        if (g->a == SMBIOS3_TABLE_GUID.a && g->b == SMBIOS3_TABLE_GUID.b && g->c == SMBIOS3_TABLE_GUID.c)
            return systab->ConfigurationTable[i].VendorTable;
        if (g->a == SMBIOS_TABLE_GUID.a && g->b == SMBIOS_TABLE_GUID.b && g->c == SMBIOS_TABLE_GUID.c)
            smbios = systab->ConfigurationTable[i].VendorTable; /* keep looking for 3 */
    }
    return smbios;
}

static char *smbios_string(void *struct_ptr, int idx) {
    if (idx == 0) return "";
    char *s = (char *)struct_ptr + ((unsigned char *)struct_ptr)[1];
    for (int i = 1; i < idx; i++) {
        while (*s) s++;
        s++;
    }
    return s;
}

static void cmd_smbios(void) {
    unsigned char *smb = (unsigned char *)get_smbios();
    if (!smb) { print(u"smbios: not found\r\n"); return; }
    
    unsigned char *table_base = 0;
    UINT32 table_len = 0;
    if (smb[0] == '_' && smb[1] == 'S' && smb[2] == 'M' && smb[3] == '3' && smb[4] == '_') {
        table_base = (unsigned char *)(UINTN)(*(UINT64 *)(smb + 16));
        table_len = *(UINT32 *)(smb + 12);
    } else if (smb[0] == '_' && smb[1] == 'S' && smb[2] == 'M' && smb[3] == '_') {
        table_base = (unsigned char *)(UINTN)(*(UINT32 *)(smb + 24));
        table_len = *(UINT16 *)(smb + 22);
    } else {
        print(u"smbios: invalid entry point\r\n"); return;
    }

    unsigned char *p = table_base;
    while (p < table_base + table_len) {
        int type = p[0];
        int len = p[1];
        if (type == 127) break; /* End of table */
        
        if (type == 0 && len >= 6) { /* BIOS Information */
            print(u"BIOS: "); printa(smbios_string(p, p[4])); print(u" "); printa(smbios_string(p, p[5])); print(u"\r\n");
        } else if (type == 1 && len >= 7) { /* System Information */
            print(u"System: "); printa(smbios_string(p, p[4])); print(u" "); printa(smbios_string(p, p[5])); print(u"\r\n");
        } else if (type == 2 && len >= 7) { /* Baseboard */
            print(u"Board: "); printa(smbios_string(p, p[4])); print(u" "); printa(smbios_string(p, p[5])); print(u"\r\n");
        } else if (type == 17 && len >= 28) { /* Memory Device */
            int size = *(UINT16 *)(p + 12);
            if (size && size != 0xffff) {
                print(u"RAM: ");
                if (size == 0x7fff) {
                    UINT32 ext_size = *(UINT32 *)(p + 28);
                    printn(ext_size); print(u" MB ");
                } else {
                    if (size & 0x8000) printn(size & 0x7fff); else printn(size);
                    print(u" MB ");
                }
                printa(smbios_string(p, p[23])); print(u" "); /* Manufacturer */
                if (len >= 23 && *(UINT16 *)(p + 21) > 0) { printn(*(UINT16 *)(p + 21)); print(u" MT/s "); }
                if (len >= 27) { printa(smbios_string(p, p[26])); } /* Part Number */
                print(u"\r\n");
            }
        }
        p += len;
        while (p[0] != 0 || p[1] != 0) p++;
        p += 2;
    }
}

static void cmd_fan(void) {
    unsigned char *smb = (unsigned char *)get_smbios();
    if (!smb) { print(u"fan: SMBIOS not found\r\n"); return; }
    
    unsigned char *table_base = 0;
    UINT32 table_len = 0;
    if (smb[0] == '_' && smb[1] == 'S' && smb[2] == 'M' && smb[3] == '3' && smb[4] == '_') {
        table_base = (unsigned char *)(UINTN)(*(UINT64 *)(smb + 16));
        table_len = *(UINT32 *)(smb + 12);
    } else if (smb[0] == '_' && smb[1] == 'S' && smb[2] == 'M' && smb[3] == '_') {
        table_base = (unsigned char *)(UINTN)(*(UINT32 *)(smb + 24));
        table_len = *(UINT16 *)(smb + 22);
    } else {
        print(u"fan: invalid SMBIOS entry\r\n"); return;
    }

    int found = 0;
    unsigned char *p = table_base;
    while (p < table_base + table_len) {
        int type = p[0];
        int len = p[1];
        if (type == 127) break;
        
        if (type == 27 && len >= 12) {
            print(u"Cooling Fan (SMBIOS Type 27) detected:\r\n");
            unsigned char dev_type = p[6] & 0x1F;
            print(u"  Type: ");
            if (dev_type == 0x03) print(u"Fan\r\n");
            else if (dev_type == 0x04) print(u"Centrifugal Blower\r\n");
            else if (dev_type == 0x05) print(u"Chip Fan\r\n");
            else if (dev_type == 0x06) print(u"Cabinet Fan\r\n");
            else if (dev_type == 0x07) print(u"Power Supply Fan\r\n");
            else if (dev_type == 0x08) print(u"Heat Pipe\r\n");
            else if (dev_type == 0x09) print(u"Integrated Refrigeration\r\n");
            else if (dev_type == 0x10) print(u"Active Cooling\r\n");
            else if (dev_type == 0x11) print(u"Passive Cooling\r\n");
            else { print(u"Unknown ("); printhex(dev_type, 2); print(u")\r\n"); }
            
            if (len >= 15) {
                UINT16 rpm = *(UINT16 *)(p + 14);
                if (rpm != 0x8000) {
                    print(u"  Nominal Speed: "); printn(rpm); print(u" RPM\r\n");
                }
            }
            found++;
        }
        
        p += len;
        while (p[0] != 0 || p[1] != 0) p++;
        p += 2;
    }
    
    if (!found) print(u"No SMBIOS cooling fans detected.\r\n");
    print(u"\r\n[!] Note: Bare-metal fan control requires proprietary Super I/O drivers (Nuvoton/ITE)\r\n");
    print(u"    and is not uniformly supported by UEFI firmware.\r\n");
}

/* --- gui (mouse & window manager) --- */
static EFI_GUID EFI_SIMPLE_POINTER_PROTOCOL_GUID = { 0x31878c87, 0x0b75, 0x11d5, {0x9a, 0x4f, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d} };

static void cmd_gui(void) {
    EFI_GOP *g = get_gop();
    if (!g) { print(u"gui: no GOP (Graphics Output Protocol)\r\n"); return; }
    
    EFI_SIMPLE_POINTER_PROTOCOL *mouse = 0;
    if (bs->LocateProtocol(&EFI_SIMPLE_POINTER_PROTOCOL_GUID, 0, (void**)&mouse) != EFI_SUCCESS) {
        print(u"gui: no mouse detected (Simple Pointer Protocol not supported)\r\n"); return;
    }
    mouse->Reset(mouse, 1);
    
    GOP_MODE_INFO *inf = g->Mode->Info;
    UINT32 gw = inf->HorizontalResolution, gh = inf->VerticalResolution;
    UINT32 stride = inf->PixelsPerScanLine;
    UINT32 *fb = (UINT32 *)g->Mode->FrameBufferBase;
    
    UINT32 *bb = 0;
    if (bs->AllocatePool(2, stride * gh * 4, (void**)&bb) != EFI_SUCCESS) {
        print(u"gui: OOM allocating backbuffer\r\n"); return;
    }
    
    int mx = gw / 2, my = gh / 2;
    int wx = 100, wy = 100, ww = 500, wh = 350;
    int dragging = 0, drag_ox = 0, drag_oy = 0, close_hover = 0;
    BOOLEAN last_lb = 0;
    int needs_render = 1;
    
    in->Reset(in, 0);
    
    for (;;) {
        EFI_SIMPLE_POINTER_STATE state;
        if (mouse->GetState(mouse, &state) == EFI_SUCCESS) {
            mx += state.RelativeMovementX;
            my += state.RelativeMovementY;
            if (mx < 0) mx = 0; if (mx >= (int)gw) mx = gw - 1;
            if (my < 0) my = 0; if (my >= (int)gh) my = gh - 1;
            
            int in_title = (mx >= wx && mx <= wx + ww && my >= wy && my <= wy + 35);
            close_hover = (mx >= wx + ww - 35 && mx <= wx + ww && my >= wy && my <= wy + 35);
            
            if (state.LeftButton) {
                if (!dragging) {
                    if (close_hover) break;
                    if (in_title) { dragging = 1; drag_ox = mx - wx; drag_oy = my - wy; }
                } else {
                    wx = mx - drag_ox; wy = my - drag_oy;
                }
            } else { dragging = 0; }
            needs_render = 1;
        }
        
        EFI_INPUT_KEY k;
        if (in->ReadKeyStroke(in, &k) == EFI_SUCCESS && k.ScanCode == SCAN_ESC) break;
        if (!needs_render) { __asm__ volatile("hlt"); continue; }
        needs_render = 0;
        
        UINT32 bg_col = pix(inf, 20, 60, 90);
        UINTN pixels = stride * gh;
        for (UINTN i = 0; i < pixels; i++) bb[i] = bg_col;
        
        UINT32 shadow = pix(inf, 10, 30, 45);
        for (int y = 0; y < wh; y++) {
            if (wy+y+15 < 0 || wy+y+15 >= (int)gh) continue;
            for (int x = 0; x < ww; x++) {
                if (wx+x+15 < 0 || wx+x+15 >= (int)gw) continue;
                bb[(wy+y+15) * stride + (wx+x+15)] = shadow;
            }
        }
        
        UINT32 win_bg = pix(inf, 245, 245, 245);
        UINT32 title_bg = pix(inf, 40, 40, 40);
        UINT32 close_bg = close_hover ? pix(inf, 255, 60, 60) : pix(inf, 200, 60, 60);
        for (int y = 0; y < wh; y++) {
            if (wy+y < 0 || wy+y >= (int)gh) continue;
            for (int x = 0; x < ww; x++) {
                if (wx+x < 0 || wx+x >= (int)gw) continue;
                if (y < 35) {
                    if (x >= ww - 35) bb[(wy+y) * stride + (wx+x)] = close_bg;
                    else bb[(wy+y) * stride + (wx+x)] = title_bg;
                } else {
                    bb[(wy+y) * stride + (wx+x)] = win_bg;
                }
            }
        }
        
        UINT32 cur_col = pix(inf, 255, 255, 255);
        for (int y = 0; y < 15; y++) {
            for (int x = 0; x < 15; x++) {
                if (x == 0 || y == 0 || x == y) {
                    if (my+y >= 0 && my+y < (int)gh && mx+x >= 0 && mx+x < (int)gw)
                        bb[(my+y) * stride + (mx+x)] = cur_col;
                }
            }
        }
        
        UINT64 *src64 = (UINT64 *)bb;
        UINT64 *dst64 = (UINT64 *)fb;
        UINTN count64 = (stride * gh * 4) / 8;
        while (count64--) { *dst64++ = *src64++; }
    }
    bs->FreePool(bb);
    o->ClearScreen(o);
}

/* --- matrix rain (text console) --- */
static void cmd_matrix(void) {
    EFI_TIME t; rt->GetTime(&t, 0);
    rseed ^= t.Second * 2654435761u + t.Nanosecond + 1;
    /* pick the largest text mode so the rain fills the whole screen */
    INT32 best = o->Mode->Mode; UINTN bc = 0, cc, rr;
    for (INT32 m = 0; m < o->Mode->MaxMode; m++)
        if (o->QueryMode(o, m, &cc, &rr) == EFI_SUCCESS && cc * rr > bc) { bc = cc * rr; best = m; }
    o->SetMode(o, best);
    UINTN cols = 80, rows = 25;
    o->QueryMode(o, best, &cols, &rows);
    if (rows > 1) rows--;                 /* avoid bottom-line scroll */
    if (cols > 512) cols = 512;
    static int drop[512];
    for (UINTN i = 0; i < cols; i++) drop[i] = rnd() % rows;
    o->ClearScreen(o);
    in->Reset(in, 0);
    for (;;) {
        EFI_INPUT_KEY k;
        if (in->ReadKeyStroke(in, &k) == EFI_SUCCESS) break;
        for (UINTN c = 0; c < cols; c++) {
            UINTN r = drop[c];
            o->SetCursorPosition(o, c, r); putc((CHAR16)(0x21 + rnd() % 0x5e));
            UINTN er = (r + rows - 12) % rows;
            o->SetCursorPosition(o, c, er); putc(u' ');
            drop[c] = (r + 1) % rows;
            if ((rnd() & 31) == 0) drop[c] = 0;
        }
        bs->Stall(55000);
    }
    o->ClearScreen(o); o->SetCursorPosition(o, 0, 0);
}

/* boot splash: flash the screen so you can see the display is on and booting */
static void boot_splash(void) {
    EFI_GOP *g = get_gop();
    if (!g) return;
    GOP_MODE_INFO *inf = g->Mode->Info;
    UINT32 w = inf->HorizontalResolution, h = inf->VerticalResolution;
    UINT32 st = inf->PixelsPerScanLine;
    UINT32 *fb = (UINT32 *)g->Mode->FrameBufferBase;
    UINT32 blue = pix(inf, 0, 60, 140);
    for (UINT32 y = 0; y < h; y++)
        for (UINT32 x = 0; x < w; x++) fb[y * st + x] = blue;
    o->SetAttribute(o, 0x1F);            /* white on blue */
    o->SetCursorPosition(o, 2, 1);
    print(u"JOS booting...");
    bs->Stall(800000);                   /* ~0.8 s */
}

/* --- fastfetch-style system info --- */
#define FCOL 22
static void frow(CHAR16 *logo) {          /* print logo, then jump to info column */
    print(logo);
    o->SetCursorPosition(o, FCOL, o->Mode->CursorRow);
}
static void cmd_fetch(void) {
    UINT32 w = 0, h = 0;
    EFI_GOP *g = get_gop();
    if (g) { w = g->Mode->Info->HorizontalResolution; h = g->Mode->Info->VerticalResolution; }
    EFI_TIME t; rt->GetTime(&t, 0);

    frow(u"      _  ___  ____  "); print(u"Jo@JOS\r\n");
    frow(u"     | |/ _ \\/ ___| "); print(u"------------------\r\n");
    frow(u"  _  | | | | \\___ \\ "); print(u"OS: JOS 0.1 (UEFI)\r\n");
    frow(u" | |_| | |_| |___) |"); print(u"Host: "); print(fw_vendor ? fw_vendor : u"unknown"); print(u"\r\n");
    frow(u"  \\___/ \\___/|____/ "); print(u"CPU: "); put_cpu_brand(); print(u"\r\n");
    frow(u"                    "); print(u"Cores: "); printn(cpu_cores()); print(u"\r\n");
    frow(u"                    "); print(u"RAM: "); printn(mem_mb()); print(u" MB free\r\n");
    frow(u"                    "); print(u"Res: "); printn(w); putc(u'x'); printn(h); print(u"\r\n");
    frow(u"                    "); print(u"Date: "); printn(t.Year); putc(u'-'); print2(t.Month);
    putc(u'-'); print2(t.Day); putc(u' '); print2(t.Hour); putc(u':'); print2(t.Minute);
    putc(u':'); print2(t.Second); print(u"\r\n");
}

/* command names for Tab autocomplete */
static CHAR16 *CMDS[] = { u"help", u"echo", u"clear", u"ver", u"ls", u"cat", u"write",
    u"rm", u"mkdir", u"cd", u"boot", u"grep", u"wc", u"head", u"hexdump", u"touch", u"edit", u"run", u"uname", u"whoami", u"pwd",
    u"mem", u"cpu", u"fetch", u"date", u"pci", u"smbios", u"matrix", u"snake", u"gfx", u"view", u"usb", u"fan", u"gui", u"reboot", u"shutdown", 0 };

/* --- oh-my-zsh style inline autosuggestion --- */
#define PROMPT_COL 5          /* "JOS> " */
#define GHOST_ATTR 0x08       /* dark gray on black */
static int prompt_row;
static UINTN slen(CHAR16 *s) { UINTN n = 0; while (s[n]) n++; return n; }
static CHAR16 *suggest(CHAR16 *line, UINTN len) {
        for (UINTN i = 0; i < len; i++) if (line[i] == u' ') return 0;  /* command word only */
    for (int ci = 0; CMDS[ci]; ci++) {
        UINTN i = 0;
        while (i < len && CMDS[ci][i] && CMDS[ci][i] == line[i]) i++;
        if (i == len && CMDS[ci][i]) return CMDS[ci];               /* prefix, has more */
    }
    return 0;
}
static EFI_GUID EFI_USB_IO_PROTOCOL_GUID = { 0x2B2F68D6, 0x0CD2, 0x44CF, {0x8E, 0x8B, 0xBB, 0xA2, 0x0B, 0x1B, 0x5B, 0x75} };
typedef struct {
    unsigned char Length;
    unsigned char DescriptorType;
    UINT16 BcdUSB;
    unsigned char DeviceClass;
    unsigned char DeviceSubClass;
    unsigned char DeviceProtocol;
    unsigned char MaxPacketSize0;
    UINT16 IdVendor;
    UINT16 IdProduct;
    UINT16 BcdDevice;
    unsigned char StrManufacturer;
    unsigned char StrProduct;
    unsigned char StrSerialNumber;
    unsigned char NumConfigurations;
} EFI_USB_DEVICE_DESCRIPTOR;
typedef struct _EFI_USB_IO_PROTOCOL {
    void *UsbControlTransfer;
    void *UsbBulkTransfer;
    void *UsbAsyncInterruptTransfer;
    void *UsbSyncInterruptTransfer;
    void *UsbIsochronousTransfer;
    void *UsbAsyncIsochronousTransfer;
    EFI_STATUS (*UsbGetDeviceDescriptor)(struct _EFI_USB_IO_PROTOCOL *This, EFI_USB_DEVICE_DESCRIPTOR *DeviceDescriptor);
} EFI_USB_IO_PROTOCOL;

static void cmd_usb(void) {
    UINTN num_handles = 0;
    EFI_HANDLE *handles = 0;
    
    // ByProtocol = 2
    if (bs->LocateHandleBuffer(2, &EFI_USB_IO_PROTOCOL_GUID, 0, &num_handles, &handles) == EFI_SUCCESS) {
        print(u"Found "); printn(num_handles); print(u" USB endpoints:\r\n");
        for (UINTN i = 0; i < num_handles; i++) {
            EFI_USB_IO_PROTOCOL *usb = 0;
            // EFI_OPEN_PROTOCOL_GET_PROTOCOL = 2
            if (bs->OpenProtocol(handles[i], &EFI_USB_IO_PROTOCOL_GUID, (void**)&usb, image, 0, 2) == EFI_SUCCESS) {
                EFI_USB_DEVICE_DESCRIPTOR desc;
                if (usb->UsbGetDeviceDescriptor(usb, &desc) == EFI_SUCCESS) {
                    print(u"  USB Device - Vendor: 0x"); printhex(desc.IdVendor, 4);
                    print(u" Product: 0x"); printhex(desc.IdProduct, 4);
                    print(u" Class: 0x"); printhex(desc.DeviceClass, 2);
                    
                    if (desc.DeviceClass == 0xE0) print(u" (Wireless/Bluetooth)\r\n");
                    else if (desc.DeviceClass == 0x09) print(u" (Hub)\r\n");
                    else if (desc.DeviceClass == 0x03) print(u" (HID)\r\n");
                    else if (desc.DeviceClass == 0x00) print(u" (Defined in Interfaces)\r\n");
                    else print(u"\r\n");
                }
            }
        }
        bs->FreePool(handles);
    } else {
        print(u"No USB devices found or USB I/O protocol not supported by firmware.\r\n");
    }
}

static void render(CHAR16 *line, UINTN len) {
    o->SetCursorPosition(o, PROMPT_COL, prompt_row);
    o->SetAttribute(o, ATTR);
    for (int i = 0; i < 50; i++) putc(u' ');            /* wipe old line + ghost */
    o->SetCursorPosition(o, PROMPT_COL, prompt_row);
    for (UINTN i = 0; i < len; i++) putc(line[i]);      /* typed text (green) */
    CHAR16 *s = suggest(line, len);
    if (s) { o->SetAttribute(o, GHOST_ATTR); print(s + len); o->SetAttribute(o, ATTR); }
    o->SetCursorPosition(o, PROMPT_COL + (UINT32)len, prompt_row);  /* cursor after typed */
}

static int jasm_reg(char *s, int *regs, int *labels) {
    if (s[0] == ':' && s[1] >= 'A' && s[1] <= 'Z') return labels[s[1] - 'A'];
    if (s[0] >= 'A' && s[0] <= 'Z') return regs[s[0] - 'A'];
    int v = 0, i = 0, sign = 1;
    if (s[0] == '-') { sign = -1; i++; }
    for (; s[i] >= '0' && s[i] <= '9'; i++) v = v * 10 + (s[i] - '0');
    return v * sign;
}

static char jasm_lines[1024][64];
static void cmd_run(CHAR16 *args) {
    int flen = 0; while (args[flen] && args[flen] != u' ') flen++;
    if (!flen) { print(u"usage: run FILE\r\n"); return; }
    
    EFI_FILE_PROTOCOL *root = open_cwd();
    if (!root) return;
    EFI_FILE_PROTOCOL *f;
    if (root->Open(root, &f, args, 1, 0) != EFI_SUCCESS) { print(u"run: file not found\r\n"); root->Close(root); return; }
    
    int num_lines = 0, col = 0;
    char buf[1024]; UINTN sz = sizeof(buf);
    while (f->Read(f, &sz, buf) == EFI_SUCCESS && sz > 0) {
        for (UINTN i = 0; i < sz; i++) {
            if (buf[i] == '\n') {
                jasm_lines[num_lines][col] = 0;
                num_lines++; col = 0;
                if (num_lines >= 1024) break;
            } else if (buf[i] != '\r') {
                if (col < 63) jasm_lines[num_lines][col++] = buf[i];
            }
        }
        if (num_lines >= 1024) break;
        sz = sizeof(buf);
    }
    if (col > 0 && num_lines < 1024) { jasm_lines[num_lines][col] = 0; num_lines++; }
    f->Close(f); root->Close(root);
    
    int regs[26] = {0};
    int labels[26] = {0};
    
    // First pass: resolve labels
    for (int i = 0; i < num_lines; i++) {
        char *l = jasm_lines[i];
        while (*l == ' ' || *l == '\t') l++;
        if (l[0] == ':' && l[1] >= 'A' && l[1] <= 'Z') labels[l[1] - 'A'] = i;
    }
    
    int pc = 0;
    while (pc < num_lines) {
        char *l = jasm_lines[pc];
        while (*l == ' ' || *l == '\t') l++;
        if (!*l || *l == '#' || *l == ':') { pc++; continue; }
        
        char t[4][32] = {0};
        int tcnt = 0, ti = 0;
        for (int i = 0; l[i]; i++) {
            if (l[i] == ' ' || l[i] == ',' || l[i] == '\t') {
                if (ti > 0) { t[tcnt][ti] = 0; tcnt++; ti = 0; if (tcnt >= 4) break; }
            } else {
                if (ti < 31) t[tcnt][ti++] = l[i];
            }
        }
        if (ti > 0 && tcnt < 4) { t[tcnt][ti] = 0; tcnt++; }
        
        char *op = t[0];
        int r = t[1][0] - 'A';
        if (r < 0 || r > 25) r = 0;
        
        #define O(x) (op[0]==x[0] && op[1]==x[1] && op[2]==x[2])
        
        if (O("SET")) regs[r] = jasm_reg(t[2], regs, labels);
        else if (O("ADD")) regs[r] += jasm_reg(t[2], regs, labels);
        else if (O("SUB")) regs[r] -= jasm_reg(t[2], regs, labels);
        else if (O("MUL")) regs[r] *= jasm_reg(t[2], regs, labels);
        else if (O("DIV")) { int v = jasm_reg(t[2], regs, labels); if (v) regs[r] /= v; }
        else if (O("MOD")) { int v = jasm_reg(t[2], regs, labels); if (v) regs[r] %= v; }
        else if (O("JMP")) pc = jasm_reg(t[1], regs, labels) - 1;
        else if (O("JEQ")) { if (regs[r] == jasm_reg(t[2], regs, labels)) pc = jasm_reg(t[3], regs, labels) - 1; }
        else if (O("JNE")) { if (regs[r] != jasm_reg(t[2], regs, labels)) pc = jasm_reg(t[3], regs, labels) - 1; }
        else if (O("JLT")) { if (regs[r] < jasm_reg(t[2], regs, labels)) pc = jasm_reg(t[3], regs, labels) - 1; }
        else if (O("JGT")) { if (regs[r] > jasm_reg(t[2], regs, labels)) pc = jasm_reg(t[3], regs, labels) - 1; }
        else if (O("PRN")) { printn(jasm_reg(t[1], regs, labels)); print(u"\r\n"); }
        else if (O("PRC")) putc((CHAR16)jasm_reg(t[1], regs, labels));
        else if (O("SLP")) bs->Stall(jasm_reg(t[1], regs, labels) * 1000);
        else if (O("HLT")) break;
        else { print(u"run: syntax error at line "); printn(pc + 1); print(u"\r\n"); break; }
        
        pc++;
        EFI_INPUT_KEY k;
        if (in->ReadKeyStroke(in, &k) == EFI_SUCCESS && k.ScanCode == SCAN_ESC) {
            print(u"\r\n[halted]\r\n"); break;
        }
    }
}

static void cmd_help(void) {
    print(u"========================= JOS 0.1 COMMAND REFERENCE =========================\r\n");
    print(u" [FILE SYSTEM]                            [TEXT & EDITING]\r\n");
    print(u"  ls       List directory contents         cat      Print file contents\r\n");
    print(u"  cd       Change directory                edit     Full-screen text editor\r\n");
    print(u"  pwd      Print working directory         grep     Search file for string\r\n");
    print(u"  mkdir    Create a new directory          hexdump  Hexadecimal file dump\r\n");
    print(u"  rm       Delete a file/directory         wc       Count lines/words/bytes\r\n");
    print(u"  touch    Create an empty file            run      Execute JOS Assembly\r\n");
    print(u"\r\n");
    print(u" [SYSTEM & HARDWARE]                      [GRAPHICS & TOYS]\r\n");
    print(u"  fetch    Show JOS system info            view     High-res image viewer\r\n");
    print(u"  cpu      CPU identification              gfx      life/mandel/bliss/colors\r\n");
    print(u"  mem      Show memory map & usage         matrix   Digital rain\r\n");
    print(u"  pci      List all PCI devices            snake    Play text-mode snake\r\n");
    print(u"  usb      Scan & list USB devices         gui      Graphical Interface\r\n");
    print(u"  smbios   SMBIOS/DMI hardware info        fan      Detect cooling fans\r\n");
    print(u"  date     Show UEFI RTC time              reboot   Reboot system\r\n");
    print(u"  shutdown Power off computer\r\n");
    print(u"\r\n");
    print(u" [REAL LINUX]\r\n");
    print(u"  boot     Chainload real Linux (kernel+Forshell+busybox+X11/i3).\r\n");
    print(u"           Inside: startgui launches the desktop (random wallpaper\r\n");
    print(u"           via /esp or /persist, i3 window manager, xterm).\r\n");
    print(u"=============================================================================\r\n");
}

static void run(CHAR16 *line) {
    CHAR16 *args = line;
    while (*args && *args != u' ') args++;
    if (*args) { *args = 0; args++; }

    if (streq(line, u"")) {
    } else if (streq(line, u"help") || streq(line, u"man")) { cmd_help(); }
    else if (streq(line, u"echo"))  { print(args); print(u"\r\n"); }
    else if (streq(line, u"clear"))   { o->ClearScreen(o); o->SetCursorPosition(o, 0, 0); }
    else if (streq(line, u"ver"))     { print(u"JOS 0.1 - UEFI shell by Jo\r\n"); }
    else if (streq(line, u"ls"))      { cmd_ls(); }
    else if (streq(line, u"cat"))     { cmd_cat(args); }
    else if (streq(line, u"write"))   { cmd_write(args); }
    else if (streq(line, u"rm"))      { cmd_rm(args); }
    else if (streq(line, u"mkdir"))   { cmd_mkdir(args); }
    else if (streq(line, u"cd"))      { cmd_cd(args); }
    else if (streq(line, u"boot"))    { cmd_boot(); }
    else if (streq(line, u"grep"))    { cmd_grep(args); }
    else if (streq(line, u"wc"))      { cmd_wc(args); }
    else if (streq(line, u"head"))    { cmd_head(args); }
    else if (streq(line, u"hexdump")) { cmd_hexdump(args); }
    else if (streq(line, u"touch"))   { cmd_touch(args); }
    else if (streq(line, u"edit"))    { cmd_edit(args); }
    else if (streq(line, u"run"))     { cmd_run(args); }
    else if (streq(line, u"usb"))     { cmd_usb(); }
    else if (streq(line, u"fan"))     { cmd_fan(); }
    else if (streq(line, u"gui"))     { cmd_gui(); }
    else if (streq(line, u"uname"))   { print(u"JOS 0.1 x86_64 UEFI\r\n"); }
    else if (streq(line, u"whoami"))  { print(u"root\r\n"); }
    else if (streq(line, u"pwd"))     { putc(u'/');
        for (int i = 0; cwd[i]; i++) putc(cwd[i] == u'\\' ? u'/' : cwd[i]);
        print(u"\r\n"); }
    else if (streq(line, u"mem"))     { cmd_mem(); }
    else if (streq(line, u"cpu"))     { cmd_fetch(); }
    else if (streq(line, u"fetch"))   { cmd_fetch(); }
    else if (streq(line, u"date"))    { cmd_date(); }
    else if (streq(line, u"pci"))     { cmd_pci(); }
    else if (streq(line, u"smbios"))  { cmd_smbios(); }
    else if (streq(line, u"matrix"))  { cmd_matrix(); }
    else if (streq(line, u"gfx"))     { cmd_gfx(args); }
    else if (streq(line, u"view"))    { cmd_view(args); }
    else if (streq(line, u"snake"))   { cmd_snake(); }
    else if (streq(line, u"reboot"))  { rt->ResetSystem(0, 0, 0, 0); }
    else if (streq(line, u"shutdown")){ rt->ResetSystem(2, 0, 0, 0); }
    else if (streq(line, u"sudo"))    { print(u"no kernel here: no users or processes, so no sudo\r\n"); }
    else { print(u"unknown command: "); print(line); print(u"\r\n"); }
}

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *ST) {
    o = ST->ConOut; in = ST->ConIn;
    rt = ST->RuntimeServices; bs = ST->BootServices; image = ImageHandle;
    fw_vendor = ST->FirmwareVendor; systab = ST;

    boot_splash();

    /* Maximize text resolution */
    INT32 best = o->Mode->Mode; UINTN bc = 0, cc, rr;
    for (INT32 m = 0; m < o->Mode->MaxMode; m++)
        if (o->QueryMode(o, m, &cc, &rr) == EFI_SUCCESS && cc * rr > bc) { bc = cc * rr; best = m; }
    o->SetMode(o, best);

    o->Reset(o, 0);
    o->SetAttribute(o, ATTR);
    o->ClearScreen(o);
    o->SetCursorPosition(o, 0, 0);
    print(u"      _  ___  ____  \r\n");
    print(u"     | |/ _ \\/ ___| \r\n");
    print(u"  _  | | | | \\___ \\ \r\n");
    print(u" | |_| | |_| |___) |\r\n");
    print(u"  \\___/ \\___/|____/ \r\n");
    print(u"Hello OS by Jo\r\n");
    print(u"Type 'help' for commands.\r\n");
    in->Reset(in, 0);

    CHAR16 line[LINE_MAX];
    CHAR16 hist[HIST_MAX][LINE_MAX];
    int hcount = 0, hpos = 0;
    UINTN len = 0;
    print(u"JOS> "); prompt_row = o->Mode->CursorRow; render(line, 0);
    o->EnableCursor(o, 0);
    EFI_TIME t;
    int cursor_on = 1;
    for (;;) {
        EFI_INPUT_KEY k;
        if (in->ReadKeyStroke(in, &k) != EFI_SUCCESS) {
            rt->GetTime(&t, 0);
            int blink = t.Second % 2;
            if (blink != cursor_on) {
                cursor_on = blink;
                o->SetCursorPosition(o, PROMPT_COL + (UINT32)len, prompt_row);
                o->SetAttribute(o, ATTR);
                putc(cursor_on ? u'_' : u' ');
            }
            __asm__ volatile("hlt");
            continue;
        }

        /* erase cursor */
        o->SetCursorPosition(o, PROMPT_COL + (UINT32)len, prompt_row);
        putc(u' ');

        UINT16 sc = k.ScanCode; CHAR16 c = k.UnicodeChar;

        if (c == u'\r') {                                   /* run typed text */
            o->SetCursorPosition(o, PROMPT_COL + (UINT32)len, prompt_row);
            for (int i = 0; i < 40; i++) putc(u' ');        /* erase ghost */
            o->SetCursorPosition(o, PROMPT_COL + (UINT32)len, prompt_row);
            print(u"\r\n");
            line[len] = 0;
            if (len > 0) {
                for (UINTN j = 0; j <= len; j++) hist[hcount % HIST_MAX][j] = line[j];
                hcount++;
            }
            hpos = hcount;
            run(line);
            len = 0;
            print(u"JOS> "); prompt_row = o->Mode->CursorRow; render(line, 0);
        } else if (c == 0x08) {                             /* backspace */
            if (len > 0) len--;
            render(line, len);
        } else if (sc == SCAN_RIGHT || c == 0x09) {         /* accept suggestion (-> / Tab) */
            CHAR16 *s = suggest(line, len);
            if (s) { len = slen(s); for (UINTN i = 0; i < len; i++) line[i] = s[i]; }
            render(line, len);
        } else if (c == 0 && (sc == SCAN_UP || sc == SCAN_DOWN)) {   /* history */
            int lo = hcount - HIST_MAX; if (lo < 0) lo = 0;
            if (sc == SCAN_UP && hpos > lo) hpos--;
            else if (sc == SCAN_DOWN && hpos < hcount) hpos++;
            
            len = 0;
            if (hpos < hcount) {
                CHAR16 *h = hist[hpos % HIST_MAX];
                while (h[len]) { line[len] = h[len]; len++; }
            }
            render(line, len);
        } else if (c >= u' ' && len < LINE_MAX - 1) {       /* typed char */
            line[len++] = c;
            render(line, len);
        }

        /* redraw cursor */
        cursor_on = 1;
        o->SetCursorPosition(o, PROMPT_COL + (UINT32)len, prompt_row);
        o->SetAttribute(o, ATTR);
        putc(u'_');
    }
    return 0;
}
