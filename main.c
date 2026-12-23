
void sendToScreen(char str[]);
void sendNumberToScreen(unsigned long intToSend);
void putc(char charToSend);
void panic(char panicString[]);
void trapEntry();
//void trapHandler(struct trapFrame *frame);
unsigned long readMcause();
unsigned long readMepc();
unsigned long readMstatus();
unsigned long readMie();
void writeMepc(unsigned long value);
void writeMtvec(unsigned long value);
void writeMstatus(unsigned long value);
void writeMie(unsigned long value);
unsigned long tickCount = 0;
void setNextAlarm();
void uartInterruptInit();

struct trapFrame {
    unsigned long ra;
    unsigned long sp;
    unsigned long gp;
    unsigned long tp;
    unsigned long t0;
    unsigned long t1;
    unsigned long t2;
    unsigned long s0;
    unsigned long s1;
    unsigned long a0;
    unsigned long a1;
    unsigned long a2;
    unsigned long a3;
    unsigned long a4;
    unsigned long a5;
    unsigned long a6;
    unsigned long a7;
    unsigned long s2;
    unsigned long s3;
    unsigned long s4;
    unsigned long s5;
    unsigned long s6;
    unsigned long s7;
    unsigned long s8;
    unsigned long s9;
    unsigned long s10;
    unsigned long s11;
    unsigned long t3;
    unsigned long t4;
    unsigned long t5;
    unsigned long t6;
    unsigned long mepc;
};

void kmain() {
    char strToSend[] = "hello tinyOS user\n";
    // char panicString[] = "We are in panic!\n";
    int intToSend1 = 255;
    int intToSend2 = 1000;
    int intToSend3 = 0;
    int intToSend4 = 7;
    unsigned long trapHandlerLoc;
    unsigned int returned_a7;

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
    sendToScreen("Trapping by ecall now..");
    putc('\n');
    asm volatile ("li a7, 42\n ecall");

    sendToScreen("Back from trap, hurray!");
    putc('\n');

    asm volatile("mv %0, a7" : "=r" (returned_a7));
    // print the value updated from trap handler of a7
    sendToScreen("a7 value after trap is: ");
    sendNumberToScreen(returned_a7);
    putc('\n');

    // Set Timer and Alarm
    setNextAlarm();

    /* Read mie register, turn ON timer interrupt bit
     and then write mie register back
    */

    unsigned long mie = readMie();
    mie = mie | 0x80;
    writeMie(mie);



    /* Read mstatus register, turn ON general interrupt bit
     and then write mstatus register back    
    */
    unsigned long mstatus = readMstatus();
    mstatus = mstatus | 0x08;
    writeMstatus(mstatus);

    /*
       m4: Set up interrupt chain for UART (keyboard & screen).
       First, turn on UART data ready interrupt. Second in 
       PLIC, enable forward interrupt from PLIC to cpu (hart 0) for UART, 
       then increase priority for UART device line 10. Last,
       Enable interrupts from PLIC to cpu.
    */
   uartInterruptInit();


    // Loop forever (temp)

    while(1) {}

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

    /* Read mstatus register, turn OFF general interrupt bit
     and then write mstatus register back
    */
    unsigned long mstatus = readMstatus();
    mstatus = mstatus & ~0x08;
    writeMstatus(mstatus);


    sendToScreen("panic: ");
    sendToScreen(panicString);

    while(1) {

    }
}


void trapHandler(struct trapFrame *frame) {
    unsigned long mCause;
    unsigned long mepc;

    mCause = readMcause();
    /*
    sendToScreen("Trap caused by: ");
    sendNumberToScreen(mCause);
    putc('\n');
    */

    if (mCause == 0xB) {
        // ecall case

        mepc = frame->mepc;
        sendToScreen("Value of mepc is: ");
        sendNumberToScreen(mepc);
        putc('\n');

        frame->mepc += 4;

        // test 5a milestone by accessing a7 via trap frame and then
        // updating it to be printed after returning from trap in kmain
        unsigned long a7 = frame->a7;
        sendToScreen("The first a7 value is: ");
        sendNumberToScreen(a7);
        putc('\n');

        // now updating a7
        frame->a7 = 50;


    } else if(mCause == 0x8000000000000007) {

        /*
        sendToScreen("tick ");
        tickCount = tickCount + 1;
        sendNumberToScreen(tickCount);
        sendToScreen(" ");
        */

        setNextAlarm();

    } else if (mCause == 0x800000000000000B) {
        // machine external interrupt (key presses from keyboard)

        // find the source that caused the interrupt, i.e. claim 
        // written by cpu back to PLIC's claim/complete register
        // claim/complete register is offset at 0x200000
        // context 0 is at 0x200004
        volatile unsigned int *fetchUartClaim = 
                                (volatile unsigned int *) 0xc200004;
        unsigned int fetchedUartClaim = *fetchUartClaim;
        
        // read data register from UART and send to screen
        volatile unsigned char *keyPress = 
                                (volatile unsigned char *) 0x10000000;
        char keyPressChar = *keyPress;
        if (keyPressChar == '\r') {
            putc('\r');
            putc('\n');
        } else {
            putc(keyPressChar);
        }


        // complete the chain by writing the PLIC source ID back. This
        // changes the status of the interrupt request from that source as
        // in service to complete. Only then the next interrupt can 
        // be sent to cpu from plic
        *fetchUartClaim = fetchedUartClaim;

    } else {
        sendToScreen("Trap caused by: ");
        sendNumberToScreen(mCause);
        putc('\n');
        panic("We are in panic");
        putc('\n');
    }


}

void uartInterruptInit() {

    /* Create a pointer for UART's Interrupt Enable Register's 
        Data Ready bit and turn it ON. Char because, char is 1 byte.
    */
    volatile unsigned char *ierDataReadyInterrupt = 
                                (volatile unsigned char *) 0x10000001;
    
    *ierDataReadyInterrupt = *ierDataReadyInterrupt | 0x01;

    /* PLIC: Platform level Interrupt Controller: Enable forwarding 
        UART's interrupt to CPU and assign it priority greater than 0.
        Base address of PLIC from device tree: 0xc000000
        Base address of Interrupt Source Priority in PLIC's memory
        map region is fixed at 0x000000 from PLIC specsheet
        UART is source 10 in PLIC
        For details on precise bit for context 0, source 10: https://docs.riscv.org/reference/plic/v1.0.0/plic-priority.html
    */

    volatile unsigned int *uartPlicPriority = 
                            (volatile unsigned int *) 0xc000028;
    *uartPlicPriority = *uartPlicPriority | 0x01;

    // To enable forwarding UART's interrupt to cpu

    volatile unsigned int *uartPlicInterruptForward = 
                            (volatile unsigned int *) 0xc002000;
    
    *uartPlicInterruptForward = *uartPlicInterruptForward | 0x400;
    


    /* Read mie register, turn ON machine external interrupt bit
      and write mie register back
     */

    unsigned long mie2 = readMie();
    mie2 = mie2 | 0x800;
    writeMie(mie2);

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

unsigned long readMstatus() {
    unsigned long value;
    asm volatile("csrr %0, mstatus" : "=r"(value));
    return value;
}

unsigned long readMie() {
    unsigned long value;
    asm volatile("csrr %0, mie" : "=r"(value));
    return value;
}

void writeMstatus(unsigned long value) {
    asm volatile("csrw mstatus, %0" : : "r"(value));
}

void writeMie(unsigned long value) {
    asm volatile("csrw mie, %0" : : "r"(value));
}

void setNextAlarm() {

    volatile unsigned long *mtime = (volatile unsigned 
                                            long *) 0x0200BFF8;
    volatile unsigned long *mtimecmp = (volatile unsigned 
                                            long *) 0x02004000;
    *mtimecmp = *mtime + 0x989680;
}
