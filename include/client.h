#ifndef LBL_CLIENT_H
#define LBL_CLIENT_H

#include <Arduino.h>
#include <WiFi.h>
#include <HttpClient.h>
#include "config.h"

#define CLIENT HttpClient

char connect_wifi() {
    if (WiFi.status() == WL_CONNECTED) {
        return 0;
    }

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    DEBUG_PRINT("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        DEBUG_PRINT(".");
    }
    DEBUG_PRINTLN(" connected!");
    return 0;
}

#endif