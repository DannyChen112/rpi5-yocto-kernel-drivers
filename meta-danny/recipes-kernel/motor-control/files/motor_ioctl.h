#ifndef MOTOR_IOCTL_H
#define MOTOR_IOCTL_H

#define MOTOR_MAGIC    'M'
#define MOTOR_CMD_FORWARD   _IO(MOTOR_MAGIC, 0)
#define MOTOR_CMD_BACKWARD  _IO(MOTOR_MAGIC, 1)
#define MOTOR_CMD_BRAKE   _IO(MOTOR_MAGIC, 2)
#define MOTOR_CMD_COAST  _IO(MOTOR_MAGIC, 3)
#define MOTOR_CMD_SET_SPEED  _IOW(MOTOR_MAGIC, 4, int)

struct encoder_status {
    long long tick_count;     // raw accumulated ticks (signed)
    int deg_per_sec;                  // speed from periodic sampling
    int angle_deg;            // absolute angle, 0-359
    int cumulative_deg;       // cumulative angle (no wrap-around)
};

#define MOTOR_CMD_GET_ENCODER  _IOR(MOTOR_MAGIC, 5, struct encoder_status)
#define MOTOR_CMD_RESET_TICKS  _IO(MOTOR_MAGIC, 6)

#endif