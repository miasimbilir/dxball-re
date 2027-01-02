/* Extra feature (not in the original): ball light, see ek_light.c */
#ifndef DXB_EK_LIGHT_H
#define DXB_EK_LIGHT_H
void light_enable(int on);
void light_frame(void);   /* called before every presented frame */
#endif
