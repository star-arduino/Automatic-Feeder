#include <Wire.h> // 載入I2C通訊的程式庫
#include <RtcDS1302.h> // 載入DS1302 RTC時鐘模組的程式庫
#include <ThreeWire.h> // 載入三線式通訊的程式庫(DS1302 RTC的DAT, CLK, RST接腳會用到)
#include <Servo.h> // 載入伺服馬達控制的程式庫

ThreeWire myWire(9, 10, 8);  // 設定三條通訊線：DAT, CLK, RST
RtcDS1302<ThreeWire> Rtc(myWire); // 初始化 RTC 物件

Servo myServo; // 建立伺服馬達物件

const int servoPin = 7; // 伺服馬達接腳
const int ledPin_BLUE = 12; // 藍色LED接腳
const int ledPin_RED = 13; // 紅色LED接腳

bool triggeredToday = false; // 當日是否已觸發的旗標
unsigned long actionStartTime = 0; // 記錄動作啟動的時間
bool actionStarted = false; // 動作是否啟動的旗標

int lastPrintedSecond = -1; // 用來記錄上次顯示時間的秒數

void setup() {
  Serial.begin(9600); // 啟動序列埠通訊

  pinMode(6, OUTPUT); // 設定腳位6為輸出（控制裝置）
  pinMode(ledPin_BLUE, OUTPUT); // 設定藍色LED腳位為輸出
  pinMode(ledPin_RED, OUTPUT); // 設定紅色LED腳位為輸出
  digitalWrite(ledPin_RED, LOW); // 初始關閉紅色LED
  digitalWrite(ledPin_BLUE, LOW); // 初始關閉藍色LED

  Rtc.Begin(); // 啟動RTC
  Rtc.SetIsWriteProtected(false); // 關閉寫入保護
  Rtc.SetIsRunning(true); // 啟動RTC運作

  // 若第一次使用 RTC，請取消下方註解設定時間一次即可（設定後再註解掉）
  // RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__); // 取得編譯時間
  // Rtc.SetDateTime(compiled); // 設定RTC時間
}

void loop() {
  RtcDateTime now = Rtc.GetDateTime(); // 取得目前RTC時間

  // 每秒顯示一次 RTC 時間
  if (now.Second() != lastPrintedSecond) {
    lastPrintedSecond = now.Second(); // 更新已顯示的秒數
    Serial.print("現在時間: ");
    Serial.print(now.Year(), DEC);
    Serial.print('/');
    Serial.print(now.Month(), DEC);
    Serial.print('/');
    Serial.print(now.Day(), DEC);
    Serial.print(' ');
    Serial.print(now.Hour(), DEC);
    Serial.print(':');
    Serial.print(now.Minute(), DEC);
    Serial.print(':');
    Serial.println(now.Second(), DEC);
  }

  // 設定觸發時間：11:30:00（容許誤差3秒）
  int triggerHour = 11;
  int triggerMinute = 30;
  int triggerSecond = 0;

  // 當未觸發過且目前時間在設定的時間範圍內則執行
  if (!triggeredToday && now.Hour() == triggerHour && now.Minute() == triggerMinute && now.Second() >= triggerSecond && now.Second() < triggerSecond + 3) {

    digitalWrite(6, HIGH); // 啟動外部裝置（震動馬達）
    delay(1500); // 等待1.5秒

    digitalWrite(ledPin_BLUE, HIGH); // 開啟藍色LED

    myServo.attach(servoPin); // 連接伺服馬達
    myServo.write(125); // 伺服馬達轉到投擲飼料位置
    Serial.println("伺服馬達轉到投擲飼料位置");

    actionStartTime = millis(); // 記錄開始時間
    actionStarted = true; // 標記動作已開始
    triggeredToday = true; // 標記今日已觸發
  }

  // 動作開始後1秒讓伺服馬達回原位
  if (actionStarted && millis() - actionStartTime >= 1000) {
    myServo.write(35); // 馬達回到初始角度
    delay(500); // 等待馬達完成動作
    myServo.detach(); // 斷開馬達控制
    Serial.println("伺服馬達回到初始位置");

    digitalWrite(ledPin_BLUE, LOW); // 關閉藍色LED
    Serial.println("LED 關閉");

    delay(1500); // 等待1.5秒
    digitalWrite(6, LOW); // 關閉外部裝置

    actionStarted = false; // 動作完成
  }

  // 每日 00:00 重設觸發旗標（含 3 秒容錯）
  bool isResetTime =
    (now.Hour() == 0 && now.Minute() == 0 && now.Second() < 3);

  if (isResetTime) {
    triggeredToday = false; // 重設觸發狀態
    digitalWrite(ledPin_RED, HIGH); // 顯示紅色LED表示重設完成
  }
  else {
    digitalWrite(ledPin_RED, LOW); // 否則關閉紅色LED
  }

  delay(200);  // 稍作延遲，減少CPU使用率
}
