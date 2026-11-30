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

// ============================================================================
// NOTE ON MIRRORING (lRight vs. lLeft):
// Because the field is symmetrical, lLeft() uses the EXACT same drive distances
// as lRight()—only the angles and swing sides flip to the opposite (-) direction!
//   1. Drive distances (pid_drive_set): STAY THE SAME (+ stays +, - stays -)
//   2. Turn angles (pid_turn_set): FLIP SIGN (+45 becomes -45)
//   3. Swing turns (pid_swing_set): FLIP SIDE AND ANGLE
//      (ez::LEFT_SWING, 45) becomes (ez::RIGHT_SWING, -45)
// ============================================================================

void auton_right() {
  // Your 15s right-side auton code here...
  // Reference docs/EZPROS_GUIDE.md for command guide
  // Example:
  // chassis.pid_drive_set(24, DRIVE_SPEED);
  // chassis.pid_wait();
  // chassis.pid_turn_set(45, TURN_SPEED);
  // chassis.pid_wait();
  // chassis.pid_swing_set(ez::LEFT_SWING, 90, SWING_SPEED);
  // chassis.pid_wait();
}

void auton_left() {
  // Exact mirror of autoRight(): drive distances stay the same, angles & swings flip!
  // Reference docs/EZPROS_GUIDE.md for command guide
  // Example:
  // chassis.pid_drive_set(24, DRIVE_SPEED);                       // Same distance!
  // chassis.pid_wait();
  // chassis.pid_turn_set(-45, TURN_SPEED);                        // Flipped angle (-)
  // chassis.pid_wait();
  // chassis.pid_swing_set(ez::RIGHT_SWING, -90, SWING_SPEED);     // Flipped side & angle (-)
  // chassis.pid_wait();
}