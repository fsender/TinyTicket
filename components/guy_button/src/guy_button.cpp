#include "guy_button.hpp"

// initalize static counter

guy_button::guy_button() {  
  //pin = UNDEFINED_PIN;
  //id = _nextID++;
}

void guy_button::begin(uint8_t _pin, std_U8_function_U8 f, bool activeLow/*=true*/) {
  //pin = attachTo;
  //id = _nextID++;
  _pressedState = activeLow ? LOW : HIGH;
  //  state = activeLow ? HIGH : LOW;
  prev_state = state ;
  get_state_cb = f;
  pin = _pin;
  state = get_state_cb(pin, activeLow);
  min_debounce    =XIUNJDOIC_DEFAULT_MIN_DEBOUNCE_MS;   //去抖时间
  long_press_ms   =XIUNJDOIC_LONG_PRESS_MS;  //长按持续时间
  double_press_ms =XIUNJDOIC_DOUBLE_PRESS_MS;  //双击识别间隔最大时间
  long_repeat_ms  =XIUNJDOIC_LONG_REPEAT_MS;  //长按连按间隔时间
  scanDT          =1;    // =1识别双击或三击, =0则不识别双击或三击等需要延时返回的情况
  lk=0;
}
bool guy_button::isPressedRaw() {
  int mi=millis();
  while(lk) if(millis()-mi>GUYBTN_READ_TIMEOUT) return 0; //等待数据读完
  lk=3;
  bool willreturn = (get_state_cb(pin, !_pressedState) == _pressedState);
  lk=0;
  return willreturn;
}
buttonStatus guy_button::read() { //注意ticker不能在此触发
  int mi=millis();
  while(lk) if(millis()-mi>GUYBTN_READ_TIMEOUT) return bs_empty; //等待数据读完
  lk=2;
  unsigned long n = millis();
  if(state == _pressedState && n - down_ms>= long_press_ms && long_clicked < n){
    long_clicked = trig_mode?(n+long_repeat_ms):0xfffffffful;
    lk=0;
    return (click_count>=3)?bs_xxlong:\
            ((click_count==2)?bs_xlong:bs_long);
  }
  buttonStatus res = last_click_type;
  last_click_type = bs_empty;
  was_pressed = false;
  lk=0;
  return (res>=bs_long)?bs_empty:res;
}

void guy_button::loop() {
  if(get_state_cb==NULL || lk==255) return;
  int mi=millis();
  while(lk) if(millis()-mi>GUYBTN_LOOP_TIMEOUT) return; //等待数据读完
  lk=1;
  unsigned long now = millis();
  prev_state = state;
  state = get_state_cb(pin, !_pressedState);
  
  // is button pressed?
  if (state == _pressedState) {
    // is it pressed now?
    if (prev_state != _pressedState) {
      down_ms = now;
      pressed_triggered = false;
      click_ms = down_ms;
    // trigger pressed event (after debounce has passed)
    } else if (!pressed_triggered && (now - down_ms >= min_debounce)) {
      pressed_triggered = true;
      click_count++;
    }
  // is the button released?
  } else if (state != _pressedState) {
    // is it released right now?
    if (prev_state == _pressedState) {
      down_time_ms = now - down_ms;
      // is it beyond debounce time?
      if (down_time_ms >= min_debounce) {
        //last_click_type = bs_single_click;
        // trigger release        
        // trigger tap
        // was it a longclick? (preceeds single / double / triple clicks)
        if (down_time_ms >= long_press_ms)
          longclick_detected = true;
      }
    // is the button released and the time has passed for multiple clicks?
    } else if (now - click_ms > (scanDT?double_press_ms:min_debounce)) {
      // was there a longclick?
      if (longclick_detected) {
        // was it part of a combination?
        if (click_count) {
          last_click_type = (click_count>=3)?bs_xxlong:\
            ((click_count==2)?bs_xlong:bs_long);
          was_pressed = true;
        }
        longclick_detected = false;

      // determine the number of single clicks
      } else if (click_count > 0) {
        if(scanDT){
          switch (click_count) {
            case 1: last_click_type = bs_single; break;
            case 2: last_click_type = bs_double; break;
            case 3: last_click_type = bs_triple;
          }
        }
        else last_click_type = bs_single; //此时若click_count>1 视为抖动
        was_pressed = true;
      }
      // clean up
      click_count = 0;
      click_ms = 0;
    }
    long_clicked = 0; //长按结束
  }
  lk=0; //解锁
} /* END OF FILE. */
