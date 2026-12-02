#include "xhci.h"

#define RW1C_MASK 0xFE0002

void xhci_handle_port_change_event(XHCIControllerSession *session, PortStatusChangeEventTransferRequestBlock* psc_event)
{
    uint8_t port_id = psc_event->PortID;
    uint8_t completion_code = psc_event->CompletionCode;
    uint8_t calculatedportid = port_id - 1; // Poorten zijn 0-gebaseerd in de registers

    // Dedupe: staat deze poort al geregistreerd (via de init-scan of een
    // eerdere event-ronde, bijv. PRC na onze eigen port reset)? Dan alleen
    // de change-bits wissen en geen tweede Enable Slot starten.
    printk("XHCI PSC-event: poort %d, completion code %d \n", port_id, completion_code);
    for(int i = 0 ; i < session->max_ports ; i++)
    {
        if(session->devices[i].physical_port_id == calculatedportid)
        {
            uint32_t ps = PORTSC(calculatedportid);
            PORTSC(calculatedportid) = (ps & ~(1 << 16)) | ((1 << 17) | (1 << 18) | (1 << 19) | (1 << 20) | (1 << 21) | (1 << 22) | (1 << 23));
            return;
        }
    }
    // printk("==> %x \n",PORTSC(calculatedportid));
    // if(PORTSC_PED(calculatedportid)==0){
    //     // de poort is uitgeschkeld
    //     // we kunnen hem inschakelen 
    //     PORTSC(calculatedportid) |= 0b00000000000000000000000000010000; // Poort resetten
    //     return;
    // }
    uint32_t portsc = PORTSC(calculatedportid);
    uint32_t rw1c_mask = (1 << 1) | (1 << 17) | (1 << 18) | (1 << 19) | (1 << 20) | (1 << 21) | (1 << 22) | (1 << 23);

    // Wis al deze statusbits in onze lokale variabele (zodat we ze niet per ongeluk wissen in de hardware)
    portsc &= ~rw1c_mask;

    // Zorg er ook voor dat bit 16 (LWS - Link State Write Strobe) op 0 staat, 
    // zodat we niet per ongeluk de link-state veranderen.
    portsc &= ~(1 << 16);

    // 3. Zet NU alleen de CSC (bit 17) op 1 om deze specifiek te acknowledgen
    portsc |= (1 << 17);
    PORTSC(calculatedportid) = portsc;

    uint8_t portspeed = (PORTSC(calculatedportid) >> 10) & 0xF;

    if(portspeed >= XHCI_SPEED_SUPER)
    {
        // SuperSpeed: géén port reset — de link traint na connect zelfstandig
        // naar U0 en de poort is (na firmware-overname) al enabled. Wacht tot
        // PED=1 en PLS=0 (U0); gaat Address Device eerder de lucht in dan
        // faalt de transactie met USB Transaction Error (timing-race).
        int guard = 1000;
        while(guard-- > 0)
        {
            portsc = PORTSC(calculatedportid);
            if((portsc & (1 << 1)) && ((portsc >> 5) & 0xF) == 0)
            {
                break;
            }
            for(int i = 0 ; i < 100000 ; i++);
        }
        if(guard <= 0)
        {
            printd("XHCI HPCE: poort %d kwam niet in U0, toch verdergaan \n", port_id);
        }
    }
    else
    {
        // USB2 (low/full/high): de poort moet gereset worden voordat het
        // apparaat adresseerbaar is
        for(int i = 0 ; i < 10000000 ; i++);
        portsc = PORTSC(calculatedportid);
        portsc &= ~RW1C_MASK;
        portsc |= (1 << 4);
        PORTSC(calculatedportid) = portsc;
        while(1){
            portsc = PORTSC(calculatedportid);
            if((portsc & (1 << 4))==0){
                break;
            }
        }
        portsc = PORTSC(calculatedportid);
        portsc &= ~RW1C_MASK;
        portsc |= (1 << 20);
        PORTSC(calculatedportid) = portsc;
    }

    switch(completion_code) {
        case 1: // Success
            printd("XHCI HPCE: Poort %d succesvol gewijzigd.", port_id);
            break;
        case 2: // Port Disabled
            printd("XHCI HPCE: Poort %d is uitgeschakeld.", port_id);
            break;
        case 3: // Connect Status Changed
            printd("XHCI HPCE: Verbindingsstatus van poort %d is gewijzigd.", port_id);
            break;
        default:
            printd("XHCI HPCE: Onbekende completion code %s voor poort %d.", xhci_get_resultcode_string(completion_code), port_id);
            break;
    }
    printd("\n");

    session->devices[session->max_ports].physical_port_id = calculatedportid;

    xhci_send_enable_slot(session,(USBDevice*) &session->devices[session->max_ports]);

    session->max_ports++;
}