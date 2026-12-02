#include "xhci.h"

// XHCI specification:
// https://www.intel.com/content/dam/www/public/us/en/documents/technical-specifications/extensible-host-controler-interface-usb-xhci.pdf


void laad_xhci(pci_class* xhci_device)
{
    //
    // Schakel bus mastering in
    //
    pci_enable_busmastering(xhci_device->bus, xhci_device->slot, xhci_device->function);
    
    uint64_t bar_address = xhci_device->bar0 & 0xFFFFFFF0;
    if ((xhci_device->bar0 & 0x6) == 0x4) { 
        bar_address |= ((uint64_t)xhci_device->bar1) << 32;
    }

    define_linear_memory_block((void*)(uintptr_t)(bar_address),1);
    XHCIControllerSession* session = xhci_allocate_new_session();
    session->pci_device = xhci_device;
    session->base_xhci_address = (void*)(uintptr_t)(bar_address);
    // printk("XHCI is beschikbaar op IRQ %d met BAR0 %x \n", xhci_device->interrupt, session->base_xhci_address);
    
    #ifdef XHCI_CHECK_INTERNALS
        uint32_t segcnt = ERSTSZ(0); // Aantal segmenten - 1
        uint32_t oldad = ERSTBA_L(0);
        uint32_t cr1 = CRCR_L;
        uint32_t *oppa;
        uint32_t coc = 50;
        printd("Het XHCI EFI event ring systeem bevat %d segmenten en heeft als address %x [cr1:%x|x]\n",segcnt,oldad,cr1);
        if(oldad==0xFFFFFFFF){
            oppa = (uint32_t*) (((uint64_t) cr1) & 0xFFFFFFFFFFFFFFE0);
        }else{
            XHCIEventRingSegmentTable* erst = (XHCIEventRingSegmentTable*) (uint64_t) oldad;
            printd("@ segment size: %d op address %x \n",erst->ring_segment_size,erst->ring_segment_base_address_low);
            coc = erst->ring_segment_size;erst->ring_segment_size;
            oppa = (uint32_t*) (uint64_t) erst->ring_segment_base_address_low;
        }
        
        uint32_t f = 0;
        for(uint32_t i = 0 ; i < coc ; i++){
            uint32_t aa = oppa[(i*4)+0];
            uint32_t ab = oppa[(i*4)+1];
            uint32_t ac = oppa[(i*4)+2];
            uint32_t ad = oppa[(i*4)+3];
            // if( (ad & 0x1) == XHCI_CRCS_DEFAULT_CYCLE_STATE ){
                uint8_t event_type = (ad >> 10) & 0x3F;
                if(event_type){
                    if(oldad==0xFFFFFFFF){
                        printd("|%d",event_type);f++;
                    }else if(event_type==33){
                        uint32_t* eppa = (uint32_t*) (uint64_t) aa;
                        event_type = (eppa[3] >> 10) & 0x3F;
                        printd("[%x] %d",aa,event_type);f++;
                    }
                }
            // }
        }
        printd("@%d ",f);
        return;
    #endif 

    #ifdef ENABLE_XHCI_INTERUPTS
    //
    // Dit is de xhci interrupt handler installatie
    //
    install_device_interrupt(xhci_device, (void (*)(void)) xhci_interrupt_handler);
    #endif 

    #ifdef DISABLE_32_BIT_XHCI
    if(!xhci_is_64(session))
    {
        printk("ERROR: xhci-driver only works on 64bit contextsizes; halting\n");
        return;
    }
    #endif

    //
    // Voer BIOS handoff uit
    //
    perform_bios_handoff(session);

    //
    // Stop controller
    //
    xhci_stop(session);

    //
    // Reset controller
    //
    xhci_reset(session);

    //
    // Wacht tot de controller klaar is
    //
    wait_for_controller_not_ready(session);

    //
    // Maximale poorten instellen 
    //
    xhci_set_max_ports(session);

    //
    // Stel DCBAAP in en scratchpad buffers als die er zijn
    //
    xhci_setup_dcbaap(session);

    //
    // Stel de Command Ring in
    //
    xhci_setup_commandring(session);

    //
    // Stel de Event Ring in
    //
    xhci_setup_eventring(session);

    #ifdef ENABLE_XHCI_INTERUPTS
    IMOD(0) = 0x0FA00000;
    IMAN(0) = 0x3;
	USBCMD = USBCMD | USBCMD_MASK_RS | USBCMD_MASK_INTE;
    #else 
	USBCMD = USBCMD | USBCMD_MASK_RS;
    #endif 
    
    for(int pid = 0 ; pid < HCSPARAMS1_MaxPorts ; pid++)
    {
        define_linear_memory_block((void*)(uintptr_t)((uintptr_t)session->base_xhci_address + (*(volatile uint8_t*)((uintptr_t)session->base_xhci_address + 0x00)) + 0x400 + (0x10 * (pid))),1);
    }

    // Initiele discovery via PORTSC: de firmware liet mogelijk pending
    // change-bits achter die nooit als event in de ring komen; deze scan
    // neemt die apparaten over en verbruikt de stale bits. Hierna is de
    // event ring de enige bron voor nieuwe poortveranderingen (hotplug).
    xhci_custom_check(session);
    printk("XHCI init-scan klaar: %d apparaatsplaatsen in gebruik \n", session->max_ports);
    
    #ifdef XHCI_XHCI_TREAD
    if(xhci_session_count==1){
        task_create(XHCI_EVENT_HANDLER_TREAT_NAME, (void (*)(void)) event_watcher);
    }
    #else 
    int timeout = 0;
    printk("xhci: wachten totdat apparaten zichzelf kenbaar maken\n");
    while(timeout<100){
        uint8_t rs = 0;
        #ifndef ENABLE_XHCI_INTERUPTS
        rs = xhci_check_for_new_devs();
        // printd("Er zijn %d poorten klaar om gelezen te worden met activatie!\n",rs);
        if(rs!=0){
            printk("xhci: er zijn %d apparaten om gelezen te worden!\n",rs);
            break;
        }
        #endif
        rs = xhci_custom_check(session);
        // printd("Er zijn %d poorten klaar om gelezen te worden met portpolling!\n",rs);
        if(rs!=0){
            printk("xhci: er zijn %d apparaten om gelezen te worden!\n",rs);
            break;
        }
        sleep(100);
        timeout++;
        printk(".");
    }
    printk("\n");
    if(timeout<100){
        yield();
        xhci_keep_running = 1;
        event_watcher(1000);
    }
    #endif 
    printk("xhci: het opstarten van de hostcontroller lijkt geslaagd\n");
}