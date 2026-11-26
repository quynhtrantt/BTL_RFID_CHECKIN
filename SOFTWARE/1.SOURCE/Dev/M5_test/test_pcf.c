
#include "app_system.h"
#include "app_main.h"
#include "app_command.h"

void app_main(void) {
    App_Init();
    (void)App_Command_Init();
    while (1)
    {
        App_Task();
        //App_Command_Task();
    }
}
