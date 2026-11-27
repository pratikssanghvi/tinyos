
void sendToScreen(char str[]);
void sendNumberToScreen(int intToSend);
void putc(char charToSend);
void panic(char panicString[]);

void kmain() {
    char strToSend[] = "hello tinyOS user\n";
    char panicString[] = "We are in panic!\n";
    int intToSend1 = 255;
    int intToSend2 = 1000;
    int intToSend3 = 0;
    int intToSend4 = 7;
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
    panic(panicString);
}


void sendToScreen(char str[]) {

    for(int i=0; str[i] != '\0'; i++) {
        putc(str[i]);

    }
}

void sendNumberToScreen(int intToSend) {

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

