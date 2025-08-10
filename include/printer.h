#ifndef LBL_PRINTER_H
#define LBL_PRINTER_H

#include <Arduino.h>

#define PRINTER_BAUD 19200
#define PRINTER_RXD 16
#define PRINTER_TXD 17
#define PRINTER_CMD_TIMEOUT 100
#define PRINTER_HEAT_TIMEOUT 200
#define PRINTER_TEXT_TIMEOUT 50

#define PRINTER_CONF_HEAT_TIME 255
#define PRINTER_CONF_HEAT_INTERVAL 255
#define PRINTER_CONF_PRINT_DENSITY 15
#define PRINTER_CONF_PRINT_BREAK_TIME 15

HardwareSerial printer(2);

void printer_set_text_flipped(bool flipped) {
    printer.write(27);
    printer.write(123);
    printer.write(flipped ? 1 : 0);

    delay(PRINTER_CMD_TIMEOUT);
}

void printer_set_text_bg_inverted(bool inverted) {
    printer.write(29);
    printer.write(66);
    printer.write(inverted ? 1 : 0);

    delay(PRINTER_CMD_TIMEOUT);
    delay(PRINTER_HEAT_TIMEOUT);
}

void printer_set_align_left() {
    printer.write(27);
    printer.write(97);
    printer.write(0);

    delay(PRINTER_CMD_TIMEOUT);
    delay(PRINTER_CMD_TIMEOUT);
}

void printer_set_align_center() {
    printer.write(27);
    printer.write(97);
    printer.write(1);

    delay(PRINTER_CMD_TIMEOUT);
}

void printer_set_align_right() {
    printer.write(27);
    printer.write(97);
    printer.write(2);

    delay(PRINTER_CMD_TIMEOUT);
}

void init_printer() {
    printer.begin(PRINTER_BAUD, SERIAL_8N1, PRINTER_RXD, PRINTER_TXD);

    //Modify the print speed and heat
    printer.write(27);
    printer.write(55);
    printer.write(7);
    printer.write(PRINTER_CONF_HEAT_TIME);
    printer.write(PRINTER_CONF_HEAT_INTERVAL);

    delay(PRINTER_CMD_TIMEOUT);
    

    printer.write(18);
    printer.write(35);
    printer.write((PRINTER_CONF_PRINT_DENSITY<<4) | PRINTER_CONF_PRINT_BREAK_TIME);

    delay(PRINTER_CMD_TIMEOUT);

    printer_set_text_flipped(true);
    printer_set_text_bg_inverted(false);
    printer_set_align_left();
}

void printer_push_text(char *text) {
    if (text == NULL) {
        return;
    }

    printer.write(text);
    delay(PRINTER_TEXT_TIMEOUT);
}

void printer_push_newline() {
    printer.write(10); // Line feed
    delay(PRINTER_TEXT_TIMEOUT);
}

bool printer_has_paper() {
    printer.write(27);
    printer.write(118);

    while(!printer.available()) {
        delay(10); // Wait for the printer to respond
    }

    int status = printer.read();
    return status == 0x20; // 0x20 means paper is present
}

#endif