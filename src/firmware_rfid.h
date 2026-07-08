#pragma once

#include "firmware_ui.h"

bool initRfid();
void clearTagPresence();
void refreshTagPresence();
void pollCard();
void writeToTagNow();
