#include "xhci.h"

uint8_t xhci_custom_check(XHCIControllerSession *session)
{
    uint8_t res = 0;
    for(int pid = 0 ; pid < HCSPARAMS1_MaxPorts ; pid++)
    {
        uint32_t port_val = PORTSC(pid);

        // Poort van stroom voorzien als dat nog niet zo is (alleen PP zetten,
        // de gelezen waarde verder onaangetast laten)
        if(!(port_val & XHCI_PORTSC_PP))
        {
            PORTSC(pid) = (port_val & ~XHCI_PORTSC_LWS) | XHCI_PORTSC_PP;
            continue;
        }

        if(poort_heeft_al_device(session, pid))
        {
            // Dedupe: deze poort is al bekend uit een eerdere ronde (init-scan
            // of event-pad). Alleen de change-bits verbruiken, geen tweede
            // Enable Slot starten.
            printk("XHCI scan: poort %d is al bekend (via de event-ring ontdekt), scan slaat over \n", pid + 1);
            PORTSC(pid) = (port_val & ~XHCI_PORTSC_LWS) | XHCI_PORTSC_CHANGE_BITS;
            res++;
            continue;
        }

        if((port_val & 3) == 0)
        {
            // Geen apparaat op deze poort. De pending change-bits van vóór de
            // takeover (o.a. de CSC die de firmware achterliet) hier wissen,
            // zodat de controller er geen Port Status Change event meer voor
            // in de ring zet = geen dubbele discovery op echte hardware.
            PORTSC(pid) = (port_val & ~XHCI_PORTSC_LWS) | XHCI_PORTSC_CHANGE_BITS;
            continue;
        }

        // CCS=1: wacht tot de poort klaar is (PED=1 en PLS=0/U0). Na HCRST
        // traint de SuperSpeed-link nog; Address Device te vroeg de lucht in
        // sturen geeft USB Transaction Error.
        int guard = 1000;
        while(guard-- > 0)
        {
            port_val = PORTSC(pid);
            if((port_val & (1 << 1)) && ((port_val >> 5) & 0xF) == 0)
            {
                break;
            }
            for(int i = 0 ; i < 100000 ; i++);
        }
        port_val = PORTSC(pid);

        if(!((port_val & (1 << 1)) && ((port_val >> 5) & 0xF) == 0))
        {
            // Nog niet klaar (bijv. USB2, dat eerst een port reset nodig heeft
            // via het event-pad). Change-bits NIET wissen: de event-ring moet
            // dit apparaat alsnog kunnen oppakken.
            printk("XHCI scan: poort %d nog niet klaar (PORTSC=%x), overgelaten aan de event-ring \n", pid + 1, port_val);
            continue;
        }

        printk("--> PORT DETECTED [ %x ] op poort %d \n", port_val, pid + 1);

        if(session->max_ports >= (uint8_t)(sizeof(session->devices) / sizeof(session->devices[0])))
        {
            printk("XHCI: geen vrije device-plaatsen meer, poort %d genegeerd \n", pid + 1);
            continue;
        }

        // physical_port_id is 0-based in de rest van de driver:
        // PORTSC_Port_Speed(device->physical_port_id), RootHubPortNumber = +1
        session->devices[session->max_ports].physical_port_id = pid;
        xhci_send_enable_slot(session,(USBDevice*) &session->devices[session->max_ports]);
        session->max_ports++;
        res++;

        // De discovery gebeurde via PORTSC; de change-bits hier wissen zodat
        // de controller hiervoor geen (extra) PSC-event in de ring zet
        port_val = PORTSC(pid);
        PORTSC(pid) = (port_val & ~XHCI_PORTSC_LWS) | XHCI_PORTSC_CHANGE_BITS;
    }
    return res;
}
