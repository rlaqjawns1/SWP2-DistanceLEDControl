// Arduino pin assignment
#define PIN_LED   9
#define PIN_TRIG 12    // sonar sensor TRIGGER
#define PIN_ECHO 13    // sonar sensor ECHO

// configurable parameters
#define SND_VEL 346.0      // sound velocity at 24 celsius degree (unit: m/sec)
#define INTERVAL 25        // sampling interval (unit: msec)
#define PULSE_DURATION 10 // ultra-sound Pulse Duration (unit: usec)
#define _DIST_MIN 100.0    // minimum distance to be measured (unit: mm)
#define _DIST_MAX 300.0    // maximum distance to be measured (unit: mm)

#define TIMEOUT ((INTERVAL / 2) * 1000.0) // maximum echo waiting time (unit: usec)
#define SCALE (0.001 * 0.5 * SND_VEL) // coefficent to convert duration to distance

unsigned long last_sampling_time;    // unit: msec

void setup() {
  // initialize GPIO pins
  pinMode(PIN_LED, OUTPUT); // LED 핀을 출력으로 설정 (PWM 사용 가능 핀이어야 함)
  pinMode(PIN_TRIG, OUTPUT);  // sonar TRIGGER
  pinMode(PIN_ECHO, INPUT);   // sonar ECHO
  digitalWrite(PIN_TRIG, LOW);  // turn-off Sonar 
  
  // initialize serial port
  Serial.begin(57600);

  // 초기 샘플링 시간 설정
  last_sampling_time = millis();
}

void loop() { 
  float distance;
  int led_duty; // LED 밝기 제어를 위한 duty cycle 값

  // 다음 샘플링 시간까지 기다림.
  if (millis() < (last_sampling_time + INTERVAL))
    return;

  distance = USS_measure(PIN_TRIG, PIN_ECHO); // 거리 측정

  // 거리에 따라 LED duty cycle 계산
  if (distance <= _DIST_MIN) {
    // 100mm 이하: LED 꺼짐 (최소 밝기, analogWrite(pin, 255))
    led_duty = 255; 
  } else if (distance >= _DIST_MAX) {
    // 300mm 이상: LED 꺼짐 (최소 밝기, analogWrite(pin, 255))
    led_duty = 255;
  } else if (distance > _DIST_MIN && distance < 200.0) {
    // 100mm ~ 200mm 구간: 거리가 가까워질수록 밝아짐 (duty 감소: 255 -> 0)
    // 100mm일 때 255 (꺼짐), 200mm일 때 0 (최대 밝음)
    led_duty = map(distance, _DIST_MIN, 200, 255, 0);
  } else { // distance >= 200.0 && distance < _DIST_MAX
    // 200mm ~ 300mm 구간: 거리가 멀어질수록 밝아짐 (duty 증가: 0 -> 255)
    // 200mm일 때 0 (최대 밝음), 300mm일 때 255 (꺼짐)
    led_duty = map(distance, 200, _DIST_MAX, 0, 255);
  }

  // 계산된 duty 값으로 LED 밝기 제어
  // analogWrite(pin, 0): 가장 밝음, analogWrite(pin, 255): 꺼짐
  analogWrite(PIN_LED, led_duty); 

  // 측정된 거리와 LED duty cycle 값을 시리얼 포트로 출력
  Serial.print("Min:");       Serial.print(_DIST_MIN);
  Serial.print(",distance:"); Serial.print(distance);
  Serial.print(",Max:");       Serial.print(_DIST_MAX);
  Serial.print(",LED_duty:"); Serial.print(led_duty); // LED duty 값 추가 출력
  Serial.println("");
  
  // 마지막 샘플링 시간 업데이트
  last_sampling_time += INTERVAL;
}

// USS (초음파 센서)로부터 거리를 측정합니다. 반환 값은 밀리미터(mm) 단위입니다.
float USS_measure(int TRIG, int ECHO)
{
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(PULSE_DURATION);
  digitalWrite(TRIG, LOW);
  
  return pulseIn(ECHO, HIGH, TIMEOUT) * SCALE; // 단위: mm
}
