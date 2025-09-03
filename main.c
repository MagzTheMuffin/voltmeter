#include <stdio.h>
#include "C:/Freescale/KSDK_1.2.0/examples/twrk60d100m/board.h"
#include "fsl_debug_console.h"
#include "math.h"

// display variable
int ledCycle = 0;
int zero = 192UL;
int one = 249UL;
int two = 164UL;
int three = 176UL;
int four = 153UL;
int five = 146UL;
int six = 130UL;
int seven = 248UL;
int eight = 128UL;
int nine = 152UL;
int a = 136UL;
int b = 131UL;
int c = 198UL;
int d = 161Ul;
int e = 134UL;
int f = 142UL;
int decimal = -128UL;
int digit3 = 256UL;
int digit2 = 512UL;
int digit1 = 1024UL;

// ADC handler
int counter = 0;

int voltsHex = 0;
int voltsHexShifted = 0;
int voltsSum = 0;
int voltsAvg = 0;
int voltsDigits[3] = {0,0,0};


__INLINE static void Intialize(void) {
		SIM->SCGC6 = (1UL << 23 | 1UL << 27 | 1UL << 22);   // PIT, ADC, PDB clock enabled
    SIM->SCGC5 = (1UL << 11 | 1UL << 9);                // enable clock gate to port A/C
    SIM->SOPT7 = 0x0;                                   // PDB for ADC0
    SIM->SCGC2 = 1UL << 12;                             // enable clock for DAC0

    for(int i = 0; i < 16; i++) {
        PORTC->PCR[i] = 1UL << 8;     // enable GPIO for PCR pins
    }

    PORTA->PCR[7] = 0x00;       // set pin as analog input
    PTC->PDDR = 2047UL;         // set pins PTC 0-10 as output
		
		//PIT config
		PIT->MCR = (0UL << 1);
    PIT->CHANNEL[0].LDVAL = 2559;   // create interrupt
    PIT->CHANNEL[0].TCTRL = 3UL;  // start interrupt
    PIT->CHANNEL[0].TFLG = 1UL;   // clear interrupt
		
		//PDB config
		PDB0->MOD = 0x1000;							// reset to zero
		PDB0->IDLY = 0x0;								// enable interrupts
		PDB0->CH[0].C1 = 0x00000101;		// enable PDB ADC pre trigger outputs
		PDB0->POEN = 0x01;							// enable the pulse output
		PDB0->PODLY[0] = 0x0101000;			// pulse to one after # pulses
		PDB0->SC = 0x00000f83;					// prescalar to 0 & multifactor to 1

		// ADC config
    ADC0->CFG1 = 0x7d;      // enable bus clock, 16 bit conversion, sample time, sets divide ratio, clock rate
    ADC0->CFG2 = 0x00;      // default sample time
    ADC0->SC2 = 0x40;       // select hardware trigger
    ADC0->SC3 = 0x0c;       // enable hardware function and continuous conversion
    ADC0->SC1[0] = 0X4a;    // select input (AD10)
    PDB0->SC |= 0x00010000; // PDB

    // DAC config
    DAC0->DAT[0].DATL = 0x0;    // clear
    DAC0->DAT[0].DATH = 0x0;    // clear
    DAC0->SR = 0x0;             // clear
    DAC0->C0 = 0x0;             // clear
    DAC0->C1 = 0x0;             // clear
    DAC0->C2 = 0x0f;            // load
    DAC0->C0 = 0xf0;            // enable DAC
	
		//NVIC setup 
    NVIC_EnableIRQ(PIT0_IRQn);  // enable PIT handler
    NVIC->ISER[1] |= 0x02000000;
    NVIC->ISER[2] |= 0x00000100;


}

// PIT timer handler
void PIT0_IRQHandler(void) {
    const int convertToBCD[10] = {zero, one, two, three, four, five, six, seven, eight, nine};

    PIT->CHANNEL[0].TFLG = (1UL << 0);  // reset flag
    if(ledCycle == 0) { //LED 1
        PTC->PCOR = (4095UL);  // clear 
        PTC->PDOR = (convertToBCD[voltsDigits[2]] + digit1);  // set
        ++ledCycle;
    } else if(ledCycle == 1) { //LED 2
        PTC->PCOR = (4095UL);  // clear 1
        PTC->PDOR = (convertToBCD[voltsDigits[1]] + digit2);  // set
        ++ledCycle;
    } else { //LED 3
        PTC->PCOR = (4095UL);  // clear 1
        PTC->PDOR = (convertToBCD[voltsDigits[0]] + decimal + digit3);  // set
        ledCycle = 0;
    }
}

// ADC handler
void ADC0_IRQHandler(void) {
    int voltsValue;
    voltsHex = ADC0->R[0];                          // read 16 bit input ADC

		// DAC calculation
    voltsHexShifted = (voltsHex >> 4);              // convert to 12 bits
    DAC0->DAT[0].DATL = voltsHexShifted & 0xff;     // store 8 to lower region
    voltsHexShifted = voltsHexShifted >> 8;         // convert to 4 bits
    DAC0->DAT[0].DATH = voltsHexShifted & 0xf;      // store 4 to higher region

    voltsSum += voltsHex;
    counter++;

    if(counter == 0x1000) {
        voltsAvg = voltsSum / 0x1000;                       // calculate average voltage
        voltsValue = (voltsAvg * 330)  / (pow(2, 16) - 1);   // convert 16 bit ADC value to volts
        voltsDigits[0] = (voltsValue / 100) % 10;
        voltsDigits[1] = (voltsValue / 10) % 10;
        voltsDigits[2] = voltsValue % 10;

        // reset
        counter = 0;
        voltsSum = 0;
    }
}

// PDB handler
void PDB0_IRQHandler(void) {
    ADC0_IRQHandler();
    PDB0->SC &= 0xffffffbf;     // clear interrupt PDBIF
    PDB0->CH[0].S = 0x0;
}

int main(void) {
	
    SystemCoreClockUpdate();       
    Intialize();

    while(1) {
        
    }
}
