/*************************************************
 * Smart Home V5
 * Board : ESP8266 NodeMCU
 * Author : Arian 
 *************************************************/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <PubSubClient.h>
#include <EEPROM.h>

const char* ssid = "WI-FI NAME";
const char* password = "WI-FI PASS";

const char* mqttServer = "mqttserver name";
const int mqttPort = mqtt port;

ESP8266WebServer server(80);

WiFiClient espClient;
PubSubClient mqtt(espClient);

const String USERNAME = "username";
const String PASSWORD = "password";


unsigned long sessionTime = 0;

unsigned long lastActivity = 0;
const unsigned long SESSION_TIMEOUT = 300000; 

String activeSession = "";
unsigned long sessionExpire = 0;

bool loginState = false;
String sessionID = "";

const byte NUM_RELAYS = 5;

const byte relayPins[NUM_RELAYS] =
{
  D1,
  D2,
  D5,
  D6,
  D7
};

const char* relayNames[NUM_RELAYS] =
{
  "چراغ پذیرایی ۱",
  "چراغ پذیرایی ۲",
  "چراغ پذیرایی ۳",
  "چراغ پذیرایی ۴",
  "چراغ اتاق خواب"
};

const char* setTopics[NUM_RELAYS] =
{
  "home/light1/set",
  "home/light2/set",
  "home/light3/set",
  "home/light4/set",
  "home/light5/set"
};

const char* stateTopics[NUM_RELAYS] =
{
  "home/light1/state",
  "home/light2/state",
  "home/light3/state",
  "home/light4/state",
  "home/light5/state"
};

const char* STATUS_TOPIC = "home/status";

bool relayState[NUM_RELAYS];

void showLoginPage()
{
  String page="";

  page += "<!DOCTYPE html>";
  page += "<html><head>";
  page += "<meta charset='UTF-8'>";
  page += "<meta name='viewport' content='width=device-width,initial-scale=1'>";

  page += "<style>";
  page += "body{background:#ECEFF1;font-family:Tahoma;display:flex;justify-content:center;align-items:center;height:100vh;margin:0;}";
  page += ".box{background:white;padding:30px;width:320px;border-radius:15px;box-shadow:0 3px 12px rgba(0,0,0,.25);text-align:center;}";
  page += "input{width:90%;padding:12px;margin:10px;font-size:18px;}";
  page += "button{width:95%;padding:12px;background:#1565C0;color:white;border:none;border-radius:8px;font-size:18px;cursor:pointer;}";
  page += ".card:hover{";
page += "transform:translateY(-5px);";
page += "box-shadow:0 18px 40px rgba(0,0,0,.25);";
page += "}";
  
page += "@media(max-width:600px){";

page += ".header{";
page += "font-size:24px;";
page += "padding:18px;";
page += "}";

page += ".card{";
page += "width:95%;";
page += "padding:18px;";
page += "}";

page += ".title{";
page += "font-size:21px;";
page += "}";

page += ".status{";
page += "font-size:18px;";
page += "}";

page += "button{";
page += "width:45%;";
page += "font-size:17px;";
page += "}";

page += ".info{";
page += "font-size:20px;";
page += "}";

page += "}";

  page += "</style>";

  page += "</head><body>";

  page += "<div class='box'>";

  page += "<h2>🏠 Smart Home</h2>";

  page += "<form action='/login' method='POST'>";

  page += "<input name='user' placeholder='Username'>";
  
  page += "<div style='position:relative;width:90%;margin:10px auto;'>";

page += "<input id='password' type='password' name='pass' placeholder='Password' ";
page += "style='width:100%;padding:12px 45px 12px 12px;font-size:18px;box-sizing:border-box;'>";

page += "<span onclick='togglePassword()' ";
page += "style='position:absolute;right:15px;top:50%;transform:translateY(-50%);";
page += "cursor:pointer;font-size:22px;'>👁</span>";

page += "</div>";

  page += "<button type='submit'>Login</button>";

  page += "</form>";

  page += "</div>";

  page += "<script>";

page += "function togglePassword(){";

page += "var x=document.getElementById('password');";

page += "if(x.type==='password'){";
page += "x.type='text';";
page += "}else{";
page += "x.type='password';";
page += "}";

page += "}";

page += "</script>";

  page += "</body></html>";

  server.send(200,"text/html",page);
}

void handleLogin()
{
  String user = server.arg("user");
  String pass = server.arg("pass");

  if(user == "admin" && pass == "123456")
  {
    // ساخت Session جدید
    sessionID = createSession();
    activeSession = sessionID;

    // زمان انقضای Session
    sessionExpire = millis() + SESSION_TIMEOUT;

    sessionTime = millis();
    lastActivity = millis();

    loginState = true;

    // ارسال Cookie به مرورگر
    server.sendHeader(
      "Set-Cookie",
      "SESSION=" + sessionID + "; Path=/; HttpOnly"
    );

    // انتقال به صفحه اصلی
    server.sendHeader("Location", "/");
    server.send(302, "text/plain", "");
  }
  else
  {
    loginState = false;

    server.send(
      401,
      "text/html; charset=UTF-8",
      "<h2>نام کاربری یا رمز عبور اشتباه است</h2>"
      "<a href='/'>بازگشت</a>"
    );
  }
}
void handleLogout()
{

loginState = false;

sessionID = "";

lastActivity = 0;


server.sendHeader(
"Set-Cookie",
"SESSION=deleted; Max-Age=0"
);


server.send(200,
"text/html",
"Logged Out");

}


void checkSessionTimeout()
{

if(loginState)
{

 if(millis() - lastActivity > SESSION_TIMEOUT)
 {

   loginState = false;

   sessionID = "";

   Serial.println("Auto Logout");

 }

}

}

void saveRelay(byte id)
{
  EEPROM.write(id, relayState[id]);
  EEPROM.commit();
}

void setRelay(byte id, bool state)
{
  if(id >= NUM_RELAYS)
    return;

  relayState[id] = state;

  digitalWrite(relayPins[id], state ? LOW : HIGH);

  saveRelay(id);

  if (mqtt.connected())
{
    mqtt.publish(
        stateTopics[id],
        relayState[id] ? "ON" : "OFF",
        true
    );
}
}

void initializeRelays()
{
  EEPROM.begin(512);

  for(byte i=0;i<NUM_RELAYS;i++)
  {
    pinMode(relayPins[i],OUTPUT);

    relayState[i]=EEPROM.read(i);

    digitalWrite(
      relayPins[i],
      relayState[i] ? LOW : HIGH
    );
  }
}

String createSession()
{
    String s = "";

    for(byte i=0;i<16;i++)
    {
        s += String(random(0,16),HEX);
    }

    return s;
}

bool checkSession()
{
  if(!server.hasHeader("Cookie"))
  {
    return false;
  }

  String cookie = server.header("Cookie");

  String sessionCookie = "SESSION=" + activeSession;

  if(cookie.indexOf(sessionCookie) >= 0)
  {
    if((long)(sessionExpire - millis()) > 0)
    {
      return true;
    }
  }

  return false;
}
void handleRoot()
{
  lastActivity = millis();
  if(!checkSession())
{
 showLoginPage();
 return;
}

  int onCount = 0;

  for(byte i=0;i<NUM_RELAYS;i++)
  {
    if(relayState[i]) onCount++;
  }

  String page="";

  page += "<!DOCTYPE html>";
  page += "<html>";
  page += "<head>";

  page += "<meta charset='UTF-8'>";
  page += "<meta name='viewport' content='width=device-width,initial-scale=1'>";

  page += "<title>Smart Home V4</title>";

  page += "<style>";

  page += "body{";
page += "margin:0;";
page += "font-family:Tahoma;";
page += "background:linear-gradient(135deg,#0F172A,#1E3A8A);";
page += "min-height:100vh;";
page += "}";

  page += ".header{";
page += "background:#2563EB;";
page += "color:white;";
page += "padding:22px;";
page += "text-align:center;";
page += "font-size:32px;";
page += "font-weight:bold;";
page += "box-shadow:0 4px 15px rgba(0,0,0,.3);";
page += "}";

  page += ".card{";
page += "background:white;";
page += "width:90%;";
page += "max-width:520px;";
page += "margin:22px auto;";
page += "padding:25px;";
page += "border-radius:18px;";
page += "box-shadow:0 10px 30px rgba(0,0,0,.18);";
page += "transition:.3s;";
page += "}";

  page += ".info{font-size:24px;margin:15px;}";

  page += ".logout{display:inline-block;margin-top:20px;padding:12px 25px;background:#F44336;color:white;text-decoration:none;border-radius:10px;font-size:18px;}";

  page += ".title{";
page += "font-size:24px;";
page += "margin-bottom:15px;";
page += "}";

page += ".status{";
page += "font-size:20px;";
page += "margin-bottom:15px;";
page += "font-weight:bold;";
page += "}";


page += "button{";
page += "width:110px;";
page += "height:45px;";
page += "border:none;";
page += "border-radius:10px;";
page += "font-size:18px;";
page += "margin:6px;";
page += "cursor:pointer;";
page += "transition:.25s;";
page += "}";

page += "button:hover{";
page += "transform:scale(1.08);";
page += "}";

page += "button:active{";
page += "transform:scale(.95);";
page += "}";

page += ".on{";
page += "background:#4CAF50;";
page += "color:white;";
page += "}";

page += ".off{";
page += "background:#F44336;";
page += "color:white;";
page += "}";

  page += "</style>";

  page += "</head>";

  page += "<body>";

  page += "<div class='header'>";
  page += "🏠 Smart Home V4";
  page += "</div>";

  page += "<div class='card'>";

  page += "<h2>به خانه هوشمند خوش آمدید</h2>";

  page += "<div class='info' id='onCount'>";
page += "🟢 روشن : ";
page += String(onCount);
page += "</div>";

 page += "<div class='info' id='offCount'>";
page += "🔴 خاموش : ";
page += String(NUM_RELAYS-onCount);
page += "</div>";

  page += "<a class='logout' href='/logout'>🚪 خروج</a>";

  page += "</div>";

  for(byte i=0;i<NUM_RELAYS;i++)
{
  page += "<div class='card'>";

  page += "<div class='title'>💡 ";
  page += relayNames[i];
  page += "</div>";

  page += "<div class='status' id='status";
  page += i;
  page += "'>";

  if(relayState[i])
    page += "🟢 روشن";
  else
    page += "🔴 خاموش";

  page += "</div>";

  page += "<button class='on' onclick='controlRelay(";
  page += i;
  page += ",1)'>ON</button>";

  page += "<button class='off' onclick='controlRelay(";
  page += i;
  page += ",0)'>OFF</button>";

  page += "</div>";
}
  
  page += "<script>";

page += "function controlRelay(id,state){";
page += "fetch('/control?id='+id+'&state='+state)";
page += ".then(response=>response.json())";
page += ".then(data=>{";
page += "document.getElementById('status'+id).innerHTML=(data.state==1)?'🟢 روشن':'🔴 خاموش';";
page += "document.getElementById('onCount').innerHTML='🟢 روشن : '+data.onCount;";
page += "document.getElementById('offCount').innerHTML='🔴 خاموش : '+data.offCount;";
page += "});";
page += "}";

page += "function updateStatus(){";

page += "fetch('/status')";

page += ".then(response=>response.json())";

page += ".then(data=>{";

page += "for(let i=0;i<data.states.length;i++){";

page += "document.getElementById('status'+i).innerHTML=";
page += "(data.states[i])?'🟢 روشن':'🔴 خاموش';";

page += "}";

page += "document.getElementById('onCount').innerHTML='🟢 روشن : '+data.onCount;";

page += "document.getElementById('offCount').innerHTML='🔴 خاموش : '+data.offCount;";

page += "});";

page += "}";


page += "setInterval(updateStatus,1000);";
page += "updateStatus();";

page += "</script>";

  page += "</body>";

  page += "</html>";

  server.send(200,"text/html",page);
}

void handleRelay()
{
  lastActivity = millis();

  if(!checkSession())
{
    server.send(403, "text/plain", "Access Denied");
    return;
}
  if(!server.hasArg("id") || !server.hasArg("state"))
  {
    server.send(400,"text/plain","Bad Request");
    return;
  }

  byte id = server.arg("id").toInt();
  bool state = server.arg("state").toInt();

  setRelay(id,state);

  int onCount=0;

for(byte i=0;i<NUM_RELAYS;i++)
{
    if(relayState[i])
        onCount++;
}

String json="{";

json+="\"id\":";
json+=id;

json+=",\"state\":";
json+=(relayState[id]?1:0);

json+=",\"onCount\":";
json+=onCount;

json+=",\"offCount\":";
json+=(NUM_RELAYS-onCount);

json+="}";

server.send(200,"application/json",json);
}

void handleStatus()
{
    if(!checkSession())
    {
        server.send(403, "text/plain", "Access Denied");
        return;
    }

    int onCount = 0;

    String json = "{";

    json += "\"states\":[";

    for (byte i = 0; i < NUM_RELAYS; i++)
    {
        json += relayState[i] ? "1" : "0";

        if (relayState[i])
            onCount++;

        if (i < NUM_RELAYS - 1)
            json += ",";
    }

    json += "]";

    json += ",\"onCount\":";
    json += onCount;

    json += ",\"offCount\":";
    json += (NUM_RELAYS - onCount);

    json += "}";

    server.send(200, "application/json", json);
}

void mqttCallback(char* topic, byte* payload, unsigned int length)
{
  String message = "";

  for (unsigned int i = 0; i < length; i++)
  {
    message += (char)payload[i];
  }

  Serial.print("Topic : ");
  Serial.println(topic);

  Serial.print("Message : ");
  Serial.println(message);

  for (byte i = 0; i < NUM_RELAYS; i++)
  {
    if (String(topic) == setTopics[i])
    {
      if (message == "ON")
      {
        setRelay(i, true);

        mqtt.publish(stateTopics[i], "ON", true);
      }
      else if (message == "OFF")
      {
        setRelay(i, false);

        mqtt.publish(stateTopics[i], "OFF", true);
      }

      break;
    }
  }
}

void reconnectMQTT()
{

  String clientId = "ArianSmartHome-";
  clientId += String(ESP.getChipId(), HEX);
  while (!mqtt.connected())
  {
    Serial.print("Connecting to MQTT... ");

    if (mqtt.connect(
      clientId.c_str(),
      NULL,
      NULL,
      STATUS_TOPIC,
      1,
      true,
      "offline"))
    {
      Serial.println("Connected");

      mqtt.publish(STATUS_TOPIC, "online", true);


      for (byte i = 0; i < NUM_RELAYS; i++)
      {
        mqtt.subscribe(setTopics[i]);
      }
    }
    else
    {
      Serial.print("Failed, rc=");
      Serial.print(mqtt.state());
      Serial.println(" retry in 5 sec");

      delay(5000);
    }
  }

  for (byte i = 0; i < NUM_RELAYS; i++)
{
    mqtt.publish(
        stateTopics[i],
        relayState[i] ? "ON" : "OFF",
        true
    );
}
}

void setup() {
  Serial.begin(115200);

  randomSeed(micros());

  WiFi.mode(WIFI_STA);

  initializeRelays();

  WiFi.begin(ssid,password);

  while(WiFi.status()!=WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("IP : ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);

  server.on("/login", handleLogin);

  server.on("/control", handleRelay);

  server.on("/status", handleStatus);

  server.on("/logout", handleLogout);

  const char* headerKeys[] = {"Cookie"};
const size_t headerKeysCount = 1;

server.collectHeaders(headerKeys, headerKeysCount);

  mqtt.setServer(mqttServer, mqttPort);

  mqtt.setCallback(mqttCallback);

  server.begin();

  Serial.println("Web Server Started");

}

void loop() {

  server.handleClient();

  if (WiFi.status() != WL_CONNECTED)
    {
        WiFi.reconnect();
        delay(1000);
        return;
    }

  if (!mqtt.connected())
{
  reconnectMQTT();
}

mqtt.loop();

  checkSessionTimeout();

}