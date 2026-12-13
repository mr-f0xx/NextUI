#ifndef NEXTUI_I18N_H
#define NEXTUI_I18N_H

#ifdef __cplusplus
extern "C" {
#endif
#include "config.h"
#ifdef __cplusplus
}
#endif

#include "i18n_catalog.h"

/* Only use this for UI-owned text, never for file names or core-provided text. */
#define TR(en, fr) ((char *)I18N_text((en), (fr), CFG_getLanguage()))

#endif
