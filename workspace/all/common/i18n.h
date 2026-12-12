#ifndef NEXTUI_I18N_H
#define NEXTUI_I18N_H

#ifdef __cplusplus
extern "C" {
#endif
#include "config.h"
#ifdef __cplusplus
}
#endif

/* Only use this for UI-owned text, never for file names or core-provided text. */
#define TR(en, fr) (CFG_getLanguage() == 1 ? (fr) : (en))

#endif
