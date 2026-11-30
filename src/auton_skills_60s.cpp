#include "main.h"
#include "subsystems.hpp"
#include "autons.hpp"

// Master speed scale (1.0 = 100% match speed, 0.7 = 70% slow-mo for testing)
static const double SPEED_SCALE = 1.0;

// Drivetrain speeds (out of 127 — standard EZ-Template values)
static const int DRIVE_SPEED = 110 * SPEED_SCALE;
static const int TURN_SPEED  = 90  * SPEED_SCALE;
static const int SWING_SPEED = 90  * SPEED_SCALE;

// Subsystem speeds (out of 127)
static const int CLAW_SPEED   = 64;
static const int SPIN_SPEED   = 64;
static const int LIFT_SPEED   = 100;
static const int TOGGLE_SPEED = 64;

void auton_skills_60s() {
  // Your 60-second programming skills code here...
  // Reference docs/EZPROS_GUIDE.md for command guide
  // Example:
  // chassis.pid_drive_set(24, DRIVE_SPEED);
  // chassis.pid_wait();
  // chassis.pid_turn_set(45, TURN_SPEED);
  // chassis.pid_wait();
  // chassis.pid_swing_set(ez::LEFT_SWING, 90, SWING_SPEED);
  // chassis.pid_wait();
}