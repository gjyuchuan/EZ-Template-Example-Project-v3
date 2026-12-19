#include "main.h"
#if ENABLE_LEMLIB
#include "lemlib/chassis/chassis.hpp"
#endif
#include "subsystems.hpp"

#include <cmath>
/////
// For installation, upgrading, documentations and tutorials, check out our website!
// https://ez-robotics.github.io/EZ-Template/
/////

// These are out of 127
const int DRIVE_SPEED = 110;  
const int TURN_SPEED = 90;
const int SWING_SPEED = 90;

void pid_test() {
  chassis.drive_sensor_reset();
  chassis.drive_imu_reset();

  // 1. Drive Test (Target: 24.00 in)
  chassis.pid_drive_set(24_in, 80, true, true);
  chassis.pid_wait();
  pros::lcd::print(4, "Drive: %.2f in (Target 24)", chassis.drive_sensor_right());
  pros::delay(1500);

  // 2. Turn Test (Target: 90.00 deg)
  chassis.pid_turn_set(90_deg, 80);
  chassis.pid_wait();
  pros::lcd::print(5, "Turn:  %.2f deg (Target 90)", chassis.drive_imu_get());
  pros::delay(1500);

  // 3. Swing Test (Target: 45.00 deg)
  //chassis.pid_swing_set(ez::e_swing::LEFT_SWING, 45_deg, 80);
  //chassis.pid_wait();
  //pros::lcd::print(6, "Swing: %.2f deg (Target 45)", chassis.drive_imu_get());

  // 4. Heading Test (Target: 48.00 in straight @ 0.00 deg)
  // Tip: Nudge the robot mid-drive to watch how fast it corrects back to 0 deg
  //chassis.drive_sensor_reset();
  //chassis.drive_imu_reset();
  //chassis.pid_drive_set(48_in, 80, true, true);
  //chassis.pid_wait();
  //pros::lcd::print(7, "Head:  %.2f deg (Target 0)", chassis.drive_imu_get());
}

void lRight(){
  //1pin
  chassis.pid_drive_set(10, 10, false, true);
  pros::Task([]{
    move_claw_b(ClawBAction::Close);
    lift.move(100);
    pros::delay(50);
    lift.move(0);
    spin.move(127); //spins the spin motor to get ready to spin the toggle
    toggle.move(127);
    chassis.pid_drive_set(-5, 10, false, true);
    pros::delay(500);
    toggle.move(0);
    lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
    lift.move(110); //lifts the dr4b  
    pros::delay(300);
    lift.move(0);
    return 0;
  });
  
  pros::delay(1000);
  spin.move(0);
  chassis.pid_swing_set(ez::e_swing::LEFT_SWING, 64_deg, 100, 0, false);
  chassis.pid_wait();
  chassis.pid_drive_set(14, 75, false, true);
  chassis.pid_wait();
  pros::delay(150);
  pros::Task([]{
    lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
    lift.move(-60); //lowers the dr4b  
    pros::delay(525);
    lift.move(0);
    pros::delay(100);
move_claw_b(ClawBAction::AutonRelease);
pros::delay(200);
    spin.move(0);
pros::delay(100);
    
    return 0;
  });
  pros::delay(300);
  lift.move(20); //lowers the dr4b
  pros::delay(400);
  lift.move(0);
  //goal pull out
  //chassis.pid_turn_set(70, 80, false);
  chassis.pid_wait();
  chassis.pid_drive_set(-15, 70, false, true);
  chassis.pid_wait();
  //turn to pin
  chassis.pid_turn_set(25, 80, false);
   chassis.pid_wait();
   //drive to 1st cup
    chassis.pid_drive_set(27, 75, false, true);
  chassis.pid_wait();
//move_claw_b(ClawBAction::AutonRelease);
  spin.move(127); //claw spin
  lift.move(-100); //lowers the dr4b  
  pros::delay(100); //kill momentum
  lift.move(0); 

chassis.pid_drive_set(19, 35, false, true);
chassis.pid_wait();
  move_claw_b(ClawBAction::Close);
  lift.move(110); //lifts the dr4b  
    pros::delay(500);
    lift.move(0);
  //chassis.pid_drive_set(9, 80, false, true);
  //chassis.pid_wait();
   //grab 1st pin
   //goal drive

   chassis.pid_turn_set(180, 80, false);
   chassis.pid_wait();
  chassis.pid_drive_set(22.5, 100, false, true);
  chassis.pid_wait();

  //lift down
  lift.move(-90); //lift the dr4b down
    pros::delay(500);
    lift.move(0);
    move_claw_b(ClawBAction::AutonRelease);
    spin.move(-20);
     pros::delay(100);

  //pull out and nexti
   chassis.pid_drive_set(-20, 100, false, true);
  chassis.pid_wait();

  //goal turn
  chassis.pid_turn_set(133, 80, false);
   chassis.pid_wait();

   //goal drive
  chassis.pid_drive_set(23, 100, false, true);
     lift.move(-100); //lowers the dr4b 
  chassis.pid_wait();
  lift.move(0); 

 spin.move(127); //claw spin
  lift.move(-100); //lowers the dr4b  
move_claw_b(ClawBAction::AutonRelease);
  pros::delay(100); //kill momentum
  lift.move(0); 
 chassis.pid_drive_set(11, 40, false, true);
  chassis.pid_wait();
  move_claw_b(ClawBAction::Close);

  //   chassis.pid_turn_set(270, 80, false);
  //  chassis.pid_wait();
  //   lift.move(100); //lowers the dr4b
  //   pros::delay(700);
  //   lift.move(0);
  //   chassis.pid_drive_set(22, 100, false, true);



  
}

// void lRight() {
//   // Zero the IMU heading at the start of auton so 0_deg is your starting orientation
//   chassis.drive_imu_reset(); 
//   lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);

//   // 1pin - Drive forward and start intake/lift sequence
//   chassis.pid_drive_set(10_in, 40, false, true); // Increased speed slightly from 10 so it doesn't stall
//   chassis.pid_wait();

//   move_claw_b(ClawBAction::Close);
//   lift.move(100);
//   pros::delay(50);
//   lift.move(0);

//   spin.move(127); 
//   toggle.move(127);
//   chassis.pid_drive_set(-5_in, 40, false, true);
//   chassis.pid_wait();

//   toggle.move(0);
//   lift.move(110); // Lifts the dr4b  
//   pros::delay(300);
//   lift.move(0);
//   spin.move(0);

//   // IMU-guided swing to 64 degrees
//   chassis.pid_swing_set(ez::e_swing::LEFT_SWING, 64_deg, 100, 0, false);
//   chassis.pid_wait();

//   // Drive to goal with IMU heading lock (true)
//   chassis.pid_drive_set(14_in, 75, false, true);
//   chassis.pid_wait();
//   pros::delay(150);

//   // Lower lift and release
//   lift.move(-60);
//   pros::delay(525);
//   lift.move(0);
//   pros::delay(100);
//   move_claw_b(ClawBAction::AutonRelease);
//   pros::delay(200);
//   spin.move(0);
//   pros::delay(100);

//   // Slight lift raise before backing out
//   lift.move(20);
//   pros::delay(400);
//   lift.move(0);

//   // Goal pull out
//   chassis.pid_drive_set(-15_in, 70, false, true);
//   chassis.pid_wait();

//   // IMU absolute turn to 25 degrees
//   chassis.pid_turn_set(25_deg, 80, false);
//   chassis.pid_wait();

//   // Drive to 1st cup
//   chassis.pid_drive_set(27_in, 75, false, true);
//   chassis.pid_wait();

//   spin.move(127);
//   lift.move(-100);
//   pros::delay(100);
//   lift.move(0); 

//   chassis.pid_drive_set(19_in, 35, false, true);
//   chassis.pid_wait();
  
//   move_claw_b(ClawBAction::Close);
//   lift.move(110);
//   pros::delay(500);
//   lift.move(0);

//   // IMU absolute turn to 180 degrees
//   chassis.pid_turn_set(180_deg, 80, false);
//   chassis.pid_wait();
  
//   chassis.pid_drive_set(22.5_in, 100, false, true);
//   chassis.pid_wait();

//   // Lift down & release
//   lift.move(-90);
//   pros::delay(500);
//   lift.move(0);
//   move_claw_b(ClawBAction::AutonRelease);
//   spin.move(-20);
//   pros::delay(100);

//   // Pull out and next
//   chassis.pid_drive_set(-20_in, 100, false, true);
//   chassis.pid_wait();

//   // IMU absolute turn to 133 degrees
//   chassis.pid_turn_set(133_deg, 80, false);
//   chassis.pid_wait();

//   // Goal drive
//   chassis.pid_drive_set(23_in, 100, false, true);
//   lift.move(-100);
//   chassis.pid_wait();
//   lift.move(0); 

//   spin.move(127);
//   lift.move(-100);
//   move_claw_b(ClawBAction::AutonRelease);
//   pros::delay(100);
//   lift.move(0); 

//   chassis.pid_drive_set(11_in, 40, false, true);
//   chassis.pid_wait();
//   move_claw_b(ClawBAction::Close);
// }



// void lLeft(){
//   //1pin
//   pros::Task([]{
//     move_claw_b(ClawBAction::Close);
//     spin.move(127); //spins the spin motor to get ready to spin the toggle
//     toggle.move(127);
//     pros::delay(1100);;                    
//     toggle.move(0);
//     lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
//     lift.move(110); //lifts the dr4b  
//     pros::delay(300);
//     lift.move(0);
//     return 0;
//   });
  
//   pros::delay(1000);
//   spin.move(0);
//   chassis.pid_swing_set(ez::e_swing::RIGHT_SWING, -62_deg, 100, 0, false);
//   chassis.pid_wait();
//   chassis.pid_drive_set(16, 80, false, true);
//   chassis.pid_wait();
//   pros::delay(150);
//   pros::Task([]{
//     lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
//     lift.move(-70); //lifts the dr4b  
//     pros::delay(500);
//     lift.move(0);
//     pros::delay(100);
//     spin.move(-20);
//     move_claw_b(ClawBAction::AutonRelease);
//     return 0;
//   });
//   pros::delay(300);
//   chassis.pid_turn_set(-70, 80, false);
//   chassis.pid_wait();
//   chassis.pid_drive_set(-15, 100, false, true);
//   chassis.pid_wait();

// }

void hRight(){
  pros::Task([]{
    move_claw_b(ClawBAction::Close);
    spin.move(127); //spins the spin motor to get ready to spin the toggle
    toggle.move(127);
    pros::delay(1100);
    toggle.move(0);
    lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
    lift.move(110); //lifts the dr4b  
    pros::delay(400);
    lift.move(0);
    return 0;
  });
  
  pros::delay(1000);
  spin.move(0);
  chassis.pid_swing_set(ez::e_swing::RIGHT_SWING, -62_deg, 100, 0, false);
  chassis.pid_wait();
  chassis.pid_drive_set(16, 80, false, true);
  chassis.pid_wait();
  pros::delay(150);
  pros::Task([]{
    lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
    lift.move(-70); //lifts the dr4b  
    pros::delay(500);
    lift.move(0);
    pros::delay(100);
    spin.move(-20);
    move_claw_b(ClawBAction::AutonRelease);
    return 0;
  });
  pros::delay(300);
  chassis.pid_turn_set(-70, 80, false);
  chassis.pid_wait();
  chassis.pid_drive_set(-15, 100, false, true);
  chassis.pid_wait();
}
void hLeft(){
  pros::Task([]{
    move_claw_b(ClawBAction::Close);
    spin.move(127); //spins the spin motor to get ready to spin the toggle
    toggle.move(127);
    pros::delay(1100);
    toggle.move(0);
    lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
    lift.move(110); //lifts the dr4b  
    pros::delay(400);
    lift.move(0);
    return 0;
  });
  
  pros::delay(1000);
  spin.move(0);
  chassis.pid_swing_set(ez::e_swing::RIGHT_SWING, -62_deg, 100, 0, false);
  chassis.pid_wait();
  chassis.pid_drive_set(16, 80, false, true);
  chassis.pid_wait();
  pros::delay(150);
  pros::Task([]{
    lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
    lift.move(-70); //lifts the dr4b  
    pros::delay(500);
    lift.move(0);
    pros::delay(100);
    spin.move(-20);
    move_claw_b(ClawBAction::AutonRelease);
    return 0;
  });
  pros::delay(300);
  chassis.pid_turn_set(-70, 80, false);
  chassis.pid_wait();
  chassis.pid_drive_set(-15, 100, false, true);
  chassis.pid_wait();
  // chassis.pid_drive_set(-2, 20, false, true);
  // chassis.pid_wait();
  
  // pros::delay(100);
  // chassis.pid_drive_set(-8, 100, false, true);
  // chassis.pid_wait();
   //stops motor from continously running
  // chassis.pid_drive_set(-4, 100, false, true); //moves back at the start
  // chassis.pid_wait();
  // chassis.pid_turn_set(0_deg, 127);
  // chassis.pid_wait();
  //  //stops dr4b from continously running
  // chassis.pid_drive_set(18, 80, false, true);// moves robot forward
  // chassis.pid_wait(); //waits for previous line of code to finish before continuing
  // chassis.pid_turn_set(90_deg, 127, false); //turns to the right 88 degrees 
  // chassis.pid_wait(); 
  // chassis.pid_drive_set(17, 127, false, true);  //moves to pin holder
  // chassis.pid_wait();
  // chassis.pid_turn_set(90_deg, 127, false); //turns to the right 88 degrees 
  // chassis.pid_wait(); 
  // lift.move(-64);
  // pros::delay(300);
  // lift.move(0);
  // spin.move(-32);
  // chassis.pid_drive_set(-10, 50, true); //backs up to get out of the way of the pin holder
  // chassis.pid_wait_until(9);
  // chassis.pid_wait();

}
///
// Constants
///
void default_constants() {
  chassis.pid_heading_constants_set(3, 0, 20);
  chassis.pid_drive_constants_set(15, 0.5, 31);
  chassis.pid_turn_constants_set(1.55, 0.1, 6);
  chassis.pid_swing_constants_set(8, 0, 30);

  chassis.pid_turn_exit_condition_set(20_ms, 3_deg, 100_ms, 7_deg, 100_ms, 500_ms);
  chassis.pid_swing_exit_condition_set(50_ms, 3_deg, 100_ms, 7_deg, 150_ms, 750_ms);
  chassis.pid_drive_exit_condition_set(50_ms, 1_in, 100_ms, 3_in, 100_ms, 500_ms);

  chassis.slew_drive_constants_set(7_in, 80);
}

