
#include "Kernel/Kernel.hh"
#include <cstdio>

int main()
{
    Kernel::Instance().Run();
    printf("RVOS done ! \n");
}
