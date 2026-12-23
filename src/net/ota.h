#pragma once

#include <stdint.h>

// Updates from GitHub releases with checksum and rollback. Runs in its own task.
namespace ota {

enum class Phase : uint8_t { kIdle, kChecking, kInstalling, kRestarting };
enum class Result : uint8_t { kNone, kUpToDate, kFailed };

struct Status {
  Phase phase;
  Result result;  // of the last check
  uint8_t percent;
  char version[24];    // being installed
  bool showWhatsNew;   // first start of a confirmed new version
  uint32_t revision;
};

// displayOk is part of the self-test a new version has to pass.
void begin(bool displayOk);
Status status();
void requestCheck();
void dismissWhatsNew();

#ifdef DEV_CONSOLE
// Start the image in the other slot as if it had just been installed.
void bootOtherSlot();
#endif

}  // namespace ota
