#include <WiFi.h>
#include <WebServer.h>

const char *ssid = "Gas_Leakage_System"; 
const char *password = "12345678";           

WebServer server(80);

const int mqSensorPin = 34; 
const int buzzerPin = 25;   
const int relayPin = 26;    

int gasValue = 0;
String riskLevel = "Safe";
bool manualMute = false;

String getHTML() {
  String html = "<html><head><meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<style>body{font-family:sans-serif; text-align:center; background:#f0f8ff; padding:15px;}";
  html += ".card{background:white; padding:20px; border-radius:15px; box-shadow:0 4px 10px rgba(0,0,0,0.1); max-width:400px; margin:auto;}";
  html += ".val{font-size:45px; font-weight:bold; color:#3498db;} .risk{font-size:22px; font-weight:bold;}";
  html += ".btn{padding:15px; background:#e74c3c; color:white; border:none; border-radius:8px; cursor:pointer; font-weight:bold; width:100%;}";
  html += ".info-card{background:#fff; margin-top:20px; padding:15px; border-radius:15px; text-align:left; box-shadow:0 4px 10px rgba(0,0,0,0.05);}";
  html += ".highlight{color:red; font-weight:bold; font-size:1.2em; border-left: 4px solid red; padding-left: 10px; list-style:none;}</style>";
  
  html += "<script>setInterval(function(){ fetch('/data').then(r=>r.json()).then(d=>{";
  html += "document.getElementById('v').innerText=d.v; document.getElementById('r').innerText=d.r;";
  html += "document.getElementById('f').innerText=d.f; document.getElementById('b').innerText=d.b;";
  html += "var rE=document.getElementById('r'); if(d.r=='HIGH'){rE.style.color='red';}else if(d.r=='MEDIUM'){rE.style.color='orange';}else{rE.style.color='green';}";
  
  // স্মার্ট লিস্ট এবং হাইলাইট লজিক
  html += "var list = document.getElementById('gList'); var items = Array.from(list.getElementsByTagName('li'));";
  html += "if(d.v > 500){ items.forEach(i => { if(i.getAttribute('data-main') == 'true'){ i.classList.add('highlight'); list.prepend(i); } else { i.classList.remove('highlight'); } }); }";
  html += "else { items.forEach(i => i.classList.remove('highlight')); }";
  html += "}).catch(e=>console.log(e)); }, 300);</script></head><body>";
  
  html += "<div class='card'><h2>Automatic Gas Leakage System</h2>";
  html += "<p>Gas Value: <span id='v' class='val'>0</span></p>";
  html += "<p>Risk: <span id='r' class='risk'>Safe</span></p><hr>";
  html += "<p>Fan: <b id='f'>OFF</b> | Buzzer: <b id='b'>OFF</b></p><br>";
  html += "<button class='btn' onclick=\"location.href='/mute'\">Mute Buzzer Now</button></div>";
  
  html += "<div class='card info-card'><h3>MQ-2 Detectable Gases:</h3><ul id='gList'>";
  html += "<li class='g-item' data-main='true'>LPG (Butane/Propane)</li>";
  html += "<li class='g-item' data-main='true'>Methane (Natural Gas)</li>";
  html += "<li class='g-item' data-main='true'>Smoke / Carbon Monoxide</li>";
  html += "<li class='g-item' data-main='false'>Alcohol / Ethanol</li>";
  html += "<li class='g-item' data-main='false'>Hydrogen</li>";
  html += "</ul><p><small>*Detected gas will move to top and highlight.</small></p></div></body></html>";
  return html;
}

void setup() {
  pinMode(buzzerPin, OUTPUT); pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, HIGH); digitalWrite(buzzerPin, LOW);
  WiFi.softAP(ssid, password);
  server.on("/", [](){ server.send(200, "text/html", getHTML()); });
  server.on("/data", [](){
    String fanS = (digitalRead(relayPin)==LOW)?"ON":"OFF";
    String buzS = (digitalRead(buzzerPin)==HIGH)?"ON":"OFF";
    String json = "{\"v\":\""+String(gasValue)+"\",\"r\":\""+riskLevel+"\",\"f\":\""+fanS+"\",\"b\":\""+buzS+"\"}";
    server.send(200, "application/json", json);
  });
  server.on("/mute", [](){ manualMute = true; digitalWrite(buzzerPin, LOW); server.sendHeader("Location", "/"); server.send(303); });
  server.begin();
}

void loop() {
  server.handleClient();
  gasValue = analogRead(mqSensorPin);

  if (gasValue > 1800) { riskLevel = "HIGH"; digitalWrite(relayPin, LOW); if(!manualMute) digitalWrite(buzzerPin, HIGH); else digitalWrite(buzzerPin, LOW); } 
  else if (gasValue > 1200) { riskLevel = "MEDIUM"; digitalWrite(relayPin, LOW); if(!manualMute) digitalWrite(buzzerPin, HIGH); else digitalWrite(buzzerPin, LOW); } 
  else if (gasValue > 700) { riskLevel = "LOW"; digitalWrite(relayPin, HIGH); digitalWrite(buzzerPin, LOW); manualMute = false; } 
  else { riskLevel = "Safe"; digitalWrite(relayPin, HIGH); digitalWrite(buzzerPin, LOW); manualMute = false; }
  delay(50);
}