#include "Hypervisor/Hypervisor.h"
#include "Logger/Logger.h"

int main()
{
    Logger::Init();

    if (Hv::IsPresent())
        Logger::log("Hypervisor Is Present", Logger::Level::OK);
    else
        Logger::log("Hypervisor Is Not Present", Logger::Level::ERR);

    Hv::HideDriver();
    Sleep(1000);
    Hv::FlushTlbSingleCore();

    getchar();
}
