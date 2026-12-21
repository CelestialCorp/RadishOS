# Driver kernel bootstrap

M1 include soltanto il driver UART COM1 in polling, usato per diagnostica
seriale prima dell'inizializzazione degli interrupt.

Non sono implementati IRQ, MMIO, DMA, PCI o un framework generale di driver.
La scelta tra driver kernel-space e user-space resta rinviata come deciso
dal fondatore. Il framebuffer resta opzionale e non fa parte dei criteri
minimi di boot M1.
