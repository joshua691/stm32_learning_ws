#include "main.hpp"

extern "C" {

void NMI_Handler(void)        { while (true) {} }
void HardFault_Handler(void)  { while (true) {} }
// ... the other fault handlers from your existing file ...
void SVC_Handler(void)        {}
void PendSV_Handler(void)     {}

void SysTick_Handler(void)
{
  HAL_IncTick();
}

}