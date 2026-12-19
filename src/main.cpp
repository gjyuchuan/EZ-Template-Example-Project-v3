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

/*// SENSOR SETUP: Replace the zeros with the installed hardware values.
// A zero tracking port or diameter keeps the timed moves active.
constexpr std::uint8_t tracking_rotation_port = 0;
// Set to true if the Rotation Sensor position decreases when the robot rolls forward.
constexpr bool tracking_rotation_reversed = false;
constexpr double tracking_wheel_diameter_in = 0.0;  // Measure the tracking wheel across its center.
constexpr double wheel_turns_per_sensor_turn = 1.0;  // 1.0 for a direct-drive wheel.
constexpr std::uint8_t front_distance_port = 0;     // Zero disables the range check.
*/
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
    //Auton("hRight", hRight),
    //Auton("quadrentTop", hLeft),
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
    if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_DOWN) && !chassis.pid_tuner_enabled()) {
      left_side = !left_side;
      pros::lcd::set_text(side_display_line, left_side ? "Side: LEFT" : "Side: RIGHT");
    }
    if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_LEFT) && !chassis.pid_tuner_enabled()) {
      match_loading_enabled = !match_loading_enabled;
      pros::lcd::set_text(6, match_loading_enabled ? "Match Loading: ON" : "Match Loading: OFF");
    }
    const auto now = pros::millis();
   //  DISPLAY 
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
    const bool start_sequence = (l2_pressed || 
                                    (up_pressed && match_loading_enabled)) &&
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

     if (!pros::competition::is_connected()) {
      // Press B to open/close the PID Tuner menu on the Brain screen
      // Controller Button	What PID Tuner Uses It For
      // DIGITAL_UP / DIGITAL_DOWN	Navigates vertically through the PID constant menu.
      // DIGITAL_LEFT / DIGITAL_RIGHT	Navigates horizontally across pages/constants.
      // DIGITAL_A / DIGITAL_Y	Increments (A) and decrements (Y) the selected value.
      // DIGITAL_B	Toggles PID Tuner on and off (in the default opcontrol example).
      // DIGITAL_Y	Triggers autonomous() (in the default opcontrol example).
      if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_B)) {
        chassis.pid_tuner_toggle();
      }
      chassis.pid_tuner_iterate(); // Updates Brain screen & reads D-Pad adjustments
    }
    if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_Y) && !chassis.pid_tuner_enabled()) {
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

