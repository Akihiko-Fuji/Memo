// YI 4K / ESP32-C3 SuperMini • USB bench test • see README_ja.md
// Arduino-ESP32 3.3.13, NimBLE-Arduino 2.5.0. No automatic transmissions of button events.
#include <Arduino.h>
#include <esp_mac.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <nimble/nimble/host/services/gap/include/services/gap/ble_svc_gap.h>
#include <atomic>
#include "YiProfile.h"

#if !CONFIG_IDF_TARGET_ESP32C3
#error "Select ESP32C3 Dev Module"
#endif
#if !ARDUINO_USB_CDC_ON_BOOT
#error "Enable USB CDC On Boot to use the USB serial monitor"
#endif

namespace {
yi::Button bootKey{9}, shutterKey{4}, modeKey{5};
NimBLECharacteristic *input=nullptr;
NimBLEAdvertising *adv=nullptr;
bool attempted=false, started=false;
char selected='-';
// The host callbacks run on a separate task. Tag each link so a release
// pending for a previous link can never be sent to a newly connected host.
constexpr uint32_t Encrypted=1u<<16, Subscribed=1u<<17, SessionStep=1u<<18;
constexpr uint32_t Flags=Encrypted|Subscribed;
constexpr uint16_t NoPeer=BLE_HS_CONN_HANDLE_NONE;
std::atomic<uint32_t> linkState{NoPeer};
uint32_t activePress=0, pressedAt=0;
uint8_t retries=0;
bool ready(uint32_t state) {
    return uint16_t(state)!=NoPeer && (state & Flags)==Flags;
}
void help() {
    Serial.println("\nYI 4K | C3 USB test | select once per reset");
    Serial.println("y = public example MAC (isolated bench, only one unit)");
    Serial.println("n = board's original BT MAC (control)");
    Serial.println("? = status   s / BOOT = shutter   m = mode");
}
void printMac(const char *tag, const uint8_t *v) {
    Serial.printf("%s %02X:%02X:%02X:%02X:%02X:%02X\n",tag,v[0],v[1],v[2],v[3],v[4],v[5]);
}
void status() {
    if (!started) {
        if (attempted) Serial.println("STOP. Read error above. Reset to try again.");
        else help();
        return;
    }
    uint32_t st=linkState.load();
    Serial.printf("profile=%c BT=%s GAP=%s advertising=%d connected=%d encrypted=%d notify3=%d ready=%d\n",
        selected,NimBLEDevice::getAddress().toString().c_str(),ble_svc_gap_device_name(),
        adv->isAdvertising(),uint16_t(st)!=NoPeer,!!(st & Encrypted),!!(st & Subscribed),ready(st));
}

class LinkEvents final : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer*, NimBLEConnInfo& peer) override {
        const uint16_t handle=peer.getConnHandle();
        const uint32_t generation=(linkState.load() & ~(SessionStep-1))+SessionStep;
        linkState.store(generation | handle);
        Serial.println("CONNECT");
        if (!NimBLEDevice::startSecurity(handle))
            Serial.println("Security request did not start. Check AUTH.");
    }
    void onAuthenticationComplete(NimBLEConnInfo& peer) override {
        if (uint16_t(linkState.load())!=peer.getConnHandle()) return;
        if (peer.isEncrypted()) linkState.fetch_or(Encrypted);
        else linkState.fetch_and(~Encrypted);
        Serial.printf("AUTH encrypted=%d bonded=%d\n",peer.isEncrypted(),peer.isBonded());
    }
    void onDisconnect(NimBLEServer*, NimBLEConnInfo& peer, int reason) override {
        if (uint16_t(linkState.load())==peer.getConnHandle())
            linkState.store((linkState.load() & ~(SessionStep-1)) | NoPeer);
        Serial.printf("DISCONNECT reason=%d; resuming advertising\n",reason);
    }
};
class ReportEvents final : public NimBLECharacteristicCallbacks {
    void onSubscribe(NimBLECharacteristic*, NimBLEConnInfo& peer, uint16_t value) override {
        if (uint16_t(linkState.load())!=peer.getConnHandle()) return;
        if (peer.isEncrypted()) linkState.fetch_or(Encrypted);
        if (value & 1) linkState.fetch_or(Subscribed);
        else linkState.fetch_and(~Subscribed);
        Serial.printf("SUBSCRIBE report=3 notify=%d\n",value & 1);
    }
};
LinkEvents linkEvents;
ReportEvents reportEvents;

bool errorAt(const char *step) {
    Serial.printf("STOP [%s] advertising disabled\n",step);
    return false;
}
bool startRadio(char choice) {
    selected=choice;
    uint8_t expected[6], check[6];
    if (esp_read_mac(expected,ESP_MAC_BT)!=ESP_OK) return errorAt("read original BT");
    printMac("ORIGINAL BT",expected);
    if (choice=='y') {
        memcpy(expected,yi::testBT,6);
        // Runtime interface override only. Do not change eFuse or the base MAC.
        esp_err_t err=esp_iface_mac_addr_set(expected,ESP_MAC_BT);
        if (err!=ESP_OK) {
            Serial.println(esp_err_to_name(err));
            return errorAt("set BT");
        }
    }
    printMac("TARGET BT  ",expected);
    if (esp_read_mac(check,ESP_MAC_BT)!=ESP_OK || memcmp(check,expected,6))
        return errorAt("IDF BT mismatch");
    if (!NimBLEDevice::init(yi::name)) return errorAt("BLE init");
    if (!NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_PUBLIC)) return errorAt("public address type");
    const auto actual=NimBLEDevice::getAddress();
    Serial.printf("STACK BT    %s (public)\n",actual.toString().c_str());
    if (actual.getType()!=BLE_ADDR_PUBLIC || !yi::hciMatches(actual.getBase()->val,expected))
        return errorAt("controller BT mismatch");
    if (strcmp(ble_svc_gap_device_name(),yi::name)!=0 || ble_svc_gap_device_appearance_set(0x03C1)!=0)
        return errorAt("GAP");
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
    NimBLEDevice::setSecurityAuth(true,false,true); // bond, no PIN, SC supported
    auto server=NimBLEDevice::createServer();
    if (!server) return errorAt("server");
    server->setCallbacks(&linkEvents,false);
    server->advertiseOnDisconnect(true);
    static NimBLEHIDDevice hid(server);
    hid.setManufacturer("QGrip prototype");
    hid.setPnp(1,0xFFFF,0x0001,0x0100); // development placeholder
    hid.setHidInfo(0,2);
    hid.setBatteryLevel(100); // USB only. Fixed test value.
    hid.setReportMap(yi::hidMap,sizeof(yi::hidMap));
    input=hid.getInputReport(yi::reportId);
    if (!input) return errorAt("HID input");
    const uint8_t idle[2]={0,0};
    input->setValue(idle,sizeof(idle));
    input->setCallbacks(&reportEvents);
    if (!server->start()) return errorAt("GATT start");
    adv=NimBLEDevice::getAdvertising();
    if (!adv) return errorAt("advertising");
    adv->setMinInterval(32); adv->setMaxInterval(80);
    adv->enableScanResponse(true);
    NimBLEAdvertisementData packet,response;
    if (!packet.addData(yi::adv,sizeof yi::adv) || !response.addData(yi::rsp,sizeof yi::rsp) ||
        !adv->setAdvertisementData(packet) || !adv->setScanResponseData(response)) return errorAt("ADV data");
    Serial.printf("GAP=%s ADV[31]=XiaoYi SCAN_RSP[11]=XiaoYi_RC\n",ble_svc_gap_device_name());
    if (!adv->start()) return errorAt("ADV start");
    Serial.println("ADVERTISING | start pairing on your camera");
    return true;
}

bool report(uint8_t key, uint32_t st) {
    if (!ready(st) || linkState.load()!=st) return false;
    const uint8_t bytes[2]={key,0}; // Report ID 3 is in the Report Reference, not the payload.
    input->setValue(bytes,sizeof bytes);
    return input->notify(uint16_t(st));
}
void fire(uint8_t key, uint32_t now) {
    const uint32_t st=linkState.load();
    if (!ready(st)) { Serial.println("Ignored: waiting for encrypted link + notify3"); return; }
    if (activePress) { Serial.println("Ignored: busy"); return; }
    if (report(key,st)) {
        activePress=st; pressedAt=now; retries=0;
        Serial.printf("TX %02X 00\n",key);
    } else {
        const uint8_t zero[2]={0,0};
        input->setValue(zero,2);
        Serial.println("TX press failed");
    }
}
void finishPress(uint32_t now) {
    if (!activePress) return;
    if (linkState.load()!=activePress) {
        const uint8_t zero[2]={0,0};
        input->setValue(zero,2);
        Serial.println("TX canceled: link changed");
    } else if (uint32_t(now-pressedAt)<yi::holdMs) return;
    else if (report(0,activePress)) Serial.println("TX 00 00");
    else if (++retries<3) { pressedAt=now; return; }
    else Serial.println("Release failed. Reconnect before next test.");
    activePress=0;
}
void initKey(yi::Button &b) {
    pinMode(b.pin,INPUT_PULLUP);
    b.reset(digitalRead(b.pin)==LOW,millis());
}
} // namespace

void setup() {
    Serial.begin(115200);
    initKey(bootKey); initKey(shutterKey); initKey(modeKey);
}
void loop() {
    static bool hadSerial=false, wasReady=false;
    if (Serial && !hadSerial) status();
    hadSerial=bool(Serial);
    const int cmd=Serial.available() ? Serial.read() : -1;
    if (cmd=='?') status();
    if (cmd=='y' || cmd=='n') {
        if (!attempted) {
            attempted=true;
            started=startRadio(char(cmd));
            initKey(bootKey); initKey(shutterKey); initKey(modeKey);
        } else Serial.println("Reset to select a new profile.");
    }
    if (started) {
        const uint32_t now=millis();
        finishPress(now);
        const bool ok=ready(linkState.load());
        if (ok && !wasReady) Serial.println("READY | BOOT or s = shutter, m = mode");
        wasReady=ok;
        const bool a=bootKey.pressedEdge(digitalRead(bootKey.pin)==LOW,now);
        const bool b=shutterKey.pressedEdge(digitalRead(shutterKey.pin)==LOW,now);
        const bool c=modeKey.pressedEdge(digitalRead(modeKey.pin)==LOW,now);
        if (a || b || cmd=='s') fire(yi::shutter,now);
        else if (c || cmd=='m') fire(yi::mode,now);
    }
    delay(3);
}
