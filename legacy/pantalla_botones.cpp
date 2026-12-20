// Pantalla e-Paper 2.7" V2 + NodeMCU ESP8266
// Envia imagenes desde el movil o el PC por WiFi.
//
// Conexiones: VCC=3V3, GND=GND, DIN=D7, CLK=D5
//             CS=D1, DC=D6, RST=D0, BUSY=D2
// Botones (cables desde el conector de 40 pines de la HAT):
//   KEY1 (pin 29) -> D3    KEY2 (pin 31) -> D4
//   KEY3 (pin 33) -> SD3   KEY4 (pin 35) -> RX

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <GxEPD2_BW.h>
#include <Fonts/FreeMonoBold9pt7b.h>

// ===== CAMBIA ESTO =====
const char* WIFI_SSID = "TU_WIFI";
const char* WIFI_PASS = "TU_CLAVE";
// =======================

GxEPD2_BW<GxEPD2_270_GDEY027T91, GxEPD2_270_GDEY027T91::HEIGHT> display(
  GxEPD2_270_GDEY027T91(/*CS=*/5, /*DC=*/12, /*RST=*/16, /*BUSY=*/4));

ESP8266WebServer server(80);

#define IMG_W 264
#define IMG_H 176
uint8_t img[IMG_W * IMG_H / 8];   // 5808 bytes, 1 bit por pixel (1 = negro)

// ---------- Botones ----------
const uint8_t BTN_PINS[4] = {0, 2, 10, 3};   // D3, D4, SD3, RX
bool btnPrev[4] = {true, true, true, true};  // true = suelto
unsigned long btnTime[4] = {0, 0, 0, 0};
unsigned long eventNum = 0;   // sube con cada pulsacion
int lastKey = 0;              // ultimo boton pulsado (1-4)

// ---------- Pagina web ----------
const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Pantalla e-Paper</title>
<style>
 body{font-family:sans-serif;max-width:440px;margin:16px auto;padding:0 12px}
 canvas{width:100%;border:1px solid #888;image-rendering:pixelated;margin-top:8px}
 button{font-size:18px;padding:12px;width:100%;margin-top:10px}
 p,label{margin:8px 0;display:block}
</style></head><body>
<h2>Enviar imagen</h2>
<input type="file" id="f" accept="image/*">
<p>Modo:
 <select id="m">
  <option value="d">Tramado (fotos)</option>
  <option value="t">Umbral (logos y texto)</option>
 </select></p>
<p>Brillo / umbral: <input type="range" id="u" min="0" max="255" value="128"></p>
<label><input type="checkbox" id="inv"> Invertir colores</label>
<canvas id="c" width="264" height="176"></canvas>
<button id="b">Enviar a la pantalla</button>
<p id="s"></p>
<h2>Botones</h2>
<div id="k" style="font-size:28px;padding:16px;border-radius:8px;background:#eee;text-align:center">Esperando...</div>
<p id="log" style="font-size:14px;color:#555"></p>
<script>
const W=264,H=176;
const c=document.getElementById('c'),x=c.getContext('2d');
const f=document.getElementById('f'),m=document.getElementById('m'),
      u=document.getElementById('u'),inv=document.getElementById('inv'),
      b=document.getElementById('b'),s=document.getElementById('s');
let img=null,bits=null;

function render(){
  if(!img)return;
  x.fillStyle='#fff';x.fillRect(0,0,W,H);
  const k=Math.min(W/img.width,H/img.height),w=img.width*k,h=img.height*k;
  x.drawImage(img,(W-w)/2,(H-h)/2,w,h);
  const d=x.getImageData(0,0,W,H),p=d.data,g=new Float32Array(W*H);
  for(let i=0;i<W*H;i++)g[i]=0.299*p[i*4]+0.587*p[i*4+1]+0.114*p[i*4+2];
  const t=+u.value,dit=(m.value=='d'),iv=inv.checked;
  bits=new Uint8Array(W*H/8);
  for(let y=0;y<H;y++)for(let X=0;X<W;X++){
    const i=y*W+X,o=g[i],n=(o<t)?0:255,e=o-n;
    if(dit){
      if(X+1<W)g[i+1]+=e*7/16;
      if(y+1<H){
        if(X>0)g[i+W-1]+=e*3/16;
        g[i+W]+=e*5/16;
        if(X+1<W)g[i+W+1]+=e/16;
      }
    }
    let blk=(n==0); if(iv)blk=!blk;
    if(blk)bits[i>>3]|=(0x80>>(X&7));
    const v=blk?0:255;
    p[i*4]=p[i*4+1]=p[i*4+2]=v;p[i*4+3]=255;
  }
  x.putImageData(d,0,0);
}

f.onchange=e=>{
  const fl=e.target.files[0]; if(!fl)return;
  const im=new Image();
  im.onload=()=>{img=im;render();};
  im.src=URL.createObjectURL(fl);
};
m.onchange=render; u.oninput=render; inv.onchange=render;

// ---- Botones: pregunta a la placa cada 400 ms ----
const kEl=document.getElementById('k'),logEl=document.getElementById('log');
let last=null,actx=null;
function beep(){
  try{
    actx=actx||new (window.AudioContext||window.webkitAudioContext)();
    const o=actx.createOscillator(),g=actx.createGain();
    o.frequency.value=880;g.gain.value=0.2;o.connect(g);g.connect(actx.destination);
    o.start();o.stop(actx.currentTime+0.15);
  }catch(e){}
}
function onKey(n){
  kEl.textContent='Boton '+n+' pulsado';
  kEl.style.background='#ffd54f';
  setTimeout(()=>kEl.style.background='#eee',600);
  if(navigator.vibrate)navigator.vibrate(150);
  beep();
  logEl.textContent=new Date().toLocaleTimeString()+' - Boton '+n+'\n'+logEl.textContent;
  logEl.style.whiteSpace='pre-line';
}
setInterval(async()=>{
  try{
    const r=await fetch('/btn');const j=await r.json();
    if(last===null){last=j.n;return;}
    if(j.n!=last){last=j.n;onKey(j.k);}
  }catch(e){}
},400);
document.body.addEventListener('click',()=>{try{actx=actx||new (window.AudioContext||window.webkitAudioContext)();}catch(e){}},{once:true});

b.onclick=async()=>{
  if(!bits){s.textContent='Primero elige una imagen';return;}
  let hx='';for(const v of bits)hx+=v.toString(16).padStart(2,'0');
  s.textContent='Enviando...';b.disabled=true;
  try{
    const r=await fetch('/img',{method:'POST',headers:{'Content-Type':'text/plain'},body:hx});
    s.textContent=await r.text();
  }catch(err){s.textContent='Error: '+err;}
  b.disabled=false;
};
</script></body></html>
)rawliteral";

// ---------- Pantalla ----------
void showText(const String& l1, const String& l2, const String& l3) {
  display.setFullWindow();
  display.setFont(&FreeMonoBold9pt7b);
  display.setTextColor(GxEPD_BLACK);
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setCursor(8, 50);  display.print(l1);
    display.setCursor(8, 90);  display.print(l2);
    display.setCursor(8, 130); display.print(l3);
  } while (display.nextPage());
  display.hibernate();
}

void showImage() {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.drawBitmap(0, 0, img, IMG_W, IMG_H, GxEPD_BLACK);
  } while (display.nextPage());
  display.hibernate();
}

// ---------- Servidor web ----------
int hexVal(char ch) {
  if (ch >= '0' && ch <= '9') return ch - '0';
  if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
  if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
  return 0;
}

void handleRoot() {
  server.send_P(200, "text/html", PAGE);
}

void handleImg() {
  if (!server.hasArg("plain")) {
    server.send(400, "text/plain", "Sin datos");
    return;
  }
  const String& data = server.arg("plain");
  if (data.length() != sizeof(img) * 2) {
    server.send(400, "text/plain", "Tamano incorrecto: " + String(data.length()));
    return;
  }
  for (size_t i = 0; i < sizeof(img); i++) {
    img[i] = (hexVal(data[2 * i]) << 4) | hexVal(data[2 * i + 1]);
  }
  server.send(200, "text/plain", "Recibida. La pantalla se esta actualizando...");
  Serial.println("Imagen recibida, dibujando");
  showImage();
  Serial.println("Dibujado OK");
}

void handleBtn() {
  server.send(200, "application/json",
              "{\"n\":" + String(eventNum) + ",\"k\":" + String(lastKey) + "}");
}

void checkButtons() {
  for (int i = 0; i < 4; i++) {
    bool now = digitalRead(BTN_PINS[i]);          // LOW = pulsado
    if (now != btnPrev[i] && millis() - btnTime[i] > 50) {  // antirrebote
      btnTime[i] = millis();
      btnPrev[i] = now;
      if (now == LOW) {
        lastKey = i + 1;
        eventNum++;
        Serial.println("Boton " + String(lastKey));
      }
    }
  }
}

// ---------- Setup / loop ----------
void setup() {
  // RX se usa como boton, asi que el puerto serie solo envia
  Serial.begin(115200, SERIAL_8N1, SERIAL_TX_ONLY);
  delay(300);
  for (int i = 0; i < 4; i++) pinMode(BTN_PINS[i], INPUT_PULLUP);
  Serial.println();
  Serial.println("Arrancando...");

  display.init(115200);
  display.setRotation(1);   // horizontal: 264 x 176

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Conectando a WiFi");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No se pudo conectar al WiFi");
    showText("Sin WiFi", "Revisa nombre", "y clave");
    return;
  }

  String ip = WiFi.localIP().toString();
  Serial.println("IP: " + ip);

  if (MDNS.begin("pantalla")) {
    Serial.println("Tambien en http://pantalla.local");
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/img", HTTP_POST, handleImg);
  server.on("/btn", HTTP_GET, handleBtn);
  server.begin();

  showText("Abre en el navegador:", "http://" + ip, "pantalla.local");
}

void loop() {
  checkButtons();
  server.handleClient();
  MDNS.update();
}
