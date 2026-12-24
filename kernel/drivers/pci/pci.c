#include "pci.h"
#include "arch/x86_64/cpu/io.h"
#define PCI_CONFIG_ADDRESS 0x0cf8u
#define PCI_CONFIG_DATA 0x0cfcu
#define PCI_MAX_DEVICES 256u
static pci_device_t devices[PCI_MAX_DEVICES];
static size_t device_count;
static bool initialized;
static bool config_read(uint8_t bus,uint8_t dev,uint8_t fn,uint8_t offset,uint32_t *value)
{
    if(value==0 || dev>=32u || fn>=8u || (offset&3u)!=0)return false;
    uint32_t address=0x80000000u|((uint32_t)bus<<16)|
        ((uint32_t)dev<<11)|((uint32_t)fn<<8)|(offset&0xfcu);
    outl(PCI_CONFIG_ADDRESS,address);*value=inl(PCI_CONFIG_DATA);return true;
}
static bool config_write(uint8_t bus,uint8_t dev,uint8_t fn,uint8_t offset,uint32_t value)
{
    if(dev>=32u || fn>=8u || (offset&3u)!=0)return false;
    uint32_t address=0x80000000u|((uint32_t)bus<<16)|
        ((uint32_t)dev<<11)|((uint32_t)fn<<8)|(offset&0xfcu);
    outl(PCI_CONFIG_ADDRESS,address);outl(PCI_CONFIG_DATA,value);return true;
}

uint32_t pci_config_read32(uint8_t bus,uint8_t device,uint8_t function,uint8_t offset)
{
    uint32_t value=0xffffffffu;
    (void)config_read(bus,device,function,offset,&value);
    return value;
}
uint16_t pci_config_read16(uint8_t bus,uint8_t device,uint8_t function,uint8_t offset)
{
    uint32_t value=pci_config_read32(bus,device,function,offset&0xfcu);
    return (uint16_t)(value>>((offset&2u)*8u));
}
uint8_t pci_config_read8(uint8_t bus,uint8_t device,uint8_t function,uint8_t offset)
{
    uint32_t value=pci_config_read32(bus,device,function,offset&0xfcu);
    return (uint8_t)(value>>((offset&3u)*8u));
}
void pci_config_write32(uint8_t bus,uint8_t device,uint8_t function,uint8_t offset,uint32_t value)
{
    (void)config_write(bus,device,function,offset,value);
}
size_t pci_find_device(uint16_t vendor_id,uint16_t device_id)
{
    for(size_t i=0;i<device_count;++i)
        if(devices[i].vendor_id==vendor_id && devices[i].device_id==device_id)
            return i;
    return SIZE_MAX;
}
static void inspect_function(uint8_t bus,uint8_t dev,uint8_t fn)
{
    uint32_t id=0,class_reg=0,header=0;
    if(!config_read(bus,dev,fn,0,&id) || (id&0xffffu)==0xffffu)return;
    if(!config_read(bus,dev,fn,8,&class_reg) ||
       !config_read(bus,dev,fn,0x0cu,&header))return;
    if(device_count>=PCI_MAX_DEVICES)return;
    pci_device_t *item=&devices[device_count++];
    item->bus=bus;item->device=dev;item->function=fn;
    item->vendor_id=(uint16_t)id;item->device_id=(uint16_t)(id>>16);
    item->prog_if=(uint8_t)(class_reg>>8);
    item->subclass=(uint8_t)(class_reg>>16);
    item->class_code=(uint8_t)(class_reg>>24);
    item->header_type=(uint8_t)(header>>16);
}
bool pci_init(void)
{
    device_count=0;initialized=false;
    for(uint32_t bus=0;bus<256u;++bus){
        for(uint8_t dev=0;dev<32u;++dev){
            uint32_t id=0,header=0;
            if(!config_read((uint8_t)bus,dev,0,0,&id) || (id&0xffffu)==0xffffu)continue;
            inspect_function((uint8_t)bus,dev,0);
            if(!config_read((uint8_t)bus,dev,0,0x0cu,&header))continue;
            if(((header>>16)&0x80u)!=0){
                for(uint8_t fn=1;fn<8u;++fn)inspect_function((uint8_t)bus,dev,fn);
            }
        }
    }
    initialized=true;return true;
}
size_t pci_device_count(void){return initialized?device_count:0;}
const pci_device_t *pci_device_get(size_t index)
{
    return initialized && index<device_count?&devices[index]:0;
}
