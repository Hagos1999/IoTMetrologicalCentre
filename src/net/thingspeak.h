#pragma once
#include <Arduino.h>

// Minimal ThingSpeak HTTP uploader. Pass NAN for any field to leave it out.
namespace ThingSpeak {
  // Returns true if ThingSpeak accepted the update (entry id > 0).
  bool upload(float field1, float field2, float field3, float field4, float field5, float field6, float field7);
}
