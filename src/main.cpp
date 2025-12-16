#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>

#include "config.h" // Chỉnh sửa thông tin cơ bản

AsyncWebServer server(WEB_SERVER_PORT);

struct Session
{
    String token;
    String username;
    String role;
    unsigned long expiration;
};

Session currentSession;

// Door control state
unsigned long doorOpenTime = 0;
bool doorIsOpening = false;

//========= Khai báo trước ==========
String generateToken();
bool authenticateUser(String username, String password, String &role);
bool isAdmin(String token);
bool loadUsers(JsonDocument &doc);
bool saveUsers(JsonDocument &doc);
bool addUser(String username, String password, String role, String &errorMsg);
bool deleteUser(String username);
String getUsersListJson();
void initializeDefaultAdmin();

//======== USER MANAGEMENT ==========

String generateToken() {
    return String (random(100000, 999999)) + String(millis());
}

void initializeDefaultAdmin() {
    File file = LittleFS.open(USERS_FILE, "r");
    if(!file || file.size() == 0) {
        Serial.println("Creating default admin user...");
        
        JsonDocument doc;
        JsonArray users = doc["users"].to<JsonArray>();
        
        JsonObject admin = users.add<JsonObject>();
        admin["username"] = "admin";
        admin["password"] = "123";
        admin["role"] = "admin";
        
        saveUsers(doc);
        Serial.println("Default admin created");
    }
    if(file) file.close();
}

bool loadUsers(JsonDocument &doc) {
    File file = LittleFS.open(USERS_FILE, "r");
    if(!file) {
        Serial.println("Failed to open users file");
        return false;
    }
    
    DeserializationError error = deserializeJson(doc, file);
    file.close();
    
    if(error) {
        Serial.printf("JSON parse error: %s\n", error.c_str());
        return false;
    }
    
    return true;
}

bool saveUsers(JsonDocument &doc) {
    File file = LittleFS.open(USERS_FILE, "w");
    if(!file) {
        Serial.println("Failed to open users file for writing");
        return false;
    }
    
    serializeJson(doc, file);
    file.close();
    return true;
}

bool authenticateUser(String username, String password, String &role) {
    JsonDocument doc;
    if(!loadUsers(doc)) return false;
    
    JsonArray users = doc["users"];
    for(JsonObject user : users) {
        if(user["username"] == username && user["password"] == password) {
            role = user["role"].as<String>();
            return true;
        }
    }
    return false;
}

bool isAdmin(String token) {
    if(token != currentSession.token) return false;
    if(millis() > currentSession.expiration) return false;
    return currentSession.role == "admin";
}

bool addUser(String username, String password, String role, String &errorMsg) {
    JsonDocument doc;
    if(!loadUsers(doc)) {
        errorMsg = "Cannot load users file";
        return false;
    }
    
    JsonArray users = doc["users"];
    
    // Kiểm tra username đã tồn tại
    for(JsonObject user : users) {
        if(user["username"] == username) {
            errorMsg = "Username already exists";
            Serial.println("Username already exists");
            return false;
        }
    }
    
    // Kiểm tra số lượng user
    if(users.size() >= MAX_USERS) {
        errorMsg = "Maximum users reached";
        Serial.println("Max users reached");
        return false;
    }
    
    // Thêm user mới
    JsonObject newUser = users.add<JsonObject>();
    newUser["username"] = username;
    newUser["password"] = password;
    newUser["role"] = role;
    
    return saveUsers(doc);
}

bool deleteUser(String username) {
    JsonDocument doc;
    if(!loadUsers(doc)) return false;
    
    JsonArray users = doc["users"];
    
    // Không cho xóa nếu chỉ còn 1 admin
    int adminCount = 0;
    bool isTargetAdmin = false;
    
    for(JsonObject user : users) {
        if(user["role"] == "admin") {
            adminCount++;
            if(user["username"] == username) {
                isTargetAdmin = true;
            }
        }
    }
    
    if(isTargetAdmin && adminCount <= 1) {
        Serial.println("Cannot delete last admin");
        return false;
    }
    
    // Xóa user
    for(size_t i = 0; i < users.size(); i++) {
        if(users[i]["username"] == username) {
            users.remove(i);
            return saveUsers(doc);
        }
    }
    
    return false;
}

String getUsersListJson() {
    JsonDocument doc;
    if(!loadUsers(doc)) return "[]";
    
    JsonDocument response;
    JsonArray responseUsers = response["users"].to<JsonArray>();
    
    JsonArray users = doc["users"];
    for(JsonObject user : users) {
        JsonObject u = responseUsers.add<JsonObject>();
        u["username"] = user["username"];
        u["role"] = user["role"];
    }
    
    String output;
    serializeJson(response, output);
    return output;
}

//====== HARDWARE FUNCTION ========

void setupRelay() {
    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, RELAY_OFF);
}

void openDoor() {
    digitalWrite(RELAY_PIN, RELAY_ON);
    doorOpenTime = millis();
    doorIsOpening = true;
}

void updateDoor() {
    if(doorIsOpening && (millis() - doorOpenTime >= DOOR_OPEN_TIME)) {
        digitalWrite(RELAY_PIN, RELAY_OFF);
        doorIsOpening = false;
    }
}

//====== NETWORK =========

void setupAccessPoint() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, AP_HIDDEN, AP_MAX_CONNECTIONS);

}

//======= SYSTEM FILE =======

void setupFileSystem() {
    if(!LittleFS.begin(true)) {
        Serial.println("LittleFS mount failed");
        return;
    }
    Serial.println("LittleFS mount successfully");

    File root = LittleFS.open("/");
    File file = root.openNextFile();
    Serial.println("Files in LittleFS:");
    while (file) {
        Serial.printf(" /%s (%d bytes)\n", file.name(), file.size());
        file = root.openNextFile();
    }
}

//======== WEBSERVER =========

void setupWebserver() {
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/login.html", "text/html");
    });

    server.on("/control", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/control.html", "text/html");
    });

    server.on("/admin", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/admin.html", "text/html");
    });
    
    server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/style.css", "text/css");
    });

    server.on("/logo.png", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/logo.png", "image/png");
    });

    //========== AUTH API ==========

    server.on("/login", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
        [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
            String body = "";
            for(size_t i = 0; i < len; i++){
                body += (char)data[i];
            }
            
            JsonDocument doc;
            DeserializationError error = deserializeJson(doc, body);
            
            if(error) {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"Invalid JSON\"}");
                return;
            }
            
            String username = doc["username"];
            String password = doc["password"];
            String role;
            
            if(authenticateUser(username, password, role)){
                currentSession.token = generateToken();
                currentSession.username = username;
                currentSession.role = role;
                currentSession.expiration = millis() + 3600000;
                
                String response = "{\"success\":true,\"token\":\"" + currentSession.token + 
                                "\",\"role\":\"" + role + "\"}";
                request->send(200, "application/json", response);
                Serial.printf("Login successful: %s (%s)\n", username.c_str(), role.c_str());
            } else {
                request->send(200, "application/json", "{\"success\":false}");
                Serial.println("Login failed");
            }
        }
    );

    //============ DOOR CONTROL API =============

    server.on("/open", HTTP_POST, [](AsyncWebServerRequest *request){
        Serial.println("Received /open request");
        
        if(!request->hasHeader("Authorization")){
            Serial.println("No Authorization header");
            request->send(401, "application/json", "{\"success\":false,\"error\":\"No token\"}");
            return;
        }
        
        String token = request->header("Authorization");
        Serial.printf("Token received: %s\n", token.c_str());
        Serial.printf("Expected token: %s\n", currentSession.token.c_str());
        Serial.printf("Session expiration: %lu, Current time: %lu\n", currentSession.expiration, millis());
        
        if(token == currentSession.token && millis() < currentSession.expiration){
            openDoor();
            request->send(200, "application/json", "{\"success\":true}");
            Serial.printf("Door opened by: %s\n", currentSession.username.c_str());
        } else {
            Serial.println("Token invalid or expired");
            request->send(401, "application/json", "{\"success\":false,\"error\":\"Unauthorized\"}");
        }
    });

    //============== USER MANAGEMENT API (Only for admin) =========

    // Get users list
    server.on("/api/users", HTTP_GET, [](AsyncWebServerRequest *request){
        if(!request->hasHeader("Authorization")){
            request->send(401, "application/json", "{\"error\":\"No token\"}");
            return;
        }
        
        String token = request->header("Authorization");
        if(!isAdmin(token)){
            request->send(403, "application/json", "{\"error\":\"Admin only\"}");
            return;
        }
        
        String usersList = getUsersListJson();
        request->send(200, "application/json", usersList);
    });

    // Add user
    server.on("/api/users/add", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
        [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
            if(!request->hasHeader("Authorization")){
                request->send(401, "application/json", "{\"success\":false,\"error\":\"No token\"}");
                return;
            }
            
            String token = request->header("Authorization");
            if(!isAdmin(token)){
                request->send(403, "application/json", "{\"success\":false,\"error\":\"Admin only\"}");
                return;
            }
            
            String body = "";
            for(size_t i = 0; i < len; i++){
                body += (char)data[i];
            }
            
            JsonDocument doc;
            DeserializationError error = deserializeJson(doc, body);
            
            if(error) {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"Invalid JSON\"}");
                return;
            }
            
            String username = doc["username"];
            String password = doc["password"];
            String role = doc["role"];
            
            if(username.length() == 0 || password.length() == 0) {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"Empty fields\"}");
                return;
            }
            
            if(role != "admin" && role != "user") {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"Invalid role\"}");
                return;
            }
            
            String errorMsg;
            if(addUser(username, password, role, errorMsg)){
                request->send(200, "application/json", "{\"success\":true}");
                Serial.printf("User added: %s (%s)\n", username.c_str(), role.c_str());
            } else {
                String response = "{\"success\":false,\"error\":\"" + errorMsg + "\"}";
                request->send(400, "application/json", response);
            }
        }
    );

     // Delete user
    server.on("/api/users/delete", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
        [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
            if(!request->hasHeader("Authorization")){
                request->send(401, "application/json", "{\"success\":false,\"error\":\"No token\"}");
                return;
            }
            
            String token = request->header("Authorization");
            if(!isAdmin(token)){
                request->send(403, "application/json", "{\"success\":false,\"error\":\"Admin only\"}");
                return;
            }
            
            String body = "";
            for(size_t i = 0; i < len; i++){
                body += (char)data[i];
            }
            
            JsonDocument doc;
            DeserializationError error = deserializeJson(doc, body);
            
            if(error) {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"Invalid JSON\"}");
                return;
            }
            
            String username = doc["username"];
            
            if(deleteUser(username)){
                request->send(200, "application/json", "{\"success\":true}");
                Serial.printf("User deleted: %s\n", username.c_str());
            } else {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"Cannot delete user\"}");
            }
        }
    );

    //============ IMPORT/EXPORT API (ONLY FOR ADMIN) ==========
    // Export JSON
    server.on("/api/users/export/json", HTTP_GET, [](AsyncWebServerRequest *request){
        if(!request->hasHeader("Authorization")){
            request->send(401, "application/json", "{\"error\":\"No token\"}");
            return;
        }
        
        String token = request->header("Authorization");
        if(!isAdmin(token)){
            request->send(403, "application/json", "{\"error\":\"Admin only\"}");
            return;
        }
        
        AsyncWebServerResponse *response = request->beginResponse(LittleFS, "/users.json", "application/json", true);
        response->addHeader("Content-Disposition", "attachment; filename=users.json");
        request->send(response);
        Serial.println("Users exported (JSON)");
    });

    // Export CSV
    server.on("/api/users/export/csv", HTTP_GET, [](AsyncWebServerRequest *request){
        if(!request->hasHeader("Authorization")){
            request->send(401, "text/plain", "Unauthorized");
            return;
        }
        
        String token = request->header("Authorization");
        if(!isAdmin(token)){
            request->send(403, "text/plain", "Admin only");
            return;
        }
        
        JsonDocument doc;
        if(!loadUsers(doc)){
            request->send(500, "text/plain", "Error loading users");
            return;
        }
        
        String csv = "username,password,role\n";
        JsonArray users = doc["users"];
        for(JsonObject user : users) {
            csv += user["username"].as<String>() + ",";
            csv += user["password"].as<String>() + ",";
            csv += user["role"].as<String>() + "\n";
        }
        
        AsyncWebServerResponse *response = request->beginResponse(200, "text/csv", csv);
        response->addHeader("Content-Disposition", "attachment; filename=users.csv");
        request->send(response);
        Serial.println("Users exported (CSV)");
    });

    // Import JSON
    server.on("/api/users/import/json", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
        [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
            if(!request->hasHeader("Authorization")){
                request->send(401, "application/json", "{\"success\":false,\"error\":\"No token\"}");
                return;
            }
            
            String token = request->header("Authorization");
            if(!isAdmin(token)){
                request->send(403, "application/json", "{\"success\":false,\"error\":\"Admin only\"}");
                return;
            }
            
            String body = "";
            for(size_t i = 0; i < len; i++){
                body += (char)data[i];
            }
            
            JsonDocument doc;
            DeserializationError error = deserializeJson(doc, body);
            
            if(error) {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"Invalid JSON\"}");
                return;
            }
            
            if(!doc["users"].is<JsonArray>()) {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"Invalid structure\"}");
                return;
            }
            
            JsonArray users = doc["users"];
            
            int adminCount = 0;
            for(JsonObject user : users) {
                if(!user["username"].is<String>() || !user["password"].is<String>() || !user["role"].is<String>()) {
                    request->send(400, "application/json", "{\"success\":false,\"error\":\"Missing fields\"}");
                    return;
                }
                
                String role = user["role"];
                if(role != "admin" && role != "user") {
                    request->send(400, "application/json", "{\"success\":false,\"error\":\"Invalid role\"}");
                    return;
                }
                
                if(role == "admin") adminCount++;
            }
            
            if(adminCount == 0) {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"At least one admin required\"}");
                return;
            }
            
            if(saveUsers(doc)){
                request->send(200, "application/json", "{\"success\":true}");
                Serial.printf("Users imported (JSON): %d users\n", users.size());
            } else {
                request->send(500, "application/json", "{\"success\":false,\"error\":\"Cannot save file\"}");
            }
        }
    );

    // Import CSV
    server.on("/api/users/import/csv", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
        [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
            if(!request->hasHeader("Authorization")){
                request->send(401, "application/json", "{\"success\":false,\"error\":\"No token\"}");
                return;
            }
            
            String token = request->header("Authorization");
            if(!isAdmin(token)){
                request->send(403, "application/json", "{\"success\":false,\"error\":\"Admin only\"}");
                return;
            }
            
            String csv = "";
            for(size_t i = 0; i < len; i++){
                csv += (char)data[i];
            }
            
            JsonDocument doc;
            JsonArray users = doc["users"].to<JsonArray>();
            
            int lineNum = 0;
            int adminCount = 0;
            int startPos = 0;
            
            while(startPos < csv.length()) {
                int endPos = csv.indexOf('\n', startPos);
                if(endPos == -1) endPos = csv.length();
                
                String line = csv.substring(startPos, endPos);
                line.trim();
                
                startPos = endPos + 1;
                lineNum++;
                
                if(lineNum == 1 || line.length() == 0) continue;
                
                int comma1 = line.indexOf(',');
                int comma2 = line.indexOf(',', comma1 + 1);
                
                if(comma1 == -1 || comma2 == -1) {
                    request->send(400, "application/json", "{\"success\":false,\"error\":\"Invalid CSV format\"}");
                    return;
                }
                
                String username = line.substring(0, comma1);
                String password = line.substring(comma1 + 1, comma2);
                String role = line.substring(comma2 + 1);
                
                username.trim();
                password.trim();
                role.trim();
                
                if(username.length() == 0 || password.length() == 0) {
                    request->send(400, "application/json", "{\"success\":false,\"error\":\"Empty fields\"}");
                    return;
                }
                
                if(role != "admin" && role != "user") {
                    request->send(400, "application/json", "{\"success\":false,\"error\":\"Invalid role\"}");
                    return;
                }
                
                if(role == "admin") adminCount++;
                
                JsonObject user = users.add<JsonObject>();
                user["username"] = username;
                user["password"] = password;
                user["role"] = role;
            }
            
            if(users.size() == 0) {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"No users found\"}");
                return;
            }
            
            if(adminCount == 0) {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"At least one admin required\"}");
                return;
            }
            
            if(saveUsers(doc)){
                request->send(200, "application/json", "{\"success\":true}");
                Serial.printf("Users imported (CSV): %d users\n", users.size());
            } else {
                request->send(500, "application/json", "{\"success\":false,\"error\":\"Cannot save file\"}");
            }
        }
    );

    server.begin();
    Serial.println("Web server started");
}

void setup() {
    Serial.begin(115200);
    Serial.println("\n\nESP32 Door Control System Start!");

    setupFileSystem();
    initializeDefaultAdmin();

    setupRelay();
    Serial.println("Relay initialized");

    setupAccessPoint();
    setupWebserver();

    Serial.println("\nSystem ready!");
    Serial.println("Pls connect to WiFi: " + String(AP_SSID));
    Serial.println("Password: " + String(AP_PASSWORD));
    Serial.println("Open in browser: http://192.168.4.1");
}

void loop() {
    updateDoor();  // Kiểm tra và tắt relay khi hết thời gian
    delay(10);
}