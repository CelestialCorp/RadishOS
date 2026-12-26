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

/* Configuration space access via CF8/CFC (M5f). Reads of any size
 * go through a32-bit aligned access; writes are32-bit only (BAR
 * sizing) and must stay32-bit aligned. */
uint32_t pci_config_read32(uint8_t bus, uint8_t device, uint8_t function,
                           uint8_t offset);
uint16_t pci_config_read16(uint8_t bus, uint8_t device, uint8_t function,
                           uint8_t offset);
uint8_t pci_config_read8(uint8_t bus, uint8_t device, uint8_t function,
                         uint8_t offset);
void pci_config_write32(uint8_t bus, uint8_t device, uint8_t function,
                        uint8_t offset, uint32_t value);

/* Find a device by vendor/device id; returns its index in the
 * enumerated list or SIZE_MAX when absent. */
size_t pci_find_device(uint16_t vendor_id, uint16_t device_id);
#endif
