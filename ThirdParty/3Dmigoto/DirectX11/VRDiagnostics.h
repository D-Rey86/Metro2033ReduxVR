#pragma once

#include "DiagnosticsRequest.h"

namespace VRDiagnostics {
Mode SessionMode();
bool CaptureAvailable();
bool RequestCapture();
const char* CaptureAction();
const char* CaptureStatus();
}
