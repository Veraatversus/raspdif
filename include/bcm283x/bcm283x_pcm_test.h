#ifndef BCM283X_PCM_TEST_H
#define BCM283X_PCM_TEST_H

#include <stdint.h>

// PCM Register definitions
#define PCM_CS_A_EN         (1 << 0)
#define PCM_CS_A_TXCLR      (1 << 3)
#define PCM_MODE_FLEN_MASK  0x3ff
#define PCM_MODE_I2S        1
#define PCM_MODE_CLK_DIS    (1 << 28)
#define PCM_INT_TX          (1 << 4)

void PCM_Init(void);
void PCM_SetSampleRate(uint32_t rate);
void PCM_Enable(void);
void PCM_Disable(void);
uint32_t PCM_GetTxFIFOLevel(void);
void PCM_EnableInterrupt(uint32_t interrupt);
void PCM_DisableInterrupt(uint32_t interrupt);

#endif // BCM283X_PCM_TEST_H