// Cầu nối giữa phần cử động (loi.cpp) và phần macOS (app.mm). Toạ độ: nửa điểm màn hình (điểm ảnh Retina), y hướng xuống, gốc ở góc trên trái màn hình chính.
#pragma once
#include <cstdint>
// app.mm lo
bool macChuot(int &x, int &y);
unsigned macNut();                      // bit 0: trái, bit 1: phải
double macKipNhay();                    // khoảng cách tối đa giữa hai cú nháy (giây)
void macHinh(int lop, const uint32_t *px, int w, int h, int x, int y, uint8_t alpha);    // lop: 1 bé, 2 bóng
// loi.cpp lo
void beBatDau(const char *thuMuc, int ma, int co);
void beNhip();
bool beYen();
void beCuon(bool len);
void beNut(bool traiXuong, bool phaiXuong, bool phaiNha);
int beSo(); const wchar_t *beTen(int i); int beMa(int i);
int beChon(); void beDoi(int i);
int beCo(); void beDoiCo(int i);
bool beAn(); void beDoiAn();
bool beNghi(); void beDoiNghi();
