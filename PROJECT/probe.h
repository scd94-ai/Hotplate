#pragma once
#include <stdint.h>
enum { NO_ADC = -1, ADC_FAULT = -2 };
void Probe_Init(void);
int Probe_Read(void);

