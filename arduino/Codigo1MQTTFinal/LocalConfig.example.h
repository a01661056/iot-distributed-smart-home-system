#pragma once

// Copy this file to LocalConfig.h and set local network values.
char ssid[] = "";
char pass[] = "";
const char broker[] = "";  // MQTT broker LAN hostname or address
const int port = 1883;

// The example has zero authorized cards. The placeholder row is disabled.
// Add local four-byte card UIDs and matching MQTT strings, then set the count.
const int allowedUIDsCount = 0;
const uint8_t allowedUIDs[][4] = {{0, 0, 0, 0}};
const char* const allowedUIDsString[] = {""};

static_assert(allowedUIDsCount >= 0, "Card count must be nonnegative.");
static_assert(allowedUIDsCount <= sizeof(allowedUIDs) / sizeof(allowedUIDs[0]),
              "Card count exceeds the UID array.");
static_assert(sizeof(allowedUIDs) / sizeof(allowedUIDs[0]) ==
              sizeof(allowedUIDsString) / sizeof(allowedUIDsString[0]),
              "Each UID needs a matching MQTT value.");

// Row zero is reserved. Add one display name per allowed UID.
const char* const people[] = {"", ""};
static_assert(allowedUIDsCount < sizeof(people) / sizeof(people[0]),
              "Each authorized card needs a display name.");
