#include "xhci.h"

// Heeft deze fysieke poort (0-based) al een geregistreerd device?
uint8_t poort_heeft_al_device(XHCIControllerSession *session, int pid)
{
    for(int i = 0 ; i < session->max_ports ; i++)
    {
        if(session->devices[i].physical_port_id == (uint8_t)pid)
        {
            return 1;
        }
    }
    return 0;
}