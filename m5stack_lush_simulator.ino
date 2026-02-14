/*
 * LVS-Lush Simulator dla M5Stack Atom Echo
 * 
 * Symuluje urządzenie Lovense Lush poprzez BLE:
 * - Broadcasty reklamowe z nazwą "LVS-Lush..."
 * - Połączenia bez wymaganego kodu PIN
 * - Obsługa podstawowych komend protokołu Lovense
 * - Symulacja dźwięku wibracji przez głośnik
 * 
 * Wymagane biblioteki:
 * - M5Unified (przez Library Manager)
 * - ESP32 BLE Arduino (wbudowana w ESP32 core)
 * 
 * Board: M5Stack-Atom (w Arduino IDE)
 */

#include <M5Unified.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// ============== KONFIGURACJA URZĄDZENIA ==============
#define DEVICE_NAME       "LVS-Lush001"      // Nazwa urządzenia BLE
#define FIRMWARE_VERSION  "1.2.0"            // Wersja firmware
#define DEVICE_TYPE       "P"                // P = Lush, inne: A=Ambi, J=Lush 2, etc.

// ============== UUID SERWISÓW LOVENSE ==============
// Główny serwis Lovense
#define LOVENSE_SERVICE_UUID        "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
// Charakterystyka TX (notify - urządzenie -> aplikacja)
#define LOVENSE_TX_CHAR_UUID        "6e400003-b5a3-f393-e0a9-e50e24dcca9e"
// Charakterystyka RX (write - aplikacja -> urządzenie)
#define LOVENSE_RX_CHAR_UUID        "6e400002-b5a3-f393-e0a9-e50e24dcca9e"

// Alternatywny serwis (niektóre aplikacje używają tego)
#define LOVENSE_SERVICE_UUID_ALT    "50300001-0024-4bd4-bbd5-a6920e4c5653"
#define LOVENSE_TX_CHAR_UUID_ALT    "50300003-0024-4bd4-bbd5-a6920e4c5653"
#define LOVENSE_RX_CHAR_UUID_ALT    "50300002-0024-4bd4-bbd5-a6920e4c5653"

// ============== ZMIENNE GLOBALNE ==============
BLEServer* pServer = nullptr;
BLECharacteristic* pTxCharacteristic = nullptr;
BLECharacteristic* pTxCharacteristicAlt = nullptr;
BLEAdvertising* pAdvertising = nullptr;

bool deviceConnected = false;
bool oldDeviceConnected = false;

// Status urządzenia
uint8_t batteryLevel = 100;      // Poziom baterii (0-100)
uint8_t motorLevel = 0;          // Poziom wibracji (0-20)
bool isRunning = false;          // Czy urządzenie działa

const RGBColor COLOR_IDLE = {0, 0, 50};        // Niebieski - gotowe
const RGBColor COLOR_ADVERTISING = {0, 50, 0}; // Zielony - rozgłaszanie
const RGBColor COLOR_CONNECTED = {50, 0, 50};  // Fioletowy - połączono
const RGBColor COLOR_ACTIVE = {50, 0, 0};      // Czerwony - aktywne

// Audio vibration simulation
volatile bool audioEnabled = false;
volatile uint8_t audioLevel = 0;               // 0-20, synced with motorLevel

// Forward declaration
void setVibrationSound(uint8_t level);
void playVibrationSound();
void setLED(uint8_t r, uint8_t g, uint8_t b);
void setLED(RGBColor color);

// ============== CALLBACK SERWERA BLE ==============
class ServerCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) override {
        deviceConnected = true;
        Serial.println("[BLE] Klient połączony!");
        setLED(COLOR_CONNECTED);
    }

    void onDisconnect(BLEServer* pServer) override {
        deviceConnected = false;
        motorLevel = 0;
        isRunning = false;
        setVibrationSound(0);  // Zatrzymaj dźwięk przy rozłączeniu
        Serial.println("[BLE] Klient rozłączony!");
        setLED(COLOR_ADVERTISING);
        
        // Restart advertising po rozłączeniu
        delay(500);
        pServer->startAdvertising();
        Serial.println("[BLE] Wznowiono rozgłaszanie");
    }
};

// ============== CALLBACK CHARAKTERYSTYKI RX ==============
class RxCallbacks : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* pCharacteristic) override {
        String rxValue = pCharacteristic->getValue();
        
        if (rxValue.length() > 0) {
            Serial.print("[RX] Odebrano: ");
            Serial.println(rxValue.c_str());
            
            // Przetwórz komendę i wyślij odpowiedź
            String response = processCommand(rxValue);
            
            if (response.length() > 0) {
                sendResponse(response);
            }
        }
    }
    
    String processCommand(String cmd) {
        // Usuń końcowe znaki (;, \r, \n)
        cmd.trim();
        if (cmd.endsWith(";")) {
            cmd = cmd.substring(0, cmd.length() - 1);
        }
        
        Serial.print("[CMD] Komenda: ");
        Serial.println(cmd);
        
        // ===== KOMENDY INFORMACYJNE =====
        
        // DeviceType - zwraca typ urządzenia
        if (cmd == "DeviceType") {
            // Format: Pxx:yy:zzzzzzzz gdzie P=typ, xx=wersja, yy=bateria, z=ID
            char resp[32];
            snprintf(resp, sizeof(resp), "%s:10:%02d:ABCDEF1234;", DEVICE_TYPE, batteryLevel);
            return String(resp);
        }
        
        // Battery - poziom baterii
        if (cmd == "Battery") {
            char resp[16];
            snprintf(resp, sizeof(resp), "%d;", batteryLevel);
            return String(resp);
        }
        
        // PowerOff - wyłączenie urządzenia (symulowane)
        if (cmd == "PowerOff") {
            motorLevel = 0;
            isRunning = false;
            setVibrationSound(0);  // Zatrzymaj dźwięk
            Serial.println("[CMD] PowerOff - symulowane wyłączenie");
            return "OK;";
        }
        
        // Status - aktualny status
        if (cmd == "Status") {
            char resp[16];
            snprintf(resp, sizeof(resp), "%d;", motorLevel);
            return String(resp);
        }
        
        // GetPatten - lista wzorców (celowo błędna pisownia w protokole)
        if (cmd == "GetPatten") {
            return "P:1234567890;"; // Przykładowy wzorzec
        }
        
        // ===== KOMENDY STERUJĄCE =====
        
        // Vibrate:x - ustaw poziom wibracji (0-20)
        if (cmd.startsWith("Vibrate:") || cmd.startsWith("Vibrate")) {
            int level = 0;
            if (cmd.indexOf(':') > 0) {
                level = cmd.substring(cmd.indexOf(':') + 1).toInt();
            }
            
            motorLevel = constrain(level, 0, 20);
            isRunning = (motorLevel > 0);
            
            Serial.print("[CMD] Vibrate level: ");
            Serial.println(motorLevel);
            
            // Uruchom dźwięk wibracji
            setVibrationSound(motorLevel);
            
            // Aktualizuj LED na podstawie poziomu
            if (motorLevel > 0) {
                uint8_t intensity = map(motorLevel, 0, 20, 10, 255);
                setLED(intensity, 0, 0);  // Czerwony
            } else {
                setLED(COLOR_CONNECTED);
            }
            
            return "OK;";
        }
        
        // Preset:x - preset wibracji (1-4)
        if (cmd.startsWith("Preset:")) {
            int preset = cmd.substring(7).toInt();
            Serial.print("[CMD] Preset: ");
            Serial.println(preset);
            
            // Symuluj różne presety
            switch(preset) {
                case 1: motorLevel = 5; break;
                case 2: motorLevel = 10; break;
                case 3: motorLevel = 15; break;
                case 4: motorLevel = 20; break;
                default: motorLevel = 0;
            }
            isRunning = (motorLevel > 0);
            
            // Uruchom dźwięk wibracji
            setVibrationSound(motorLevel);
            
            return "OK;";
        }
        
        // Air:In / Air:Out - pompowanie (dla Max/Nora)
        if (cmd.startsWith("Air:")) {
            String dir = cmd.substring(4);
            Serial.print("[CMD] Air: ");
            Serial.println(dir);
            return "OK;";
        }
        
        // Rotate:x - rotacja (dla Nora)
        if (cmd.startsWith("Rotate:")) {
            int level = cmd.substring(7).toInt();
            Serial.print("[CMD] Rotate: ");
            Serial.println(level);
            return "OK;";
        }
        
        // ===== KOMENDY WZORCÓW =====
        
        // SetPatten:pattern - ustaw wzorzec
        if (cmd.startsWith("SetPatten:")) {
            String pattern = cmd.substring(10);
            Serial.print("[CMD] SetPatten: ");
            Serial.println(pattern);
            return "OK;";
        }
        
        // StartMove:pattern - uruchom wzorzec ruchu
        if (cmd.startsWith("StartMove:")) {
            String pattern = cmd.substring(10);
            Serial.print("[CMD] StartMove: ");
            Serial.println(pattern);
            isRunning = true;
            return "OK;";
        }
        
        // StopMove - zatrzymaj wzorzec
        if (cmd == "StopMove") {
            isRunning = false;
            motorLevel = 0;
            setVibrationSound(0);  // Zatrzymaj dźwięk
            setLED(COLOR_CONNECTED);
            return "OK;";
        }
        
        // ===== KOMENDY KONFIGURACYJNE =====
        
        // GetLevel - pobierz poziom czułości
        if (cmd == "GetLevel") {
            return "3;"; // Domyślny poziom
        }
        
        // GetLight - status lampki
        if (cmd == "GetLight") {
            return "1;"; // Włączona
        }
        
        // Light:x - ustaw lampkę
        if (cmd.startsWith("Light:")) {
            int state = cmd.substring(6).toInt();
            Serial.print("[CMD] Light: ");
            Serial.println(state);
            return "OK;";
        }
        
        // GetBatch - numer partii
        if (cmd == "GetBatch") {
            return "000001;";
        }
        
        // ===== NIEZNANA KOMENDA =====
        Serial.print("[CMD] Nieznana komenda: ");
        Serial.println(cmd);
        return "ERR;";
    }
    
    void sendResponse(String response) {
        Serial.print("[TX] Wysyłam: ");
        Serial.println(response);
        
        // Wyślij przez obie charakterystyki TX
        if (pTxCharacteristic != nullptr) {
            pTxCharacteristic->setValue(response.c_str());
            pTxCharacteristic->notify();
        }
        
        if (pTxCharacteristicAlt != nullptr) {
            pTxCharacteristicAlt->setValue(response.c_str());
            pTxCharacteristicAlt->notify();
        }
    }
};

// ============== FUNKCJE POMOCNICZE ==============

// Ustawienie koloru LED przez M5.Led
void setLED(uint8_t r, uint8_t g, uint8_t b) {
    M5.Led.setColor(0, r, g, b);
    M5.Led.display();
}

void setLED(RGBColor color) {
    M5.Led.setColor(0, color.r, color.g, color.b);
    M5.Led.display();
}

// ============== GENEROWANIE DŹWIĘKU WIBRACJI ==============
// M5Unified Speaker API - używamy tone() do generowania dźwięku wibracji

void playVibrationSound() {
    if (!audioEnabled || audioLevel == 0) {
        return;
    }
    
    // Częstotliwość bazowa zależna od poziomu (0-20)
    // Niskie częstotliwości dają efekt "buczenia" wibracji
    uint16_t baseFreq = 50 + (audioLevel * 10);  // 50-250 Hz
    
    // Głośność zależna od poziomu (0-255)
    uint8_t volume = map(audioLevel, 0, 20, 64, 255);
    
    // Użyj tone() do generowania dźwięku
    // tone() gra ciągle dopóki nie zostanie zatrzymany
    M5.Speaker.setVolume(volume);
    M5.Speaker.tone(baseFreq);
}

void stopVibrationSound() {
    M5.Speaker.stop();
}

// Uruchom/zatrzymaj dźwięk wibracji
void setVibrationSound(uint8_t level) {
    audioLevel = level;
    audioEnabled = (level > 0);
    
    if (level > 0) {
        Serial.printf("[AUDIO] Wibracje ON, poziom: %d, freq: ~%d Hz\n", 
                      level, (int)(50 + level * 10));
        playVibrationSound();
    } else {
        Serial.println("[AUDIO] Wibracje OFF");
        stopVibrationSound();
    }
}

// ============== KONFIGURACJA BLE ==============
void setupBLE() {
    Serial.println("[BLE] Inicjalizacja...");
    
    // Inicjalizuj BLE
    BLEDevice::init(DEVICE_NAME);
    
    // Ustaw poziom mocy TX
    esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_DEFAULT, ESP_PWR_LVL_P9);
    esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, ESP_PWR_LVL_P9);
    
    // Utwórz serwer BLE
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new ServerCallbacks());
    
    // ===== GŁÓWNY SERWIS LOVENSE =====
    BLEService* pService = pServer->createService(LOVENSE_SERVICE_UUID);
    
    // Charakterystyka TX (Notify)
    pTxCharacteristic = pService->createCharacteristic(
        LOVENSE_TX_CHAR_UUID,
        BLECharacteristic::PROPERTY_NOTIFY | BLECharacteristic::PROPERTY_READ
    );
    pTxCharacteristic->addDescriptor(new BLE2902());
    
    // Charakterystyka RX (Write)
    BLECharacteristic* pRxCharacteristic = pService->createCharacteristic(
        LOVENSE_RX_CHAR_UUID,
        BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
    );
    pRxCharacteristic->setCallbacks(new RxCallbacks());
    
    pService->start();
    
    // ===== ALTERNATYWNY SERWIS LOVENSE =====
    BLEService* pServiceAlt = pServer->createService(LOVENSE_SERVICE_UUID_ALT);
    
    pTxCharacteristicAlt = pServiceAlt->createCharacteristic(
        LOVENSE_TX_CHAR_UUID_ALT,
        BLECharacteristic::PROPERTY_NOTIFY | BLECharacteristic::PROPERTY_READ
    );
    pTxCharacteristicAlt->addDescriptor(new BLE2902());
    
    BLECharacteristic* pRxCharacteristicAlt = pServiceAlt->createCharacteristic(
        LOVENSE_RX_CHAR_UUID_ALT,
        BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
    );
    pRxCharacteristicAlt->setCallbacks(new RxCallbacks());
    
    pServiceAlt->start();
    
    // ===== KONFIGURACJA ADVERTISING =====
    pAdvertising = BLEDevice::getAdvertising();
    
    // Dodaj UUID serwisów do advertisingu
    pAdvertising->addServiceUUID(LOVENSE_SERVICE_UUID);
    pAdvertising->addServiceUUID(LOVENSE_SERVICE_UUID_ALT);
    
    // Ustaw parametry advertisingu
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);  // Minimalny interwał połączenia
    pAdvertising->setMaxPreferred(0x12);  // Maksymalny interwał połączenia
    
    // Wyłącz wymaganie pairingu - połączenie bez kodu PIN
    BLESecurity* pSecurity = new BLESecurity();
    pSecurity->setAuthenticationMode(ESP_LE_AUTH_NO_BOND);
    pSecurity->setCapability(ESP_IO_CAP_NONE);
    pSecurity->setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
    
    // Start advertising
    BLEDevice::startAdvertising();
    
    Serial.println("[BLE] Serwer uruchomiony!");
    Serial.print("[BLE] Nazwa urządzenia: ");
    Serial.println(DEVICE_NAME);
    Serial.println("[BLE] Oczekiwanie na połączenie...");
}

// ============== SETUP ==============
void setup() {
    // Konfiguracja M5Unified
    auto cfg = M5.config();
    cfg.serial_baudrate = 115200;
    
    M5.begin(cfg);
    
    Serial.println("\n========================================");
    Serial.println("   LVS-Lush Simulator v" FIRMWARE_VERSION);
    Serial.println("   M5Stack Atom Echo (M5Unified)");
    Serial.println("   + Audio Vibration Feedback");
    Serial.println("========================================\n");
    
    // LED startowy
    M5.Led.begin();
    M5.Led.setBrightness(255);
    setLED(COLOR_IDLE);
    delay(100);
    
    // Konfiguracja głośnika
    Serial.println("[SYS] Inicjalizacja audio...");
    M5.Speaker.begin();
    M5.Speaker.setVolume(255);
    Serial.println("[SYS] Speaker gotowy!");
    delay(100);
    
    // Konfiguracja BLE
    setupBLE();
    
    // LED gotowości
    setLED(COLOR_ADVERTISING);
    
    Serial.println("\n[SYS] System gotowy!");
    Serial.println("[SYS] Krótkie naciśnięcie = zmiana baterii");
    Serial.println("[SYS] Długie przytrzymanie = test dźwięku");
}

// ============== LOOP ==============
void loop() {
    M5.update();
    
    // Obsługa przycisku (M5.BtnA w M5Unified)
    // Krótkie naciśnięcie - zmiana baterii
    // Długie przytrzymanie (>1s) - test dźwięku wibracji
    static unsigned long buttonPressTime = 0;
    static bool longPressHandled = false;
    
    if (M5.BtnA.isPressed()) {
        if (buttonPressTime == 0) {
            buttonPressTime = millis();
            longPressHandled = false;
        }
        
        // Długie przytrzymanie - test dźwięku
        if (!longPressHandled && (millis() - buttonPressTime > 1000)) {
            longPressHandled = true;
            
            // Cykliczny test poziomu wibracji
            static uint8_t testLevel = 0;
            testLevel = (testLevel + 5) % 25;  // 0, 5, 10, 15, 20, 0...
            
            if (testLevel == 0) {
                setVibrationSound(0);
                setLED(deviceConnected ? COLOR_CONNECTED : COLOR_ADVERTISING);
                Serial.println("[TEST] Dźwięk OFF");
            } else {
                setVibrationSound(testLevel);
                uint8_t intensity = map(testLevel, 0, 20, 10, 255);
                setLED(intensity, 0, 0);  // Czerwony
                Serial.printf("[TEST] Dźwięk poziom: %d\n", testLevel);
            }
        }
    } else {
        // Przycisk zwolniony
        if (buttonPressTime > 0 && !longPressHandled) {
            // Krótkie naciśnięcie - zmiana baterii
            batteryLevel = (batteryLevel > 10) ? batteryLevel - 10 : 100;
            Serial.print("[BTN] Bateria: ");
            Serial.print(batteryLevel);
            Serial.println("%");
            
            // Krótkie mignięcie LED
            setLED(50, 50, 50);  // Biały
            delay(100);
            
            if (deviceConnected) {
                setLED(isRunning ? COLOR_ACTIVE : COLOR_CONNECTED);
            } else {
                setLED(COLOR_ADVERTISING);
            }
        }
        buttonPressTime = 0;
    }
    
    // Efekt pulsowania LED gdy działa
    static unsigned long lastPulse = 0;
    static uint8_t pulseValue = 0;
    static bool pulseUp = true;
    
    if (isRunning && motorLevel > 0) {
        if (millis() - lastPulse > (25 - motorLevel)) {
            lastPulse = millis();
            
            if (pulseUp) {
                pulseValue += 5;
                if (pulseValue >= 250) pulseUp = false;
            } else {
                pulseValue -= 5;
                if (pulseValue <= 50) pulseUp = true;
            }
            
            setLED(pulseValue, 0, 0);  // Czerwony pulsujący
        }
    }
    
    // Sprawdź zmianę stanu połączenia
    if (!deviceConnected && oldDeviceConnected) {
        // Właśnie rozłączono
        delay(500);
        pServer->startAdvertising();
        Serial.println("[BLE] Restart advertising po rozłączeniu");
        oldDeviceConnected = deviceConnected;
    }
    
    if (deviceConnected && !oldDeviceConnected) {
        // Właśnie połączono
        oldDeviceConnected = deviceConnected;
    }
    
    delay(10);
}
