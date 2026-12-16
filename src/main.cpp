#include "main.h"
#include <algorithm>
#include <cctype>
#include <string>
#include <cstdint>

// Asset
ASSET(path_txt);

// Controller
pros::Controller master(pros::E_CONTROLLER_MASTER);

// Claw motor
pros::MotorGroup claw({11}, pros::MotorGearset::red);

// AI Vision Sensor
pros::AIVision ai_vision(12);

pros::AIVision::Color color_red = {
    .id = 1,
    .red = 187,
    .green = 27,
    .blue = 77,
    .hue_range = 8,
    .saturation_range = 0.30
};

// --- Motors ---
MotorGroup leftMotors({1, 9});
MotorGroup rightMotors({-2, -10});

MotorGroup intakeMotors({8, -3});
Motor intakeLiftMotor(-5);
Motor trayLiftMotor(7);

// --- Drivetrain Configuration ---
Drivetrain drivetrain(
    &leftMotors,
    &rightMotors,
    12.0,
    Omniwheel::NEW_4,
    200,
    2
);

// --- Odometry Sensors ---
Imu imu(19);

OdomSensors sensors(
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    &imu
);

// --- PID Controllers ---
ControllerSettings lateral_controller(
    4, 0, 5, 1, 1, 100, 3, 500, 20
);

ControllerSettings angular_controller(
    5, 0, 6, 3, 1, 100, 3, 500, 10
);

// --- Initialize Chassis ---
Chassis chassis(
    drivetrain,
    lateral_controller,
    angular_controller,
    sensors
);



// LCD BUTTON

void on_center_button() {

    static bool pressed = false;
    pressed = !pressed;

    if (pressed) {
        lcd::set_text(2, "I was pressed!");
    }
    else {
        lcd::clear_line(2);
    }
}



// INITIALIZE

void initialize() {

    lcd::initialize();

    lcd::set_text(1, "Hello BH Student!");

    lcd::register_btn1_cb(on_center_button);

    // Encoder Limits
    intakeLiftMotor.tare_position();
    trayLiftMotor.tare_position();

    // Set Brakes
    intakeLiftMotor.set_brake_mode(
        pros::E_MOTOR_BRAKE_HOLD
    );

    trayLiftMotor.set_brake_mode(
        pros::E_MOTOR_BRAKE_HOLD
    );

    claw.set_brake_mode(
        pros::E_MOTOR_BRAKE_HOLD
    );

    // Calibrate chassis
    chassis.calibrate();

    // Reset AI Vision
    ai_vision.reset();

    // Enable colour detection
    ai_vision.enable_detection_types(
        pros::AivisionModeType::colors
    );

    // Configure red signature
    ai_vision.set_color(color_red);

    pros::delay(100);

    pros::lcd::set_text(2, "VISION READY");
}

void disabled() {
}

void competition_initialize() {
}



// RED COLOUR DETECTION FUNCTION

bool redDetected() {

    auto objects = ai_vision.get_all_objects();

    for (const auto& obj : objects) {

        // IMPORTANT:
        // Check whether this is a colour detection
        if (!pros::AIVision::is_type(
                obj,
                pros::AivisionDetectType::color)) {

            continue;
        }

        // Check red signature ID
        if (obj.id == 1) {

            return true;
        }
    }

    return false;
}



// AUTONOMOUS

void autonomous() {

    const int OPEN_SPEED = 50;
    const int CLOSE_SPEED = 65;

    const int OPEN_TIME = 400;
    const int WAIT_TIME = 1000;
    const int CLOSE_TIME = 1200;

    const uint32_t SEARCH_TIMEOUT = 5000;

    bool foundRed = false;

    // STEP 1: OPEN CLAW
    pros::lcd::set_text(2, "OPENING CLAW");

    claw.move(OPEN_SPEED);

    pros::delay(OPEN_TIME);

    claw.brake();

    pros::lcd::set_text(2, "CLAW OPEN");

    // STEP 2: SEARCH FOR RED
    uint32_t startTime = pros::millis();

    pros::lcd::set_text(2, "SEARCHING RED");

    while (!foundRed &&
           pros::millis() - startTime < SEARCH_TIMEOUT) {

        foundRed = redDetected();

        pros::delay(50);
    }

    // STEP 3: RED DETECTED
    if (foundRed) {

        pros::lcd::set_text(2, "RED DETECTED!");

        // Wait 2 seconds
        pros::delay(WAIT_TIME);

        // STEP 4: CLOSE CLAW
        pros::lcd::set_text(2, "CLOSING CLAW");

        claw.move(-CLOSE_SPEED);

        pros::delay(CLOSE_TIME);

        claw.brake();

        pros::lcd::set_text(2, "GRAB COMPLETE");

    }

    else {

        claw.brake();

        pros::lcd::set_text(2, "NO RED FOUND");

    }
}



// OPERATOR CONTROL

void opcontrol() {

    while (true) {

        auto objects = ai_vision.get_all_objects();

        bool found_red = false;

        for (auto &obj : objects) {

            // Check colour detection type
            if (!pros::AIVision::is_type(
                    obj,
                    pros::AivisionDetectType::color)) {

                continue;
            }

            if (obj.id == 1) {

                pros::lcd::print(
                    1,
                    "ID:%d X:%d Y:%d W:%d H:%d",
                    obj.id,
                    obj.object.color.xoffset,
                    obj.object.color.yoffset,
                    obj.object.color.width,
                    obj.object.color.height
                );

                found_red = true;
                autonomous();

                break;
            }
        }

        if (!found_red) {

            pros::lcd::set_text(
                1,
                "No red detected!"
            );

        }

        pros::delay(100);
    }
}





// ==========================================
// BELOW IS THE CODE FOR DIRVER CONTROL THE CLAW (USED CNTROLLER)
// ==========================================

#include "main.h"

pros::Controller master(pros::E_CONTROLLER_MASTER);

pros::MotorGroup claw({11}, pros::MotorGearset::red);

void initialize() {

    claw.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);

}


void opcontrol() {

    const int CLAW_SPEED = 50;

    while (true) {

        // L1: Open claw
        if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {

            claw.move(50);

        }

        // L2: Close claw
        else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L2)) {

            claw.move(-50);

        }

        // Release buttons: Hold claw
        else {

            claw.brake();

        }

        pros::delay(20);
    }
}

