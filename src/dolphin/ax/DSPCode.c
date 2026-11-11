#include <dolphin/types.h>

// The AX DSP microcode (AX_DSP_SLAVE_LENGTH u16 words, declared as u16 in ax.h). Samurai Jack's
// is a different build from the 2004 SDK's. Its bytes are extracted from main.dol at build time
// (config.yml), so they stay out of the repository.
u16 axDspSlaveLength = 0x1EC0;

u8 axDspSlave[0x1EC0] ATTRIBUTE_ALIGN(32) = {
#include "dolphin/ax/axDspSlave.inc"
};
