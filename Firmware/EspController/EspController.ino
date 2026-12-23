#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <driver/mcpwm.h>
#include <driver/gpio.h>
#include <soc/gpio_sig_map.h>
#include "page.h"
extern "C" {
#include "src/generated/ain_controller.h"
}
static_assert(configTICK_RATE_HZ == 1000, "Expected 1 ms FreeRTOS tick");
struct Result { double a,b,c; uint32_t step; };
Result latest = {};
SemaphoreHandle_t pwmGuard;
#include <soc/io_mux_reg.h>
#include <soc/gpio_struct.h>

// Bench only. LEDC channels 0 and 1 share a timer. Read back both pads
// through the input matrix without replacing their LEDC output routes.
WebServer web(80);
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
volatile bool sampling=false;
volatile unsigned n[2];
volatile uint32_t ticks[2][320];
volatile uint8_t highs[2][320];
volatile int modPct=60, hz=50;
int carrier=500, duty=128;
String pass;
bool IRAM_ATTR edge(mcpwm_unit_t, mcpwm_capture_channel_id_t id,const cap_event_data_t *e,void*) {
  int i=(id==MCPWM_SELECT_CAP0)?0:1;
  portENTER_CRITICAL_ISR(&lock);
  if(sampling && n[i]<320){
    unsigned k=n[i]++;
    ticks[i][k]=e->cap_value;
    highs[i][k]=e->cap_edge==MCPWM_POS_EDGE;
  }
  portEXIT_CRITICAL_ISR(&lock);
  return false;
}
void modulate(void*){
  TickType_t wake=xTaskGetTickCount();
  uint32_t step=0;
  for(;;){
    // Only this task owns the generated state and the model I/O.
    portENTER_CRITICAL(&lock);
    int f=hz, m=modPct;
    portEXIT_CRITICAL(&lock);
    ain_controller_U.fHz=f;
    ain_controller_U.m=m*0.01;
    ain_controller_step();
    Result next={ain_controller_Y.dA,ain_controller_Y.dB,ain_controller_Y.dC,++step};
    xSemaphoreTake(pwmGuard,portMAX_DELAY);
    ledcWrite(1,lround(255.0*constrain(next.a,0.0,1.0)));
    xSemaphoreGive(pwmGuard);
    portENTER_CRITICAL(&lock);
    latest=next;
    portEXIT_CRITICAL(&lock);

    vTaskDelayUntil(&wake,pdMS_TO_TICKS(1));
  }
}
bool polling=false;
void readPads(){
  // Leave interrupts enabled. Sampling gaps can occur during Wi-Fi and RTOS work.
  n[0]=n[1]=0;
  uint32_t start=micros(),last=(GPIO.in>>25)&3;
  while(uint32_t(micros()-start)<25000){
    uint32_t now=(GPIO.in>>25)&3;
    if(now==last)continue;
    uint32_t t=micros();
    for(int i=0;i<2;i++)if(((last^now)&(1u<<i))&&n[i]<320){
      unsigned j=n[i]++;
      ticks[i][j]=t;highs[i][j]=(now>>i)&1;
    }
    last=now;
  }
}
void snapshot(){
  portENTER_CRITICAL(&lock);
  n[0]=n[1]=0; sampling=true;
  portEXIT_CRITICAL(&lock);
  delay(25);
  portENTER_CRITICAL(&lock);
  sampling=false;
  portEXIT_CRITICAL(&lock);
  polling=n[0]<2 || n[1]<2;
  if(polling)readPads();
}
void frame(){
  snapshot();
  String s; s.reserve(14000);
  s="["+String(carrier)+","+duty+","+modPct+","+hz+","+String(polling?1:getApbFrequency()/1000000);
  portENTER_CRITICAL(&lock);
  Result y=latest;
  portEXIT_CRITICAL(&lock);
  s+=",["+String(y.step)+","+String(y.a,5)+","+String(y.b,5)+","+String(y.c,5)+"]";
  uint32_t ref=n[0]?ticks[0][0]:ticks[1][0];
  for(int i=0;i<2;i++){
    s+=",[";
    for(unsigned j=0;j<n[i];j++){
      if(j)s+=",";
      s+=String((int32_t)(ticks[i][j]-ref)); s+=","; s+=String(int(highs[i][j]));
    }
    s+="]";
  }
  s+="]";
  web.sendHeader("Cache-Control","no-store");
  web.send(200,"application/json",s);
}
void change(){
  int f=web.arg("f").toInt(),m=web.arg("m").toInt(),d=web.arg("d").toInt(),c=web.arg("c").toInt();
  if(web.header("X-Probe")!="1" || f<1||f>50||m<0||m>90||d<13||d>242||(c!=500&&c!=5000)){
    web.send(400,"text/plain","Invalid");return;
  }
  xSemaphoreTake(pwmGuard,portMAX_DELAY);
  if(c!=carrier){ledcSetup(0,c,8);carrier=c;}
  duty=d;ledcWrite(0,duty);
  portENTER_CRITICAL(&lock);
  hz=f;modPct=m;
  portEXIT_CRITICAL(&lock);
  xSemaphoreGive(pwmGuard);
  web.send(200,"text/plain","OK");
}
void report(){
  snapshot();
  Serial.println(polling?"GPIO polling":"MCPWM capture");Serial.printf("AP %s, key %s, http://%s/\n",WiFi.softAPSSID().c_str(),pass.c_str(),WiFi.softAPIP().toString().c_str());
  for(int i=0;i<2;i++){
    Serial.printf("GPIO%d edges=%u ",25+i,n[i]);
    for(unsigned j=0;j<min(6u,(unsigned)n[i]);j++) Serial.printf("%u:%d ",(unsigned)(ticks[i][j]-ticks[i][0]),highs[i][j]);
    Serial.println();
  }
}
void setup(){
  Serial.begin(115200);
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  Preferences prefs;
  prefs.begin("mpsuprobe",false);
  pass=prefs.getString("ap","");
  if(pass.length()!=16){
    char key[17];snprintf(key,sizeof key,"%08x%08x",esp_random(),esp_random());
    pass=key;prefs.putString("ap",pass);
  }
  prefs.end();
  if(!WiFi.softAP("MPSU-Scope",pass.c_str(),1,false,2)){Serial.println("AP error");return;}
  for(int i=0;i<2;i++){
    ledcSetup(i,carrier,8); ledcAttachPin(25+i,i);ledcWrite(i,128);
    PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[25+i]);
    gpio_matrix_in(25+i,i?PWM0_CAP1_IN_IDX:PWM0_CAP0_IN_IDX,false);
    mcpwm_capture_config_t cfg={};
    cfg.cap_edge=(mcpwm_capture_on_edge_t)(MCPWM_POS_EDGE|MCPWM_NEG_EDGE);
    cfg.cap_prescale=1;cfg.capture_cb=edge;
    ESP_ERROR_CHECK(mcpwm_capture_enable_channel(MCPWM_UNIT_0,i?MCPWM_SELECT_CAP1:MCPWM_SELECT_CAP0,&cfg));
  }
  pwmGuard=xSemaphoreCreateMutex();
  ain_controller_initialize();
  if(!pwmGuard || xTaskCreatePinnedToCore(modulate,"mod",6144,nullptr,3,nullptr,1)!=pdPASS){
    Serial.println("Controller task failed");return;
  }
  const char *headers[]={"X-Probe"};web.collectHeaders(headers,1);
  web.on("/",HTTP_GET,[](){web.send_P(200,"text/html; charset=utf-8",PAGE);});
  web.on("/frame",HTTP_GET,frame);
  web.on("/set",HTTP_POST,change);
  web.begin();delay(100);report();
}
void loop(){
  web.handleClient();
  if(Serial.available() && Serial.read()=='?')report();
  delay(1);
}
