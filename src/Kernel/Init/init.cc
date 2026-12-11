
#include "Kernel/Kernel.hh"
#include <cstdio>

int main()
{
    const int status= Kernel::Instance().Run();
    printf("RVOS done ! \n");
    return status;
}
