/* Tüm çevrilmiş oyun kodunun ortak başlığı. */
#ifndef DXB_OYUN_H
#define DXB_OYUN_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plat.h"
#include "mem.h"
#include "crt.h"
#include "dx.h"
#include "ceviri.h"
#include "ek_boards.h"

/* Parça başlıkları: her parça yalnız kendi işlevlerinin bildirimlerini yazar. */
#if __has_include("p1_cizim.h")
#include "p1_cizim.h"
#endif
#if __has_include("p2_ses.h")
#include "p2_ses.h"
#endif
#if __has_include("p3_oyun1.h")
#include "p3_oyun1.h"
#endif
#if __has_include("p4_oyun2.h")
#include "p4_oyun2.h"
#endif
#if __has_include("p5_oyun3.h")
#include "p5_oyun3.h"
#endif
#if __has_include("p6_menu.h")
#include "p6_menu.h"
#endif
#if __has_include("p7_sistem.h")
#include "p7_sistem.h"
#endif

/* WM_CLOSE / PostQuitMessage karşılığı: ana döngü bu bayrağa bakar (p7 tanımlar) */
extern int g_cikis_istegi;

#endif
