#ifndef LBL_PROTO_H
#define LBL_PROTO_H

#include <Arduino.h>
#include "config.h"
#include "client.h"

#define PROTO_DEV_READY 0x1
#define PROTO_DEV_FINISHED 0x2

#define PROTO_SERVER_ACK 0x4
#define PROTO_SERVER_START_JOB 0x5
#define PROTO_SERVER_QUEUE_EMPTY 0x6

#define PROTO_PRINT_CMD_PRINT 0x1
#define PROTO_PRINT_CMD_NEWLINE 0x2
#define PROTO_PRINT_CMD_INVERT_ON 0x3
#define PROTO_PRINT_CMD_INVERT_OFF 0x4
#define PROTO_PRINT_CMD_ALIGN_LEFT 0x5
#define PROTO_PRINT_CMD_ALIGN_CENTER 0x6
#define PROTO_PRINT_CMD_ALIGN_RIGHT 0x7
#define PROTO_PRINT_CMD_END 0x8

int proto_read_server_message_type(CLIENT client) { 
    // DEBUG_PRINTF("Clietn available: %d\n", client.available());

    // while(client.available() == 0) {
    //     delay(10); // Wait for data to be available
    //     DEBUG_PRINTF("loop check: %d\n", client.available());
    // }

    // DEBUG_PRINTF("Clietn available: %d\n", client.available());

    int message_type = client.read();
    if (message_type < 0) {
        DEBUG_PRINTLN("Error reading message type");
        return -1;
    }

    if (message_type < PROTO_SERVER_ACK || message_type > PROTO_SERVER_QUEUE_EMPTY) {
        DEBUG_PRINTF("Invalid server message type: %d\n", message_type);
        return -1;
    }

    return message_type;
}

int proto_read_job_next_command_type(CLIENT client) {
    // while(!client.available()) {
    //     delay(10); // Wait for data to be available
    // }
    
    int command_type = client.read();
    if (command_type < 0) {
        DEBUG_PRINTLN("Error reading command type");
        return -1;
    }

    if (command_type < PROTO_PRINT_CMD_PRINT || command_type > PROTO_PRINT_CMD_END) {
        DEBUG_PRINTF("Invalid print command type: %d\n", command_type);
        return -1;
    }

    return command_type;
}

size_t proto_read_job_id(CLIENT client, unsigned char job_id[4]) {
    // while(!client.available()) {
    //     delay(10); // Wait for data to be available
    // }

    size_t bytes_read = client.readBytes(job_id, 4);
    if (bytes_read != 4) {
        DEBUG_PRINTLN("Error reading job ID");
        return -1;
    }

    return bytes_read;
}

size_t proto_read_print_cmd_print(CLIENT client, char *buffer, size_t buffer_size) {
    // while(!client.available()) {
    //     delay(10); // Wait for data to be available
    // }

    int size = client.read();
    if (size < 0) {
        DEBUG_PRINTLN("Error reading print command size");
        return -1;
    }

    if (size <= 0 || size >= buffer_size) {
        DEBUG_PRINTF("Invalid print command size: %d\n", size);
        return -1;
    }

    size_t bytes_read = client.readBytes(buffer, size);
    if (bytes_read < 0) {
        DEBUG_PRINTLN("Error reading print command");
        return -1;
    }

    buffer[bytes_read] = '\0'; // Null-terminate the string
    return bytes_read;
}

int proto_write_dev_ready(CLIENT client) {
    if (client.write(PROTO_DEV_READY) != 1) {
        DEBUG_PRINTLN("Error writing device ready message");
        return -1;
    }
    return 0;
}

int proto_write_dev_finished(CLIENT client, unsigned char job_id[4]) {
    if (client.write(PROTO_DEV_FINISHED) != 1) {
        DEBUG_PRINTLN("Error writing device finished message");
        return -1;
    }

    if (client.write((const uint8_t *)job_id, 4) != 4) {
        DEBUG_PRINTLN("Error writing job ID");
        return -1;
    }
    return 0;
}
#endif