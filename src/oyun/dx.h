/*
 * DirectDraw nesnelerinin karşılıkları (platform katmanı üzerine ince bir kat).
 *
 *   PSLOT(0x4349a8) IDirectDraw         -> dx_ddraw() (boş olmayan bir işaret; nesne yok)
 *   PSLOT(0x4349ac) birincil yüzey      -> plat_screen()
 *   PSLOT(0x4349b0) arka tampon         -> dx_back()   (Flip ile birincille yer değiştirir)
 *   PSLOT(0x4349b4) ve diğer yüzeyler   -> dds_create(w, h)
 *   PSLOT(0x4349b8) palet               -> dx_palette() (işaret); SetEntries -> plat_set_palette
 *   PSLOT(0x4349bc) clipper             -> dx_clipper() (işaret); kırpmalı kopya dds_blt_clipped
 */
#ifndef DXB_DX_H
#define DXB_DX_H
#include "plat.h"

#ifdef __cplusplus
extern "C" {
#endif

void   *dx_ddraw(void);
DDSurf *dx_back(void);
void   *dx_palette(void);
void   *dx_clipper(void);
/* IDirectDrawSurface::Flip: arka tamponu öne alır ve ekrana basar */
void    dx_flip(void);
/* Flip kullanılmayan kiplerde (pencere kipi) birincil yüzeyi ekrana bas */
void    dx_present(void);

#ifdef __cplusplus
}
#endif
#endif
