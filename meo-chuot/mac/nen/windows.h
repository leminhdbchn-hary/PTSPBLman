// Vài kiểu và hàm Windows mà phần dùng chung (rong.h, meo.h, dong.h) cần, viết lại cho macOS.
#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef uint8_t BYTE; typedef uint16_t WORD; typedef uint32_t DWORD, UINT; typedef int32_t LONG, INT; typedef float REAL;
typedef const wchar_t *LPCWSTR; typedef void *HINSTANCE; typedef int HWND;
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#define WINAPI
struct POINT { int x, y; };

// ---- Luồng ----
struct Luong { std::thread t; std::atomic<bool> xong{false}; };
typedef Luong *HANDLE;
enum : DWORD { INFINITE = 0xFFFFFFFF, WAIT_OBJECT_0 = 0, WAIT_TIMEOUT = 258 };
inline HANDLE CreateThread(void *, size_t, DWORD (*f)(void *), void *p, DWORD, DWORD *) { Luong *l = new Luong; l->t = std::thread([=] { f(p); l->xong = true; }); return l; }
inline DWORD WaitForSingleObject(HANDLE l, DWORD cho) { if (!cho && !l->xong) return WAIT_TIMEOUT; if (l->t.joinable()) l->t.join(); return WAIT_OBJECT_0; }
inline void WaitForMultipleObjects(int n, HANDLE *l, int, DWORD cho) { for (int i = 0; i < n; i++) WaitForSingleObject(l[i], cho); }
inline void CloseHandle(HANDLE l) { if (l->t.joinable()) l->t.join(); delete l; }
inline LONG InterlockedIncrement(volatile LONG *v) { return __sync_add_and_fetch(v, 1); }
struct SYSTEM_INFO { DWORD dwNumberOfProcessors; };
inline void GetSystemInfo(SYSTEM_INFO *s) { s->dwNumberOfProcessors = (DWORD)std::max(1u, std::thread::hardware_concurrency()); }

// ---- Tài nguyên: file khung/ nằm trong gói .app, mở bằng mmap và giữ tới khi thoát ----
struct TaiNguyen { const BYTE *d; DWORD n; };
typedef const TaiNguyen *HRSRC;
#define MAKEINTRESOURCEW(i) ((LPCWSTR)(uintptr_t)(i))
#define RT_RCDATA MAKEINTRESOURCEW(10)
inline std::string &thuMucKhung() { static std::string s; return s; }
inline HRSRC FindResourceW(HINSTANCE, LPCWSTR ma, LPCWSTR) {
    static const char *TEN[] = {"dung", "ngoi", "ngu", "ngoixuong", "nguxuong", "dap", "choang", "ngat", "nam", "lan", "di", "bay"};   // thứ tự của enum Clip
    static TaiNguyen kho[2000]; const unsigned m = (unsigned)(uintptr_t)ma; if (m >= 2000 || m % 100 >= 12) return nullptr;
    TaiNguyen &t = kho[m]; if (t.d) return &t;
    const int f = open((thuMucKhung() + "/" + std::to_string(m / 100) + "-" + TEN[m % 100] + ".khung").c_str(), O_RDONLY); if (f < 0) return nullptr;
    struct stat st; void *p = fstat(f, &st) || !st.st_size ? MAP_FAILED : mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE, f, 0); close(f);
    if (p == MAP_FAILED) return nullptr;
    t.n = (DWORD)st.st_size; t.d = (const BYTE *)p; return &t;
}
inline HRSRC LoadResource(HINSTANCE, HRSRC r) { return r; }
inline const void *LockResource(HRSRC r) { return r->d; }
inline DWORD SizeofResource(HINSTANCE, HRSRC r) { return r->n; }
