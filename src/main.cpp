#include <Arduino.h>

#include "config.h"
#include "client.h"
#include "printer.h"
#include "proto.h"
#include <HttpClient.h>

void test_printer();
bool process_print_commands(CLIENT client);

unsigned char current_job_id[4] = {0};
bool job_in_progress = false;

void setup() {
  #ifdef DEBUG
  Serial.begin(9600);
  while (!Serial) {
    ;
  }
  #endif

  init_printer();
  connect_wifi();
}

void loop() {
  delay(job_in_progress ? 1000 : JOB_TIMEOUT); // if job in progress, wait 1 second, otherwise wait JOB_TIMEOUT
  DEBUG_PRINTLN("Running main loop...");

  bool printer_ready = printer_has_paper();
  if (!job_in_progress && !printer_ready) {
    DEBUG_PRINTLN("Printer is not ready, skipping job processing");
    return;
  }

  // retry to reconnect to WiFi if disconnected
  connect_wifi();

  WiFiClient internalClient = WiFiClient();
  HttpClient httpClient(internalClient, HOST, PORT);
  httpClient.setTimeout(10000); // 10 seconds timeout

  httpClient.beginRequest();
  httpClient.post("/api/device");
  httpClient.sendHeader("x-api-key", API_KEY);

  if (job_in_progress) {
    DEBUG_PRINTLN("Job already in progress, trying to send job finished message");

    httpClient.sendHeader("Content-Length", "5");
    httpClient.beginBody();

    // send the job_finished message to the server
    if (proto_write_dev_finished(httpClient, current_job_id) < 0) {
      DEBUG_PRINTLN("Failed to send job finished message");
      httpClient.stop();
      return;
    }
    httpClient.endRequest();

    int statusCode = httpClient.responseStatusCode();
    if (statusCode < 200 || statusCode >= 300) {
      DEBUG_PRINTF("Failed to send job finished message, status code: %d\n", statusCode);
      httpClient.stop();
      return;
    }

    while (httpClient.headerAvailable()) {
      String header = httpClient.readHeaderName();
      String value = httpClient.readHeaderValue();
      DEBUG_PRINTF("Header: %s: %s\n", header.c_str(), value.c_str());
    }

    int message_type = proto_read_server_message_type(httpClient);
    if (message_type != PROTO_SERVER_ACK) {
      DEBUG_PRINTF("Expected ACK after job finished, got: %d\n", message_type);
      httpClient.stop();
      return;
    }

    memset(current_job_id, 0, sizeof(current_job_id));
    job_in_progress = false;
    DEBUG_PRINTLN("Job finished and sent to server");

    httpClient.stop();
    return;
  }

  httpClient.sendHeader("Content-Length", "1");
  httpClient.beginBody();

  if (proto_write_dev_ready(httpClient) < 0) {
    DEBUG_PRINTLN("Failed to send device ready message");
    httpClient.stop();
    return;
  }

  httpClient.endRequest();

  int statusCode = httpClient.responseStatusCode();
  if (statusCode < 200 || statusCode >= 300) {
    DEBUG_PRINTF("Failed to send device ready message, status code: %d\n", statusCode);
    httpClient.stop();
    return;
  }

  while (httpClient.headerAvailable()) {
    String header = httpClient.readHeaderName();
    String value = httpClient.readHeaderValue();
    DEBUG_PRINTF("Header: %s: %s\n", header.c_str(), value.c_str());
  }

  // dump what the server sends us
  // while (client.connected()) {
  //   while(client.available()) {
  //     char c = client.read();
  //     // print as hex
  //     DEBUG_PRINTF("\\%02hhx", c);
  //   }
  // }

  int message_type = proto_read_server_message_type(httpClient);
  DEBUG_PRINTLN("Received message type from server");

  if (message_type < 0) {
    DEBUG_PRINTLN("Received invalid message type");
    httpClient.stop();
    return;
  }

  DEBUG_PRINTF("Received message type: %d\n", message_type);

  if (message_type == PROTO_SERVER_QUEUE_EMPTY) {
    DEBUG_PRINTLN("Server queue is empty");
    httpClient.stop();
    return;
  }

  if (message_type == PROTO_SERVER_ACK) {
    DEBUG_PRINTLN("Received ACK from server. Weird, but okay.");
    httpClient.stop();
    return;
  }

  if (message_type == PROTO_SERVER_START_JOB) {
    DEBUG_PRINTLN("Received start job command from server");
    if (proto_read_job_id(httpClient, current_job_id) < 0) {
      DEBUG_PRINTLN("Failed to read job ID");
      httpClient.stop();
      return;
    }
    job_in_progress = true;

    while (process_print_commands(httpClient)) {
      ;
    }

    DEBUG_PRINTLN("Finished processing print commands");
    httpClient.stop();
    return;
  }
}

bool process_print_commands(CLIENT client) {
  int command_type = proto_read_job_next_command_type(client);
  if (command_type < 0) {
    DEBUG_PRINTLN("Error reading command type");
    return false;
  }

  if (command_type == PROTO_PRINT_CMD_END) {
    DEBUG_PRINTLN("End of print commands received");
    return false;
  }

  switch (command_type) {
    case PROTO_PRINT_CMD_PRINT: {
      char buffer[256];
      if (proto_read_print_cmd_print(client, buffer, sizeof(buffer)) < 0) {
        DEBUG_PRINTLN("Error reading print command");
        return false;
      }
      printer_push_text(buffer);
      break;
    }
    case PROTO_PRINT_CMD_NEWLINE:
      printer_push_newline();
      break;
    case PROTO_PRINT_CMD_INVERT_ON:
      printer_set_text_bg_inverted(true);
      break;
    case PROTO_PRINT_CMD_INVERT_OFF:
      printer_set_text_bg_inverted(false);
      break;
    case PROTO_PRINT_CMD_ALIGN_LEFT:
      printer_set_align_left();
      break;
    case PROTO_PRINT_CMD_ALIGN_CENTER:
      printer_set_align_center();
      break;
    case PROTO_PRINT_CMD_ALIGN_RIGHT:
      printer_set_align_right();
      break;
    default:
      DEBUG_PRINTF("Unknown command type: %d\n", command_type);
      return false;
  }

  return true;
}