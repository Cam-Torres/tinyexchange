#pragma once

#include <vector>

#include "order_file.h"

// Plays the orders one at a time, drawing the book after each. `pause` waits between them.
void playDemo(const std::vector<Step>& steps, bool pause);
