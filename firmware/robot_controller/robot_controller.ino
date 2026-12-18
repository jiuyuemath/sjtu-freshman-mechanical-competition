#include <PS2X_lib.h>
#include <Emakefun_MotorDriver.h>
#include <Servo.h>
#include <math.h>

// ========== PS2 接收器 ==========
#define PS2_CLK   13
#define PS2_CMD   11
#define PS2_DAT   12
#define PS2_ATT   10

// ========== 电机驱动板 ==========
#define FL_MOTOR M1
#define FR_MOTOR M2
#define RL_MOTOR M3
#define RR_MOTOR M4

Emakefun_MotorDriver mMotor = Emakefun_MotorDriver(0x60);

// ========== 舵机 ==========
#define THROW_SERVO_PIN       6
#define AIM_SERVO_PIN         5

Servo throwServo;
Servo aimServo;

// ========== 摩擦轮 ESC ==========
#define ESC8_PIN   8
#define ESC9_PIN   9

Servo esc8;
Servo esc9;

const int ESC_MIN      = 1000;
const int ESC_L1_SPEED = 1390;
const int ESC_L2_SPEED = 1500;

// ========== ★ 新增：L2 限时保护 ==========
const unsigned long L2_MAX_HOLD_MS = 8000;   // L2 最长持续 8 秒，超时降 L1
unsigned long l2StartTime = 0;
bool l2Held = false;
bool l2TimeoutWarned = false;

// ========== 按键设置 ==========
#define AUTO_BUTTON  PSB_SQUARE
#define THROW_BUTTON PSB_TRIANGLE
#define AIM_BUTTON   PSB_CROSS
#define MOVE_BUTTON  PSB_R1
#define STOP_BUTTON  PSB_START

// ========== 参数 ==========
const int DEAD_ZONE  = 25;
const int MAX_SPEED  = 4095;

const float RAMP_START_STEP      = 0.15f;
const float RAMP_UP_STEP         = 0.055f;
const float RAMP_DOWN_STEP       = 0.22f;
const float START_KICK_THRESHOLD = 0.10f;

const unsigned long BRAKE_FRAME_MS      = 20;
const int           BRAKE_FRAMES        = 12;
const int           BRAKE_MARGIN_FRAMES = 2;
const int           BRAKE_HOLD_PERCENT  = 60;
const float         BRAKE_GAIN          = 0.55f;

const float DPAD_MOVE_SPEED = 0.60f;

// ========== PCA9685 电机通道映射 ==========
const uint8_t M1_FWD_CH = 8;
const uint8_t M1_BWD_CH = 9;
const uint8_t M2_FWD_CH = 11;
const uint8_t M2_BWD_CH = 10;
const uint8_t M3_FWD_CH = 12;
const uint8_t M3_BWD_CH = 13;
const uint8_t M4_FWD_CH = 15;
const uint8_t M4_BWD_CH = 14;

// ========== 麦轮参数 ==========
const float DRIVE_SPEED_SCALE = 0.60f;
const float TURN_GAIN = 0.60f;
const float STRAFE_GAIN = 0.60f;
const int TURN_DIRECTION   = -1;
const int STRAFE_DIRECTION = -1;

// ========== 舵机时间 ==========
const unsigned long THROW_FIRE_TIME = 1500;
const unsigned long THROW_COOL_TIME = 1500;
const unsigned long AIM_TIME = 2000;

// ========== 舵机角度 ==========
const int THROW_SERVO_HOME = 130;
const int throwFireAngle   = 40;
const int AIM_SERVO_HOME = 10;
const int AIM_SERVO_FIRE = 100;
const int THROW_SPEED = 3;
const int AIM_SPEED   = 8;
const int EMERGENCY_HOME_SPEED = 1;

// ========== 全局变量 ==========
PS2X ps2x;

int ps2_err = 0;
int linkLost = 1;
int lostCount = 0;
float flNow = 0;
float frNow = 0;
float rlNow = 0;
float rrNow = 0;
bool emergencyStop = false;

unsigned long lastReconnectAttempt = 0;
const unsigned long RECONNECT_INTERVAL = 2000;

unsigned long lastDebugTime = 0;
const unsigned long DEBUG_INTERVAL = 500;

const int FL_DIRECTION = 1;
const int FR_DIRECTION = 1;
const int RL_DIRECTION = 1;
const int RR_DIRECTION = 1;

bool braking = false;
unsigned long brakeStartTime = 0;
float brakeBaseFl = 0, brakeBaseFr = 0, brakeBaseRl = 0, brakeBaseRr = 0;
unsigned long driveFrameCount = 0;
unsigned long brakeDuration   = 0;
unsigned long brakeHoldTime   = 0;

enum LauncherState{READY,FIRING,COOLDOWN};
LauncherState ThrowerState = READY;

enum AimState { CLOSE, OPEN };
AimState aimState = CLOSE;

unsigned long ThrowStartTime = 0;
unsigned long AimServoTime = 0;

enum RobotMode{MANUAL,AUTO};
RobotMode mode=MANUAL;
enum AutoState{AUTO_FORWARD,AUTO_STRAFE,AUTO_TURN,AUTO_FINISH};
AutoState autoState;
unsigned long autoStart = 0;
const int autoForwardTime = 1000;
const int autoStrafeTime = 800;
const int autoTurnTime = 800;

enum EmergencyReason { NONE, BUTTON, PS2_LOST };
EmergencyReason emReason = NONE;

// ========== 函数前置声明 ==========
void checkEmergency();
void emergencyStopRobot();
bool canReleaseEmergency();
void releaseEmergency();
void resetRobot();

float curve(float v);
void rampTo(float &now, float target);
void setMotor(int motorID, float speed);
void stopAllMotors();
void driveMecanum(float forward, float strafe, float rotate);
void updateMecanum(bool state);

void servoInit();
void escInit();
void setServo(Servo &servo, int angle, int speed);
void updateServo();
void updateThrowFire();
void fireThrowServo();
void updateThrowServo();
void updateAimFire();
void fireAimServo();
void updateAimServo();
void updateFrictionWheels();

void debugPrint();
void printPS2Buttons();
void printJoystickRaw();
void checkMode();
void autoMove();
void startAuto();

// ===== 安全防护 =====

void checkEmergency(){
    if(ps2x.ButtonPressed(STOP_BUTTON)){
        if(!emergencyStop){
            emergencyStopRobot();
        }
        else{
            releaseEmergency();
        }
    }
}

void emergencyStopRobot(){
    emergencyStop = true;
    emReason = BUTTON;
    stopAllMotors();
    esc8.writeMicroseconds(ESC_MIN);
    esc9.writeMicroseconds(ESC_MIN);
    l2Held = false;
    l2TimeoutWarned = false;
    setServo(throwServo, THROW_SERVO_HOME, EMERGENCY_HOME_SPEED);
    setServo(aimServo,   AIM_SERVO_HOME,   EMERGENCY_HOME_SPEED);
    ThrowerState = READY;
    aimState = CLOSE;
    ThrowStartTime = 0;
    AimServoTime = 0;
    Serial.println("!!! EMERGENCY STOP !!!");
}

bool canReleaseEmergency(){
    if(linkLost != 0) return false;
    if(ps2x.Button(MOVE_BUTTON)) return false;
    if(abs(ps2x.Analog(PSS_LX) - 128) > DEAD_ZONE) return false;
    if(abs(ps2x.Analog(PSS_LY) - 128) > DEAD_ZONE) return false;
    if(abs(ps2x.Analog(PSS_RX) - 128) > DEAD_ZONE) return false;
    if(abs(ps2x.Analog(PSS_RY) - 128) > DEAD_ZONE) return false;
    return true;
}

void releaseEmergency(){
    if(!canReleaseEmergency()){
        Serial.println("Release denied: center sticks / release R1");
        return;
    }
    resetRobot();
    emergencyStop = false;
    Serial.println("SYSTEM READY");
}

void resetRobot(){
    stopAllMotors();
    esc8.writeMicroseconds(ESC_MIN);
    esc9.writeMicroseconds(ESC_MIN);
    l2Held = false;
    l2TimeoutWarned = false;
    setServo(throwServo, THROW_SERVO_HOME, THROW_SPEED);
    ThrowerState = READY;
    ThrowStartTime = 0;
    setServo(aimServo, AIM_SERVO_HOME, AIM_SPEED);
    aimState = CLOSE;
    AimServoTime = 0;
    mode = MANUAL;
    autoState = AUTO_FINISH;
    autoStart = 0;
    lostCount = 0;
    emReason = NONE;
}

//========== 麦轮底盘 ==========

float curve(float v){
    return 0.4f*v*v*v + 0.6f*v;
}

void rampTo(float &now, float target){
    const float EPS = 0.02f;

    if(fabs(target) < 1e-6f){
        now = 0.0f;
        return;
    }

    if(fabs(now - target) < 1e-6f) return;

    bool sameDir = (fabs(now) < EPS) || ((now > 0.0f) == (target > 0.0f));

    float step;
    if(!sameDir){
        step = RAMP_DOWN_STEP;
    }
    else if(fabs(target) <= fabs(now)){
        step = RAMP_DOWN_STEP;
    }
    else if(fabs(now) < START_KICK_THRESHOLD){
        step = RAMP_START_STEP;
    }
    else{
        step = RAMP_UP_STEP;
    }

    if(now < target){
        now += step;
        if(now > target) now = target;
    }
    else{
        now -= step;
        if(now < target) now = target;
    }

    if(fabs(now) < EPS) now = 0.0f;
}

void setMotor(int motorID, float speed){
    speed = constrain(speed, -1.0f, 1.0f);
    int pwmVal = (int)(abs(speed) * MAX_SPEED);
    if(pwmVal > MAX_SPEED) pwmVal = MAX_SPEED;

    uint8_t fwdCh, bwdCh;
    switch(motorID){
        case M1: fwdCh = M1_FWD_CH; bwdCh = M1_BWD_CH; break;
        case M2: fwdCh = M2_FWD_CH; bwdCh = M2_BWD_CH; break;
        case M3: fwdCh = M3_FWD_CH; bwdCh = M3_BWD_CH; break;
        case M4: fwdCh = M4_FWD_CH; bwdCh = M4_BWD_CH; break;
        default: return;
    }

    if(speed > 0){
        mMotor.setPWM(bwdCh, 0);
        mMotor.setPWM(fwdCh, pwmVal);
    }
    else if(speed < 0){
        mMotor.setPWM(fwdCh, 0);
        mMotor.setPWM(bwdCh, pwmVal);
    }
    else{
        mMotor.setPWM(fwdCh, 0);
        mMotor.setPWM(bwdCh, 0);
    }
}

void stopAllMotors(){
    setMotor(FL_MOTOR, 0);
    setMotor(FR_MOTOR, 0);
    setMotor(RL_MOTOR, 0);
    setMotor(RR_MOTOR, 0);
    flNow = 0; frNow = 0; rlNow = 0; rrNow = 0;
    braking = false;
    driveFrameCount = 0;
}

void driveMecanum(float forward, float strafe, float rotate){
    forward = curve(forward);
    strafe  = curve(strafe);
    rotate  = curve(rotate);

    strafe *= STRAFE_DIRECTION;
    rotate *= TURN_DIRECTION;

    float flTarget = forward + strafe * STRAFE_GAIN + rotate * TURN_GAIN;
    float frTarget = forward - strafe * STRAFE_GAIN - rotate * TURN_GAIN;
    float rlTarget = forward - strafe * STRAFE_GAIN + rotate * TURN_GAIN;
    float rrTarget = forward + strafe * STRAFE_GAIN - rotate * TURN_GAIN;

    flTarget *= FL_DIRECTION;
    frTarget *= FR_DIRECTION;
    rlTarget *= RL_DIRECTION;
    rrTarget *= RR_DIRECTION;

    float m = 0;
    m = max(m, abs(flTarget));
    m = max(m, abs(frTarget));
    m = max(m, abs(rlTarget));
    m = max(m, abs(rrTarget));
    if(m > 1.0f){
        flTarget /= m;
        frTarget /= m;
        rlTarget /= m;
        rrTarget /= m;
    }

    flTarget *= DRIVE_SPEED_SCALE;
    frTarget *= DRIVE_SPEED_SCALE;
    rlTarget *= DRIVE_SPEED_SCALE;
    rrTarget *= DRIVE_SPEED_SCALE;

    rampTo(flNow, flTarget);
    rampTo(frNow, frTarget);
    rampTo(rlNow, rlTarget);
    rampTo(rrNow, rrTarget);

    setMotor(FL_MOTOR, flNow);
    setMotor(FR_MOTOR, frNow);
    setMotor(RL_MOTOR, rlNow);
    setMotor(RR_MOTOR, rrNow);
}

void updateMecanum(bool state){
    float forward = 0, strafe = 0, rotate = 0;
    bool dpadActive = false;

    if(state){
        if(ps2x.Button(PSB_PAD_UP)){
            forward = +DPAD_MOVE_SPEED;
            dpadActive = true;
        }
        else if(ps2x.Button(PSB_PAD_DOWN)){
            forward = -DPAD_MOVE_SPEED;
            dpadActive = true;
        }
        else if(ps2x.Button(PSB_PAD_LEFT)){
            rotate = +DPAD_MOVE_SPEED;
            dpadActive = true;
        }
        else if(ps2x.Button(PSB_PAD_RIGHT)){
            rotate = -DPAD_MOVE_SPEED;
            dpadActive = true;
        }
    }

    if(state && !dpadActive){
        int lx = ps2x.Analog(PSS_LX);
        int ly = ps2x.Analog(PSS_LY);
        int rx = ps2x.Analog(PSS_RX);

        if(abs(lx-128) < DEAD_ZONE) lx = 128;
        if(abs(ly-128) < DEAD_ZONE) ly = 128;
        if(abs(rx-128) < DEAD_ZONE) rx = 128;

        forward = -(ly-128)/128.0f;
        rotate  = -(lx-128)/128.0f;
        strafe  =  (rx-128)/128.0f;
    }

    bool targetZero = (fabs(forward) < 0.01f && fabs(strafe) < 0.01f && fabs(rotate) < 0.01f);

    if(!targetZero){
        braking = false;
        driveFrameCount++;
        driveMecanum(forward, strafe, rotate);
        return;
    }

    bool moving = (fabs(flNow) > 0.01f || fabs(frNow) > 0.01f ||
                   fabs(rlNow) > 0.01f || fabs(rrNow) > 0.01f);

    if(!braking && moving){
        int actualFrames = (int)driveFrameCount - BRAKE_MARGIN_FRAMES;
        if(actualFrames > BRAKE_FRAMES) actualFrames = BRAKE_FRAMES;
        if(actualFrames < 0) actualFrames = 0;

        Serial.print("[BRAKE] driveFrames=");
        Serial.print(driveFrameCount);
        Serial.print(" actualFrames=");
        Serial.println(actualFrames);

        if(actualFrames == 0){
            stopAllMotors();
            return;
        }

        braking = true;
        brakeStartTime = millis();
        brakeBaseFl = flNow;
        brakeBaseFr = frNow;
        brakeBaseRl = rlNow;
        brakeBaseRr = rrNow;

        brakeDuration = (unsigned long)actualFrames * BRAKE_FRAME_MS;
        brakeHoldTime = brakeDuration * BRAKE_HOLD_PERCENT / 100;

        driveFrameCount = 0;
    }

    if(braking){
        unsigned long elapsed = millis() - brakeStartTime;

        if(elapsed >= brakeDuration){
            braking = false;
            stopAllMotors();
        } else {
            unsigned long decayTime = brakeDuration - brakeHoldTime;
            if(decayTime == 0) decayTime = 1;

            float ratio;
            if(elapsed < brakeHoldTime){
                ratio = 1.0f;
            } else {
                ratio = 1.0f - (float)(elapsed - brakeHoldTime) / (float)decayTime;
            }

            float k = BRAKE_GAIN * ratio;
            setMotor(FL_MOTOR, -brakeBaseFl * k);
            setMotor(FR_MOTOR, -brakeBaseFr * k);
            setMotor(RL_MOTOR, -brakeBaseRl * k);
            setMotor(RR_MOTOR, -brakeBaseRr * k);
        }
    } else {
        stopAllMotors();
    }
}

//========== 摩擦轮（★ 加限时保护）==========
void updateFrictionWheels(){
    if(emergencyStop || linkLost){
        esc8.writeMicroseconds(ESC_MIN);
        esc9.writeMicroseconds(ESC_MIN);
        l2Held = false;
        l2TimeoutWarned = false;
        return;
    }

    bool l2Pressed = ps2x.Button(PSB_L2);

    if(l2Pressed){
        if(!l2Held){
            l2Held = true;
            l2StartTime = millis();
            l2TimeoutWarned = false;
            Serial.println("[L2] hold start");
        }

        unsigned long held = millis() - l2StartTime;
        if(held >= L2_MAX_HOLD_MS){
            // 超时强制降到 L1，防止 ESC 长时间满速暴走
            esc8.writeMicroseconds(ESC_L1_SPEED);
            esc9.writeMicroseconds(ESC_L1_SPEED);
            if(!l2TimeoutWarned){
                l2TimeoutWarned = true;
                Serial.println("[SAFE] L2 timeout -> forced L1");
            }
            return;
        }

        esc8.writeMicroseconds(ESC_L2_SPEED);
        esc9.writeMicroseconds(ESC_L2_SPEED);
    }
    else if(ps2x.Button(PSB_L1)){
        esc8.writeMicroseconds(ESC_L1_SPEED);
        esc9.writeMicroseconds(ESC_L1_SPEED);
        l2Held = false;
    }
    else{
        esc8.writeMicroseconds(ESC_MIN);
        esc9.writeMicroseconds(ESC_MIN);
        l2Held = false;
    }
}

//========== 舵机 ==========

void servoInit(){
    throwServo.attach(THROW_SERVO_PIN);
    aimServo.attach(AIM_SERVO_PIN);
    delay(100);
    setServo(throwServo, THROW_SERVO_HOME, THROW_SPEED);
    setServo(aimServo, AIM_SERVO_HOME, AIM_SPEED);
    delay(300);
}

void escInit(){
    esc8.attach(ESC8_PIN);
    esc9.attach(ESC9_PIN);
    esc8.writeMicroseconds(ESC_MIN);
    esc9.writeMicroseconds(ESC_MIN);
    Serial.println("ESC arming...");
    delay(3000);
    Serial.println("ESC armed");
}

void setServo(Servo &servo, int angle, int speed){
    angle = constrain(angle, 0, 180);
    (void)speed;
    servo.write(angle);
}

void updateServo(){
    updateThrowFire();
    updateThrowServo();
    updateAimFire();
    updateAimServo();
}

void updateThrowFire(){
    if(emergencyStop) return;
    if(ps2x.ButtonPressed(THROW_BUTTON) && ThrowerState == READY){
        fireThrowServo();
    }
}

void fireThrowServo(){
    setServo(throwServo, throwFireAngle, THROW_SPEED);
    Serial.print(">>> TRIANGLE fired, throwServo -> ");
    Serial.println(throwFireAngle);
    ThrowerState = FIRING;
    ThrowStartTime = millis();
}

void updateThrowServo(){
    switch(ThrowerState){
        case READY: break;
        case FIRING:
            if(millis() - ThrowStartTime >= THROW_FIRE_TIME){
                setServo(throwServo, THROW_SERVO_HOME, THROW_SPEED);
                Serial.println(">>> throwServo reset");
                ThrowerState = COOLDOWN;
                ThrowStartTime = millis();
            }
            break;
        case COOLDOWN:
            if(millis() - ThrowStartTime >= THROW_COOL_TIME){
                ThrowerState = READY;
                Serial.println(">>> Launcher READY");
            }
            break;
    }
}

void updateAimFire(){
    if(emergencyStop) return;
    if(ps2x.ButtonPressed(AIM_BUTTON) && aimState == CLOSE){
        fireAimServo();
    }
}

void fireAimServo(){
    setServo(aimServo, AIM_SERVO_FIRE, AIM_SPEED);
    Serial.print(">>> CROSS fired, aimServo -> ");
    Serial.println(AIM_SERVO_FIRE);
    aimState = OPEN;
    AimServoTime = millis();
}

void updateAimServo(){
    switch(aimState){
        case CLOSE: break;
        case OPEN:
            if(millis() - AimServoTime >= AIM_TIME){
                setServo(aimServo, AIM_SERVO_HOME, AIM_SPEED);
                Serial.println(">>> aimServo reset");
                aimState = CLOSE;
            }
            break;
    }
}

//================= debug =================

void debugPrint(){
    Serial.print("[DBG] err=");
    Serial.print(ps2_err);
    Serial.print(" lost=");
    Serial.print(linkLost);
    Serial.print(" brk=");
    Serial.print(braking);
    Serial.print(" driveFrames=");
    Serial.print(driveFrameCount);
    Serial.print(" | FL=");
    Serial.print(flNow, 2);
    Serial.print(" FR=");
    Serial.print(frNow, 2);
    Serial.print(" RL=");
    Serial.print(rlNow, 2);
    Serial.print(" RR=");
    Serial.print(rrNow, 2);
    Serial.print(" | em=");
    Serial.println(emergencyStop);
}

void printJoystickRaw(){
    Serial.print("[JOY] LX=");
    Serial.print(ps2x.Analog(PSS_LX));
    Serial.print(" LY=");
    Serial.print(ps2x.Analog(PSS_LY));
    Serial.print(" RX=");
    Serial.print(ps2x.Analog(PSS_RX));
    Serial.print(" RY=");
    Serial.println(ps2x.Analog(PSS_RY));
}

void printPS2Buttons(){
    if(ps2x.ButtonPressed(PSB_SELECT))    Serial.println("[KEY] SELECT");
    if(ps2x.ButtonPressed(PSB_L3))        Serial.println("[KEY] L3");
    if(ps2x.ButtonPressed(PSB_R3))        Serial.println("[KEY] R3");
    if(ps2x.ButtonPressed(PSB_START))     Serial.println("[KEY] START");
    if(ps2x.ButtonPressed(PSB_PAD_UP))    Serial.println("[KEY] PAD_UP");
    if(ps2x.ButtonPressed(PSB_PAD_DOWN))  Serial.println("[KEY] PAD_DOWN");
    if(ps2x.ButtonPressed(PSB_PAD_LEFT))  Serial.println("[KEY] PAD_LEFT");
    if(ps2x.ButtonPressed(PSB_PAD_RIGHT)) Serial.println("[KEY] PAD_RIGHT");
    if(ps2x.ButtonPressed(PSB_L2))        Serial.println("[KEY] L2");
    if(ps2x.ButtonPressed(PSB_R2))        Serial.println("[KEY] R2");
    if(ps2x.ButtonPressed(PSB_L1))        Serial.println("[KEY] L1");
    if(ps2x.ButtonPressed(PSB_R1))        Serial.println("[KEY] R1");
    if(ps2x.ButtonPressed(PSB_TRIANGLE))  Serial.println("[KEY] TRIANGLE");
    if(ps2x.ButtonPressed(PSB_CIRCLE))    Serial.println("[KEY] CIRCLE");
    if(ps2x.ButtonPressed(PSB_CROSS))     Serial.println("[KEY] CROSS");
    if(ps2x.ButtonPressed(PSB_SQUARE))    Serial.println("[KEY] SQUARE");
}

//================= 自动模式 =================

void checkMode(){
    if(ps2x.ButtonPressed(AUTO_BUTTON)){
        startAuto();
    }
}

void autoMove(){
    switch(autoState){
        case AUTO_FORWARD:
            driveMecanum(0.40f, 0, 0);
            if(millis() - autoStart >= autoForwardTime){
                autoState = AUTO_STRAFE;
                autoStart = millis();
            }
            break;
        case AUTO_STRAFE:
            driveMecanum(0, 0.35f, 0);
            if(millis() - autoStart >= autoStrafeTime){
                autoState = AUTO_TURN;
                autoStart = millis();
            }
            break;
        case AUTO_TURN:
            driveMecanum(0, 0, 0.35f);
            if(millis() - autoStart >= autoTurnTime){
                autoState = AUTO_FINISH;
            }
            break;
        case AUTO_FINISH:
            stopAllMotors();
            mode = MANUAL;
            break;
    }
}

void startAuto(){
    mode = AUTO;
    autoState = AUTO_FORWARD;
    autoStart = millis();
    Serial.println(">>> AUTO mode start");
}

// ========== 主程序 ==========

void setup(){
    Serial.begin(9600);
    delay(500);
    Serial.println("===== v7.6.4 ESC L2 TIMEOUT PROTECTION =====");

    Serial.println("[1] mMotor.begin...");
    mMotor.begin(50);
    Serial.println("[1] done");
    delay(100);

    Serial.println("[2] servoInit...");
    servoInit();
    Serial.println("[2] done");

    Serial.println("[3] escInit...");
    escInit();
    Serial.println("[3] done");

    Serial.println("[4] PS2 init...");
    delay(2000);

    for(int attempt = 0; attempt < 5; attempt++){
        ps2_err = ps2x.config_gamepad(PS2_CLK, PS2_CMD, PS2_ATT, PS2_DAT, false, false);
        Serial.print("[4] attempt ");
        Serial.print(attempt + 1);
        Serial.print(" err=");
        Serial.println(ps2_err);

        if(ps2_err == 0 || ps2_err == 3 || ps2_err == 4) break;
        delay(1000);
    }

    if(ps2_err == 0) Serial.println("PS2 OK");
    else if(ps2_err == 3 || ps2_err == 4) Serial.println("PS2 partial");
    else Serial.println("PS2 FAILED");

    Serial.println("===== SETUP DONE =====");
}

void loop(){
    linkLost = (!ps2x.read_gamepad(false, false)) ? 1 : 0;

    updateServo();
    updateFrictionWheels();

    if(millis() - lastDebugTime > DEBUG_INTERVAL){
        lastDebugTime = millis();
        debugPrint();
        printJoystickRaw();
    }

    if(linkLost){
        lostCount++;

        if(lostCount == 3){
            Serial.println("[!!] PS2 lost x3");
        }

        if(lostCount >= 3 && lostCount < 6){
            stopAllMotors();
        }

        if(lostCount == 6){
            stopAllMotors();
            esc8.writeMicroseconds(ESC_MIN);
            esc9.writeMicroseconds(ESC_MIN);
            setServo(throwServo, THROW_SERVO_HOME, EMERGENCY_HOME_SPEED);
            setServo(aimServo,   AIM_SERVO_HOME,   EMERGENCY_HOME_SPEED);
            ThrowerState = READY;
            aimState = CLOSE;
            ThrowStartTime = 0;
            AimServoTime = 0;
            Serial.println("[!!] PS2 LOST x6, motors stopped");
        }

        if(millis() - lastReconnectAttempt > RECONNECT_INTERVAL){
            lastReconnectAttempt = millis();
            int err = ps2x.config_gamepad(PS2_CLK, PS2_CMD, PS2_ATT, PS2_DAT, false, false);
            if(err == 0 || err == 3 || err == 4){
                ps2_err = err;
                Serial.print("[++] PS2 reconnected err=");
                Serial.println(err);
                resetRobot();
                lostCount = 0;
            } else {
                Serial.print("[--] Reconnect failed err=");
                Serial.println(err);
            }
        }

        delay(20);
        return;
    }

    lostCount = 0;

    printPS2Buttons();

    checkEmergency();
    if(emergencyStop){
        stopAllMotors();
        esc8.writeMicroseconds(ESC_MIN);
        esc9.writeMicroseconds(ESC_MIN);
        delay(20);
        return;
    }

    if(mode == MANUAL){
        bool driveEnabled = ps2x.Button(MOVE_BUTTON);
        updateMecanum(driveEnabled);
        checkMode();
    }
    else if(mode == AUTO){
        autoMove();
    }

    delay(20);
}