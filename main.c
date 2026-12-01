
void sendToScreen(char str[]);
void sendNumberToScreen(unsigned long intToSend);
void putc(char charToSend);
void panic(char panicString[]);
void trapEntry();
unsigned long readMcause();
unsigned long readMepc();
void writeMepc(unsigned long value);
void writeMtvec(unsigned long value);


void kmain() {
    char strToSend[] = "hello tinyOS user\n";
    // char panicString[] = "We are in panic!\n";
    int intToSend1 = 255;
    int intToSend2 = 1000;
    int intToSend3 = 0;
    int intToSend4 = 7;
    unsigned long trapHandlerLoc;

    sendToScreen(strToSend);
    putc('\n');
    sendNumberToScreen(intToSend1);
    putc('\n');
    sendNumberToScreen(intToSend2);
    putc('\n');
    sendNumberToScreen(intToSend3);
    putc('\n');
    sendNumberToScreen(intToSend4);
    putc('\n');
    // panic(panicString);

    // providing address of trapEntry to Mtvec
    trapHandlerLoc = (unsigned long) trapEntry;
    writeMtvec(trapHandlerLoc);

    /* Using ecall, compiler puts machine instructions for 
     ecall here. At runtime, kmain reaches ecall instructions
     and traps into priviliged level.
    */
    asm volatile ("ecall");

    sendToScreen("Back from trap, hurray!");

}


void sendToScreen(char str[]) {

    for(int i=0; str[i] != '\0'; i++) {
        putc(str[i]);

    }
}

void sendNumberToScreen(unsigned long intToSend) {

    int peelOff = 1;
    int stack[20];
    int counter;

    for (int i = 19; i >= 0; i--) {

        peelOff = intToSend % 10;
        intToSend = intToSend / 10;
        stack[i] = peelOff;
        if (intToSend == 0) {
            counter = i;
            break;
        }

    }

    for (int i = counter; i <= 19; i++) {

        char numberToSend;
        numberToSend = '0' + stack[i];
        putc(numberToSend);

    }

}


void putc(char charToSend) {

    // check status register if device is ready
    volatile unsigned char *screenStatus = 
                    (volatile unsigned char *) 0x10000005;

    int sS = 0;
    while (sS != 32) {

        // check status register if device is ready
        sS = *screenStatus & 0x20;

    }

    volatile unsigned char *putcCharToSend = 
                (volatile unsigned char *) 0x10000000;

    *putcCharToSend = charToSend;
    
}

void panic(char panicString[]) {

    sendToScreen("panic: ");
    sendToScreen(panicString);

    while(1) {

    }
}

unsigned long readMcause() {
    unsigned long value;
    asm volatile("csrr %0, mcause" : "=r"(value));
    return value;
}

void writeMtvec(unsigned long value) {
    asm volatile("csrw mtvec, %0" : : "r"(value));
}

unsigned long readMepc() {
    unsigned long value;
    asm volatile("csrr %0, mepc" : "=r"(value));
    return value;
}

void writeMepc(unsigned long value) {
    asm volatile("csrw mepc, %0" : : "r"(value));
}

void trapHandler() {
    unsigned long mCause;
    unsigned long mepc;

    mCause = readMcause();
    sendToScreen("Trap caused by: ");
    sendNumberToScreen(mCause);
    putc('\n');

    mepc = readMepc();
    sendToScreen("Value of mepc is: ");
    sendNumberToScreen(mepc);
    putc('\n');

    if (mCause == 0xB) {
        mepc = mepc + 0x4;
        writeMepc(mepc);
    } else {
        panic("We are in panic");
    }

}
