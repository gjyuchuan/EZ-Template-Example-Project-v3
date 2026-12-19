#include "main.h"
#include "subsystems.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <cmath>
#include <cstdio>

namespace {
pros::Motor clawB(15, pros::MotorGears::blue, pros::MotorUnits::degrees);
std::atomic<int> clawB_request{0};
constexpr std::uint32_t clawB_open_pulse_ms = 300;
constexpr std::uint32_t clawB_release_pulse_ms = 250;
constexpr std::uint32_t clawB_close_pulse_ms = 300;
std::atomic<bool> up_sequence_active{false};
std::atomic<int> up_turn_degrees{90};
constexpr std::uint32_t up_left_backup_ms = 360;
constexpr std::uint32_t up_right_backup_ms = 380;
constexpr std::uint32_t match_loading_left_backup_ms = 835;
constexpr std::uint32_t match_loading_right_backup_ms = 815;
constexpr std::uint32_t l2_short_backup_ms = 300;
constexpr int l2_release_spin_power = -16;
constexpr std::uint32_t l2_short_release_delay_ms = clawB_open_pulse_ms + 50;
std::atomic<std::uint32_t> backup_duration_ms{up_right_backup_ms};
std::atomic<std::uint32_t> pre_backup_delay_ms{200};
constexpr std::uint32_t l2_left_forward_cruise_ms = 300;
constexpr std::uint32_t l2_right_forward_cruise_ms = 400;
constexpr std::uint32_t up_left_forward_cruise_ms = 700;
constexpr std::uint32_t up_right_forward_cruise_ms = 800;
std::atomic<std::uint32_t> forward_duration_ms{up_right_forward_cruise_ms};
std::atomic<int> steer_peak_tenths{-1};
std::atomic<int> steer_end_tenths{0};
std::atomic<std::uint32_t> steer_result_at{0};
constexpr std::uint32_t steer_result_display_ms = 30000;

// SENSOR SETUP: Replace the zeros with the installed hardware values.
// A zero tracking port or diameter keeps the timed moves active.
constexpr std::uint8_t tracking_rotation_port = 0;
// Set to true if the Rotation Sensor position decreases when the robot rolls forward.
constexpr bool tracking_rotation_reversed = false;
constexpr double tracking_wheel_diameter_in = 0.0;  // Measure the tracking wheel across its center.
constexpr double wheel_turns_per_sensor_turn = 1.0;  // 1.0 for a direct-drive wheel.
constexpr std::uint8_t front_distance_port = 0;     // Zero disables the range check.

struct StraightTargets {
  double backup_inches;   // How far to reverse before turning.
  double forward_inches;  // Maximum distance to drive after turning.
  int stop_gap_mm;  // Zero uses the tracking wheel alone for the forward move.
};

// Route values are {backup inches, maximum forward inches, stopping gap in mm}.
// Set both travel distances to enable tracking for that route. Leave untested routes at zero.
constexpr StraightTargets up_left_targets{0.0, 0.0, 0};   // Up with LEFT selected.
constexpr StraightTargets up_right_targets{0.0, 0.0, 0};  // Up with RIGHT selected.
constexpr StraightTargets l2_left_targets{0.0, 0.0, 0};   // L2 with LEFT selected.
constexpr StraightTargets l2_right_targets{0.0, 0.0, 0};  // L2 with RIGHT selected.
// Pass the selected route from the controller loop to the background task.
std::atomic<const StraightTargets*> straight_targets{&up_right_targets};

bool driver_enabled() {
  // Only let these moves run during enabled driver control.
  return !pros::competition::is_disabled() && !pros::competition::is_autonomous();
}

class StraightHeading {
 public:
  // Call this once per loop to steer while driving at the requested power.
  void drive(int power) {
    const double heading = chassis.drive_imu_get();
    if (!std::isfinite(starting_heading) || !std::isfinite(heading)) {
      chassis.drive_set(power, power);
      return;
    }

    // The PID target is zero degrees of change from the start of this segment.
    const double heading_change = std::remainder(heading - starting_heading, 360.0);
    peak_error = std::max(peak_error, std::abs(heading_change));
    // Limit the steering correction, especially when slowing down.
    const double limit = std::min(20, std::abs(power) / 2);
    // EZ-Template's compute() compares heading_change to the target of zero.
    // It combines the P, I, and D terms and returns a steering correction.
    const int correction = std::lround(std::clamp(pid.compute(heading_change), -limit, limit));
    // Apply the correction by adding power on one side and subtracting it on the other.
    // A positive correction turns the robot right in either travel direction.
    chassis.drive_set(power + correction, power - correction);
  }

  void show_result() const {
    const double heading = chassis.drive_imu_get();
    if (std::isfinite(starting_heading) && std::isfinite(heading)) {
      const double end_error = std::remainder(heading - starting_heading, 360.0);
      const double peak = std::max(peak_error, std::abs(end_error));
      steer_end_tenths.store(std::lround(end_error * 10));
      steer_peak_tenths.store(std::lround(peak * 10));
      steer_result_at.store(pros::millis());
      pros::lcd::print(2, "Steer peak %.1f end %+.1f deg", peak, end_error);
    } else {
      steer_peak_tenths.store(-1);
      pros::lcd::set_text(2, "Steer test: IMU unavailable");
    }
  }

 private:
  const double starting_heading = chassis.drive_imu_get();
  double peak_error = 0.0;
  // Start with P only so the first robot test isolates the steering response.
  ez::PID pid{2.0, 0.0, 0.0};
};

void drive_timed_straight(int power, std::uint32_t duration_ms, bool slow_to_stop = false) {
  constexpr std::uint32_t slowdown_step_ms = 50;
  constexpr std::uint32_t slowdown_ms = 4 * slowdown_step_ms;
  const auto started_at = pros::millis();
  StraightHeading heading;  // Save the starting heading and create a fresh PID for this move.
  while (driver_enabled()) {
    const auto elapsed = pros::millis() - started_at;
    if (elapsed < duration_ms) {
      heading.drive(power);  // Run one PID update at the normal driving power.
    } else if (slow_to_stop && elapsed - duration_ms < slowdown_ms) {
      const int step = (elapsed - duration_ms) / slowdown_step_ms;
      heading.drive(64 - 16 * step);  // Keep correcting the heading during the slowdown.
    } else {
      break;
    }
    pros::delay(ez::util::DELAY_TIME);
  }
  if (driver_enabled()) {
    chassis.drive_set(0, 0);
    heading.show_result();
  }
}

// Negative inches means reverse. A positive stop gap enables the front sensor check.
bool drive_measured(double inches, int max_power, int stop_gap_mm = 0) {
  // Wheel circumference is pi times diameter. Adjust for any gearing to the sensor.
  constexpr double inches_per_sensor_turn =
      3.141592653589793 * tracking_wheel_diameter_in * wheel_turns_per_sensor_turn;
  constexpr double slowdown_inches = 6.0;     // Start slowing down in the final six inches.
  constexpr std::uint32_t timeout_ms = 3000;  // Give up after three seconds if the target isn't reached.
  // Choose which direction counts as progress for this move.
  const double travel_direction = inches < 0.0 ? -1.0 : 1.0;
  // Flip the sensor reading if the wheel was mounted in the opposite orientation.
  const double tracking_direction = tracking_rotation_reversed ? -1.0 : 1.0;
  // Read the starting wheel position in hundredths of a degree.
  const auto starting_position = pros::c::rotation_get_position(tracking_rotation_port);
  const auto started_at = pros::millis();  // Save the start time for the timeout.
  bool reached_target = false;            // Becomes true only when either distance target is reached.
  StraightHeading heading;  // Sensor-based moves use the same steering PID as timed moves.

  // Keep making small adjustments while the robot is enabled and the first reading was valid.
  while (starting_position != PROS_ERR && driver_enabled()) {
    const auto elapsed = pros::millis() - started_at;  // Milliseconds since this move started.
    const auto position = pros::c::rotation_get_position(tracking_rotation_port);  // Read the wheel again.
    if (position == PROS_ERR || elapsed >= timeout_ms) {
      break;  // Exit the loop so the drivetrain can stop.
    }

    // Subtract the starting reading, divide by 36,000 to get turns, then convert to inches.
    const double traveled = (static_cast<double>(position) - starting_position) *
                            inches_per_sensor_turn / 36000.0 * tracking_direction * travel_direction;
    // The tracking wheel sets the maximum distance. Check the front sensor near the end.
    double remaining = std::abs(inches) - traveled;
    if (front_distance_port != 0 && stop_gap_mm > 0 && remaining <= slowdown_inches) {
      const auto range_mm = pros::c::distance_get(front_distance_port);  // Gap to the object ahead.
      if (range_mm >= 20 && range_mm <= 2000) {
        // Convert the extra gap to inches and use whichever stopping point is closer.
        remaining = std::min(remaining, (range_mm - stop_gap_mm) / 25.4);
      }
    }
    if (remaining <= 0.0) {
      reached_target = true;  // The robot reached the travel limit or the requested gap.
      break;                  // Leave the loop and stop the motors.
    }

    // Use full requested power far away and ease down toward power 20 near the stop.
    const int power = static_cast<int>(
        20 + (max_power - 20) * std::min(remaining / slowdown_inches, 1.0));
    const int drive_power = inches < 0.0 ? -power : power;  // Negative motor power drives backward.
    heading.drive(drive_power);                             // Correct steering while staying on course.
    pros::delay(ez::util::DELAY_TIME);                       // Let other tasks run before checking again.
  }

  if (driver_enabled()) {
    chassis.drive_set(0, 0);  // Stop before handing the drivetrain back to the caller.
    heading.show_result();
    if (!reached_target) {
      pros::lcd::set_text(3, "Tracking move failed");  // Show a bad reading or timeout on the Brain.
    }
  }
  return reached_target;  // A failed backup prevents the turn and forward move.
}

void run_up_sequence() {
  while (true) {
    if (up_sequence_active.load()) {
      const int turn_degrees = up_turn_degrees.load();
      const auto backup_ms = backup_duration_ms.load();
      const auto startup_delay_ms = pre_backup_delay_ms.load();
      const auto& targets = *straight_targets.load();  // Get the button and side's distance targets.
      // Only full routines with a configured tracking wheel and both distances use sensor driving.
      const bool use_tracking = turn_degrees != 0 && tracking_rotation_port != 0 &&
                                tracking_wheel_diameter_in > 0.0 &&
                                targets.backup_inches > 0.0 && targets.forward_inches > 0.0;
      bool backup_complete = false;
      if (startup_delay_ms > 0) {
        pros::delay(startup_delay_ms);
      }
      if (driver_enabled()) {
        if (turn_degrees == 0) {
          spin.move(l2_release_spin_power);
        }
        chassis.drive_mode_set(ez::DISABLE);
        if (use_tracking) {
          // Use the tracking wheel for distance and the IMU to steer straight.
          backup_complete = drive_measured(-targets.backup_inches, 60);
        } else {
          // Use the existing timed backup until this route has sensor settings.
          drive_timed_straight(-60, backup_ms);
          backup_complete = true;
        }
      }

      if (backup_complete && turn_degrees != 0 && driver_enabled()) {
        chassis.drive_set(0, 0);
        // Read the IMU and add the selected left or right turn to the current heading.
        const double turn_target = chassis.drive_imu_get() + turn_degrees;
        // Start EZ-Template's separate turn PID and wait for it to finish.
        chassis.pid_turn_set(turn_target, 80, ez::shortest, false);
        chassis.pid_wait();
      }

      if (backup_complete && turn_degrees != 0 && driver_enabled()) {
        chassis.drive_mode_set(ez::DISABLE);
        if (use_tracking) {
          // Drive forward at up to power 80, using the range sensor near the target if configured.
          drive_measured(targets.forward_inches, 80, targets.stop_gap_mm);
        } else {
          // Use the existing timed forward drive and gradual stop.
          drive_timed_straight(80, forward_duration_ms.load(), true);
        }
      }

      if (!pros::competition::is_autonomous()) {
        chassis.drive_mode_set(ez::DISABLE);
      }
      up_sequence_active.store(false);
    }
    pros::delay(ez::util::DELAY_TIME);
  }
}

void run_claw_b() {
  bool moving = false;
  bool hold_after_pulse = false;
  bool holding = false;
  std::uint32_t started_at = 0;
  std::uint32_t pulse_ms = 0;
  while (true) {
    const int power = clawB_request.exchange(0);
    const auto now = pros::millis();
    if (pros::competition::is_disabled()) {
      if (moving || holding) {
        clawB.set_brake_mode(pros::E_MOTOR_BRAKE_COAST);
        clawB.brake();
        moving = false;
        holding = false;
      }
    } else if (power != 0) {
      clawB.set_brake_mode(pros::E_MOTOR_BRAKE_COAST);
      clawB.move(power);
      started_at = now;
      hold_after_pulse = power != static_cast<int>(ClawBAction::AutonRelease);
      pulse_ms = clawB_open_pulse_ms;
      if (power == static_cast<int>(ClawBAction::Close)) {
        pulse_ms = clawB_close_pulse_ms;
      } else if (power == static_cast<int>(ClawBAction::AutonRelease)) {
        pulse_ms = clawB_release_pulse_ms;
      }
      moving = true;
      holding = false;
    } else if (moving && now - started_at >= pulse_ms) {
      if (hold_after_pulse) {
        clawB.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
      }
      clawB.brake();
      moving = false;
      holding = hold_after_pulse;
    }
    pros::delay(10);
  }
}
}  // namespace

void move_claw_b(ClawBAction action) {
  clawB_request.store(static_cast<int>(action));
}

void initialize() {
  // Print our branding over your terminal :D
  ez::ez_template_print();
  
  pros::delay(500); // Stop the user from doing anything while legacy ports configure

  clawB.set_brake_mode(pros::E_MOTOR_BRAKE_COAST);
  static pros::Task clawB_task(run_claw_b);
  static pros::Task up_sequence_task(run_up_sequence);

  // Configure your chassis controls
  // Keep EZ-Template's curve display from competing with the driver status display.
  chassis.opcontrol_curve_buttons_toggle(false);
  chassis.opcontrol_drive_activebrake_set(0); // Sets the active brake kP. We recommend 2.
  chassis.opcontrol_curve_default_set(0, 0); // Defaults for curve. If using tank, only the first parameter is used. (Comment this line out if you have an SD card!)  
  default_constants(); // Set the drive to your own constants from autons.cpp!

  // These are already defaulted to these buttons, but you can change the left/right curve buttons here!
  // chassis.opcontrol_curve_buttons_left_set (pros::E_CONTROLLER_DIGITAL_LEFT, pros::E_CONTROLLER_DIGITAL_RIGHT); // If using tank, only the left side is used. 
  // chassis.opcontrol_curve_buttons_right_set(pros::E_CONTROLLER_DIGITAL_Y,    pros::E_CONTROLLER_DIGITAL_A);

  // Autonomous Selector using LLEMU

  ez::as::auton_selector.autons_add({
    Auton("lRight", lRight),
    Auton("pid_test", pid_test),
    //Auton("lLeft", lLeft),
    Auton("hRight", hRight),
    Auton("quadrentTop", hLeft),
#if ENABLE_LEMLIB
    Auton("Auto 2", Auto2),
#endif
    Auton("Auto 3", Auto3),
  });

  // Initialize chassis and auton selector
  chassis.initialize();
  chassis.imu.set_data_rate(IMU_MINIMUM_DATA_RATE);
  ez::as::initialize();
  master.rumble(".");


}


/**
 * Runs while the robot is in the disabled state of Field Management System or
 * the VEX Competition Switch, following either autonomous or opcontrol. When
 * the robot is enabled, this task will exit.
 */
void disabled() {
  // . . .
}



/**
 * Runs after initialize(), and before autonomous when connected to the Field
 * Management System or the VEX Competition Switch. This is intended for
 * competition-specific initialization routines, such as an autonomous selector
 * on the LCD.
 *
 * This task will exit when the robot is enabled and autonomous or opcontrol
 * starts.
 */

void competition_initialize() {
  // . . .
}



/**
 * Runs the user autonomous code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the autonomous
 * mode. Alternatively, this function may be called in initialize or opcontrol
 * for non-competition testing purposes.
 *
 * If the robot is disabled or communications is lost, the autonomous task
 * will be stopped. Re-enabling the robot will restart the task, not re-start it
 * from where it left off.
 */
void autonomous() {
  chassis.pid_targets_reset(); // Resets PID targets to 0
  chassis.drive_imu_reset(); // Reset gyro position to 0
  chassis.drive_sensor_reset(); // Reset drive sensors to 0
  chassis.drive_brake_set(MOTOR_BRAKE_HOLD); // Set motors to hold.  This helps autonomous consistency

  ez::as::auton_selector.selected_auton_call(); // Calls selected auton from autonomous selector
  
}

/**
 * Runs the operator control code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the operator
 * control mode.
 *
 * If no competition control is connected, this function will run immediately
 * following initialize().
 *
 * If the robot is disabled or communications is lost, the
 * operator control task will be stopped. Re-enabling the robot will restart the
 * task, not resume it from where it left off.
 */
void opcontrol() {
  // This is preference to what you like to drive on
  chassis.drive_brake_set(MOTOR_BRAKE_COAST);
  lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
  bool claw_was_closed = false;
  bool claw_commanded = false;
  bool l2_sequence_running = false;
  bool left_side = false;
  bool match_loading_enabled = false;
  bool lift_bump_active = false;
  std::uint32_t lift_bump_started_at = 0;
  constexpr std::uint32_t lift_bump_duration_ms = 200;
  constexpr std::uint32_t imu_display_interval_ms = 10;
  constexpr std::uint32_t controller_display_interval_ms = 50;
  auto last_display_update = pros::millis() - imu_display_interval_ms;
  auto last_controller_update = pros::millis() - controller_display_interval_ms;
  // Refresh the battery and lift line between the settings and heading writes.
  constexpr std::array<std::uint8_t, 4> controller_lines{2, 0, 2, 1};
  std::size_t controller_slot = 0;
  int last_controller_display_error = -1;
  std::uint32_t toggle_started_at = 0;
  std::uint32_t toggle_duration_ms = 0;
  constexpr int side_display_line = 7;
  pros::lcd::set_text(side_display_line, "Side: RIGHT");
  pros::lcd::set_text(6, "Match Loading: OFF");
  while (true) {
    if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_DOWN)) {
      left_side = !left_side;
      pros::lcd::set_text(side_display_line, left_side ? "Side: LEFT" : "Side: RIGHT");
    }
    if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_LEFT)) {
      match_loading_enabled = !match_loading_enabled;
      pros::lcd::set_text(6, match_loading_enabled ? "Match Loading: ON" : "Match Loading: OFF");
    }
    const auto now = pros::millis();
    if (now - last_display_update >= imu_display_interval_ms) {
      last_display_update = now;
      const double rotation = chassis.drive_imu_get();
      const bool heading_available = std::isfinite(rotation);
      int heading_tenths = 0;
      if (heading_available) {
        heading_tenths = (std::lround(std::fmod(rotation, 360.0) * 10) + 3600) % 3600;
        pros::lcd::print(5, "IMU heading: %.1f deg", heading_tenths / 10.0);
      } else {
        pros::lcd::set_text(5, "IMU: unavailable");
      }

      if (now - last_controller_update >= controller_display_interval_ms) {
        last_controller_update = now;
        const auto controller_line = controller_lines[controller_slot];
        char controller_text[16];
        if (controller_line == 0) {
          const auto result_age = now - steer_result_at.load();
          const int peak_tenths = steer_peak_tenths.load();
          if (peak_tenths >= 0 && result_age < steer_result_display_ms) {
            const int end_tenths = steer_end_tenths.load();
            const int end_magnitude = std::abs(end_tenths);
            std::snprintf(controller_text, sizeof(controller_text), "Pk%3d.%d E%c%3d.%d",
                          peak_tenths / 10, peak_tenths % 10, end_tenths < 0 ? '-' : '+',
                          end_magnitude / 10, end_magnitude % 10);
          } else {
            std::snprintf(controller_text, sizeof(controller_text), "%-5s MLOAD %-3s",
                          left_side ? "LEFT" : "RIGHT", match_loading_enabled ? "ON" : "OFF");
          }
        } else if (controller_line == 2) {
          const double battery_percent = pros::battery::get_capacity();
          char battery_text[5] = "N/A";
          if (battery_percent >= 0.0 && battery_percent <= 100.0) {
            std::snprintf(battery_text, sizeof(battery_text), "%ld%%",
                          std::lround(battery_percent));
          }
          const double left_temp = liftL.get_temperature();
          char lift_temp_text[7] = "N/A";
          if (std::isfinite(left_temp)) {
            std::snprintf(lift_temp_text, sizeof(lift_temp_text), "%.1fC", left_temp);
          }
          std::snprintf(controller_text, sizeof(controller_text), "B:%-4s L:%-6s",
                        battery_text, lift_temp_text);
        } else if (heading_available) {
          const int controller_heading = (heading_tenths + 5) / 10 % 360;
          std::snprintf(controller_text, sizeof(controller_text), "IMU: %3d deg   ", controller_heading);
        } else {
          std::snprintf(controller_text, sizeof(controller_text), "IMU: N/A       ");
        }
        errno = 0;
        const auto display_result = master.set_text(controller_line, 0, controller_text);
        const int display_error = display_result == 1 ? 0 : (errno != 0 ? errno : -2);
        controller_slot = (controller_slot + 1) % controller_lines.size();
        if (display_error != last_controller_display_error) {
          last_controller_display_error = display_error;
          if (display_result == 1) {
            pros::lcd::set_text(4, "Controller text sent");
          } else {
            pros::lcd::print(4, "Controller text error %d", display_error);
          }
        }
      }
    }
    const bool up_pressed = master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_UP);
    const bool l2_pressed = master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_L2);
    const bool l2_held = master.get_digital(pros::E_CONTROLLER_DIGITAL_L2);
    const bool sequence_active = up_sequence_active.load();
    const bool start_sequence = (l2_pressed || (up_pressed && match_loading_enabled)) &&
                                !sequence_active;
    if (up_pressed && !match_loading_enabled && !l2_pressed && !sequence_active) {
      lift_bump_started_at = now;
      lift_bump_active = true;
    }
    if (!sequence_active) {
      l2_sequence_running = start_sequence && l2_pressed;
    }
    const bool claw_closed = !l2_sequence_running && !l2_pressed && !l2_held &&
                             !master.get_digital(pros::E_CONTROLLER_DIGITAL_L1);
    if (!claw_commanded || claw_closed != claw_was_closed) {
      move_claw_b(claw_closed ? ClawBAction::Close : ClawBAction::Open);
      claw_was_closed = claw_closed;
      claw_commanded = true;
    }

    if (start_sequence) {
      lift_bump_active = false;
      if (l2_pressed) {
        spin.move(0);
      }
      chassis.drive_mode_set(ez::DISABLE);
      const int turn_degrees = left_side ? -90 : 90;
      if (l2_pressed) {
        forward_duration_ms.store(left_side ? l2_left_forward_cruise_ms : l2_right_forward_cruise_ms);
        // Pick the L2 sensor targets for the side currently selected on the controller.
        straight_targets.store(left_side ? &l2_left_targets : &l2_right_targets);
        up_turn_degrees.store(match_loading_enabled ? -turn_degrees : 0);
        const auto match_loading_backup_ms =
            left_side ? match_loading_left_backup_ms : match_loading_right_backup_ms;
        backup_duration_ms.store(match_loading_enabled ? match_loading_backup_ms : l2_short_backup_ms);
        // Give the claw time to release the pin before starting the backup.
        pre_backup_delay_ms.store(match_loading_enabled ? 500 : l2_short_release_delay_ms);
      } else {
        forward_duration_ms.store(left_side ? up_left_forward_cruise_ms : up_right_forward_cruise_ms);
        // Pick the Up sensor targets for the side currently selected on the controller.
        straight_targets.store(left_side ? &up_left_targets : &up_right_targets);
        up_turn_degrees.store(turn_degrees);
        backup_duration_ms.store(left_side ? up_left_backup_ms : up_right_backup_ms);
        pre_backup_delay_ms.store(200);
      }
      up_sequence_active.store(true);
    }

    const bool sequence_running = up_sequence_active.load();
    if (now - toggle_started_at >= toggle_duration_ms) {
      const bool toggle_was_running = toggle_duration_ms > 0;
      toggle_duration_ms = 0;
      if (!sequence_running) {
        if (master.get_digital(pros::E_CONTROLLER_DIGITAL_X)) {
          toggle_duration_ms = 525;
        } else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_B)) {
          toggle_duration_ms = 250;
        }
      }
      toggle_started_at = now;
      if (toggle_was_running || toggle_duration_ms > 0) {
        toggle.move(toggle_duration_ms > 0 ? 254 : 0);
      }
    }

    lift_bump_active = lift_bump_active && now - lift_bump_started_at < lift_bump_duration_ms;
    //lift
    if(master.get_digital(pros::E_CONTROLLER_DIGITAL_R1)){
      //up
      lift.move(127);
    } else if(master.get_digital(pros::E_CONTROLLER_DIGITAL_R2)){
      //down
      lift.move(-127);
    } else if (l2_sequence_running || l2_pressed || l2_held) {
      // During L2, hold the lift unless the driver presses R1 or R2.
      lift.brake();
    } else if (toggle_duration_ms > 0) {
      lift.move(-80);
    } else {
      lift.move(lift_bump_active ? 64 : 0);
    }

    if (sequence_running) {
      pros::delay(ez::util::DELAY_TIME);
      continue;
    }

    chassis.opcontrol_arcade_standard(ez::SPLIT);

    //spin
    if (l2_held) {
      spin.move(match_loading_enabled ? 0 : l2_release_spin_power);
    } else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_B)) {
      spin.move(0);
    } else {
      spin.move(64);
    }

    if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_Y)) {
      autonomous();
      claw_commanded = false;
    }

    //if(master.get_digital(pros::E_CONTROLLER_DIGITAL_A)){
      //spin.move(0);
      //move_claw_b(ClawBAction::Open);
      //chassis.drive_set(-60, -60);
      //pros::delay(500);
      //chassis.drive_set(30, 30);
      //pros::delay(300);
      //chassis.drive_set(-60, -60);
      //pros::delay(500);
    //}
    
    // double battery_level = pros::battery::get_capacity();
    // master.print(0, 0, "Batt: %d%%   ", (int)battery_level); 

    pros::delay(ez::util::DELAY_TIME); // This is used for timer calculations!  Keep this ez::util::DELAY_TIME

  }
}

