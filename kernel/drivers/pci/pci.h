#ifndef RADISHOS_KERNEL_DRIVERS_PCI_PCI_H
#define RADISHOS_KERNEL_DRIVERS_PCI_PCI_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint8_t bus,device,function,class_code,subclass,prog_if,header_type;
    uint16_t vendor_id,device_id;
} pci_device_t;
bool pci_init(void);
size_t pci_device_count(void);
const pci_device_t *pci_device_get(size_t index);
#endif
