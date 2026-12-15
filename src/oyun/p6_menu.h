/* p6: menü, yüksek skor, giriş/jenerik ekranı, durum makinesi (0x409410-0x40b2d0) */
#ifndef DXB_P6_MENU_H
#define DXB_P6_MENU_H
#include <stdint.h>

void    sub_409410(void);
void    sub_409510(void);
void    sub_4096a0(void);
void    sub_4098e0(int32_t c);
void    sub_409900(void);
void    sub_409a30(void);
int32_t sub_409a70(char *ad, uint32_t skor);
void    sub_409bb0(void);
void    sub_409f80(int32_t c);
void    sub_40a0b0(void);
void    sub_40a200(void);
void    sub_40a510(void);
void    sub_40a5f0(int32_t c);
void    sub_40a610(int32_t a);
void    sub_40a6c0(void);
void    sub_40a780(void);
void    sub_40a850(void);
void    sub_40a970(void);
void    sub_40aa50(void);
void    sub_40aaa0(void);
void    sub_40aad0(void);
void    sub_40ab10(void);
void    sub_40abf0(int32_t vk);
void    sub_40ac60(void);
void    sub_40aca0(int32_t a);
void    sub_40ad10(void);
int32_t sub_40ae20(int32_t n);
void    sub_40ae30(void);
void    sub_40ae50(int32_t a);
void    sub_40ae80(void);
void    sub_40af80(void);
void    sub_40b1f0(void);
void    sub_40b2a0(int32_t c);

#endif
