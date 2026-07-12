#include <Arduino.h>
#include <ServoTimer2.h>
#include <U8g2lib.h>
#include <SoftwareSerial.h>
#include <Wire.h>

// OLED显示器初始化（I2C通信）
U8X8_SSD1306_128X64_NONAME_HW_I2C u8x8(SCL,SDA,U8X8_PIN_NONE);

// M05大圆周舵机引脚（四轮）
ServoTimer2 m05L1, m05L2, m05R1, m05R2;
const int m05L1Pin = A0;   // 左前轮
const int m05L2Pin = 4;  // 左后轮
const int m05R1Pin = 8;   // 右前轮
const int m05R2Pin = 12;   // 右后轮

// 舵机引脚
ServoTimer2 servo1, servo2, servo3;
const int servo1Pin = 3;
const int servo2Pin = 7;
const int servo3Pin = 11;
const int servo11MaxAngle = 270;
const int servo11MinPulse = 750;
const int servo11MaxPulse = 2250;

// 舵机状态控制变量
int angle1 = 120, angle2 = 120, angle3 = 40;
int state1 = 0, state2 = 0, state3 = 0;

// GM65扫码模块串口初始化
SoftwareSerial gm65Serial(16,13); // RX, TX

// 字符串保存扫码内容
String scanData = "";

// 将角度转换为微秒
int angleToMicroseconds(int angle, int maxAngle = 180, int minPulse = 500, int maxPulse = 2500) {
  return map(constrain(angle, 0, maxAngle), 0, maxAngle, minPulse, maxPulse);
}

// 连续控制舵机角度
void updateServo(ServoTimer2& servo, int state, int& angle, int minAngle, int maxAngle, int minPulse = 500, int maxPulse = 2500) {
  if (state == 1 && angle < maxAngle) {
    angle++;
    servo.write(angleToMicroseconds(angle, maxAngle, minPulse, maxPulse));
    delay(5);
  } else if (state == -1 && angle > minAngle) {
    angle--;
    servo.write(angleToMicroseconds(angle, maxAngle, minPulse, maxPulse));
    delay(5);
  }
}

void resetArm() {
  angle1 = 84; angle2 = 0; angle3 = 50;
  state1 = state2 = state3 = 0;
  servo1.write(angleToMicroseconds(angle1));
  servo2.write(angleToMicroseconds(angle2));
  servo3.write(angleToMicroseconds(angle3, servo11MaxAngle, servo11MinPulse, servo11MaxPulse));
  delay(300);
}


// M05舵机轮控制（四轮）
void moveForward() {
  m05L1.write(590);
  m05L2.write(590);
  m05R1.write(2100);
  m05R2.write(2100); // 左两轮顺时针，右两轮逆时针
}
void moveBackward() {
  m05L1.write(2300);
  m05L2.write(2300);
  m05R1.write(915);
  m05R2.write(915); // 左两轮逆时针，右两轮顺时针
}
void turnLeft() {
  m05L1.write(2300);
  m05L2.write(2300);
  m05R1.write(2300);
  m05R2.write(2300); // 左两轮逆时针，右两轮顺时针
}
void turnRight() {
  m05L1.write(700);
  m05L2.write(700);
  m05R1.write(700);
  m05R2.write(700); // 左两轮顺时针，右两轮逆时针
}
void stopMotors() {
  m05L1.write(1500);
  m05L2.write(1500);
  m05R1.write(1500);
  m05R2.write(1500); // 四轮停止
}

void goright() {
  m05L1.write(700);
  m05L2.write(700);
  m05R1.write(1720);
  m05R2.write(1720); // 左右顺时针，左边速度快
}

void goleft() {
  m05L1.write(1280);
  m05L2.write(1280);
  m05R1.write(2200);
  m05R2.write(2200); // 左右顺时针，右边速度快
}

// 显示函数的工作过程
void showOnOLED(int line , int column , String data) {
  u8x8.clearDisplay();
  u8x8.drawString(line, column, data.c_str());
  u8x8.refreshDisplay();
}


void readGM65() {
  scanData = "";
  while(1){
    while(gm65Serial.available()) {
      delay(10); 
      scanData += (char)gm65Serial.read();
    }
    scanData.trim();  // 移除两端空白字符
    if(scanData.length() > 0) {
      Serial.print("result:");
      Serial.println(scanData);

      for (unsigned int i = 0; i < scanData.length(); i++) {
        Serial.print((uint8_t)scanData[i], HEX);
        Serial.print(" ");
      }

      Serial.println();
      break;
    }
  }
}

void get_qr_value() {
  readGM65();
  showOnOLED(0, 0, scanData);
}

void saoma() {
  showOnOLED(10, 30, "triangle");
}

void move11(){
      state3 = (angle3 < 192) ? 1 : -1;
      while (angle3 != 192) updateServo(servo3, state3, angle3, 0, servo11MaxAngle, servo11MinPulse, servo11MaxPulse);
      delay(300);
      state3 = -1;
      while (angle3 != 53) updateServo(servo3, state3, angle3, 0, servo11MaxAngle, servo11MinPulse, servo11MaxPulse);
      state3 = 0;
}

// void move11(){
//   state3 = (angle3 < 192) ? 1 : -1;
//   servo3.write(1816);
//   delay(300);
//   state3 = -1;
//   servo3.write(1066);
//   delay(300);
//   state3 = 1;
// }

void handleCommand(char cmd) {
  switch (cmd) {
    case 'F': moveForward(); break;
    case 'B': moveBackward(); break;
    case 'L': turnLeft(); break;
    case 'R': turnRight(); break;
    case 'S': stopMotors(); break;
    case 'D': goright(); break; 
    case 'E': goleft(); break;
    case '1': state1 = 1; break;
    case '2': state1 = -1; break;
    case '3': state2 = 1; break;
    case '4': state2 = -1; break;
    case '5': state3 = 1; break;
    case '6': state3 = -1; break;
    case '7': move11(); break;
    case '0': state1 = 0; break; 
    case 'A': state2 = 0; break; 
    case 'C': state3 = 0; break; 
    case 'Z': get_qr_value(); break; 
  }
}

void updateAllServos() {
  updateServo(servo1, state1, angle1, 0, 180);
  updateServo(servo2, state2, angle2, 0, 180);
  updateServo(servo3, state3, angle3, 0, servo11MaxAngle, servo11MinPulse, servo11MaxPulse);
}


void setup() {
  Serial.begin(9600);
  gm65Serial.begin(9600);

  // OLED初始化
  u8x8.begin();
  u8x8.setFont(u8x8_font_courB18_2x3_f);
  u8x8.clearDisplay();

 
  // 舵机初始化
  servo1.attach(servo1Pin);
  servo2.attach(servo2Pin);
  servo3.attach(servo3Pin);

  // 四轮M05舵机初始化
  m05L1.attach(m05L1Pin);
  m05L2.attach(m05L2Pin);
  m05R1.attach(m05R1Pin);
  m05R2.attach(m05R2Pin);
  resetArm();
  state1 = 0;
}

void loop() {  
  // 舵机控制
  updateAllServos();
  
  // 蓝牙指令处理
  if (Serial.available()) {
    char cmd = Serial.read();
    handleCommand(cmd);
  }
}
