#include <dolphin/types.h>

// The compressor's gain table (3360 u16 values, declared as u16 in __ax.h). Its bytes are
// extracted from main.dol at build time (config.yml), so they stay out of the repository.
u8 __AXCompressorTable[3360 * 2] ATTRIBUTE_ALIGN(32) = {
#include "dolphin/ax/AXCompressorTable.inc"
};
