#!/usr/bin/env python3
from gi.repository import Gio, GLib
import sys
import time

loop = GLib.MainLoop()

# 🔧 Config
TARGET_MAC = "F0:F5:BD:2C:1E:66"
HEART_RATE_UUID = "00002a37-0000-1000-8000-00805f9b34fb"

def normalize_mac(mac):
    return mac.replace(":", "_")

def find_adapter_path(bus):
    manager = Gio.DBusProxy.new_sync(
        bus, Gio.DBusProxyFlags.NONE, None,
        "org.bluez", "/", "org.freedesktop.DBus.ObjectManager", None
    )
    reply = manager.call_sync("GetManagedObjects", None, Gio.DBusCallFlags.NONE, -1, None)
    managed_objects = reply.unpack()[0]
    for path, interfaces in managed_objects.items():
        if "org.bluez.Adapter1" in interfaces:
            return path
    return None

def wait_for_device_path(bus, adapter_path, target_mac, timeout=10):
    target_path = f"{adapter_path}/dev_{normalize_mac(target_mac)}"
    for _ in range(timeout * 2):
        manager = Gio.DBusProxy.new_sync(
            bus, Gio.DBusProxyFlags.NONE, None,
            "org.bluez", "/", "org.freedesktop.DBus.ObjectManager", None
        )
        reply = manager.call_sync("GetManagedObjects", None, Gio.DBusCallFlags.NONE, -1, None)
        managed_objects = reply.unpack()[0]
        if target_path in managed_objects:
            return target_path
        time.sleep(0.5)
    return None

def connect_to_device(bus, device_path):
    print(f"🔗 Connecting to {device_path}")
    device = Gio.DBusProxy.new_sync(
        bus, Gio.DBusProxyFlags.NONE, None,
        "org.bluez", device_path, "org.bluez.Device1", None
    )
    device.call_sync("Connect", None, Gio.DBusCallFlags.ALLOW_INTERACTIVE_AUTHORIZATION, -1, None)
    print("✅ Connected.")

def find_heart_rate_char(bus, device_path):
    print("🔍 Searching for Heart Rate characteristic...")
    manager = Gio.DBusProxy.new_sync(
        bus, Gio.DBusProxyFlags.NONE, None,
        "org.bluez", "/", "org.freedesktop.DBus.ObjectManager", None
    )
    reply = manager.call_sync("GetManagedObjects", None, Gio.DBusCallFlags.NONE, -1, None)
    objects = reply.unpack()[0]

    for path, interfaces in objects.items():
        if path.startswith(device_path) and "org.bluez.GattCharacteristic1" in interfaces:
            char_props = interfaces["org.bluez.GattCharacteristic1"]
            if char_props.get("UUID") == HEART_RATE_UUID:
                print(f"✅ Found Heart Rate Characteristic at: {path}")
                return path
    return None

def start_notify(bus, char_path):
    print(f"🚀 Starting notifications on: {char_path}")
    bus.call_sync(
        "org.bluez",
        char_path,
        "org.bluez.GattCharacteristic1",
        "StartNotify",
        None, None,
        Gio.DBusCallFlags.NONE,
        -1,
        None
    )

def subscribe_to_notifications(bus, char_path):
    print("📡 Subscribing to PropertiesChanged...")

    def on_properties_changed(conn, sender, path, iface, signal, parameters, user_data):
        iface_name, changed, _ = parameters.unpack()
        if "Value" in changed:
            print(f"❤️{changed}")
            # data = changed["Value"].get_bytes()
            # if len(data) >= 2:
            #     flags = data[0]
            #     hr = int.from_bytes(data[1:3], "little") if flags & 0x01 else data[1]
            #     print(f"❤️ Heart Rate: {hr} bpm")
           # else:
            #    print("⚠️  Invalid data format.")

    bus.signal_subscribe(
        "org.bluez",
        "org.freedesktop.DBus.Properties",
        "PropertiesChanged",
        char_path,
        "org.bluez.GattCharacteristic1",
        Gio.DBusSignalFlags.NONE,
        on_properties_changed,
        None
    )

def main():
    print("🔌 Connecting to system bus...")
    bus = Gio.bus_get_sync(Gio.BusType.SYSTEM, None)

    adapter_path = find_adapter_path(bus)
    if not adapter_path:
        print("❌ No Bluetooth adapter found.")
        return

    # Start discovery
    adapter = Gio.DBusProxy.new_sync(bus, Gio.DBusProxyFlags.NONE, None,
        "org.bluez", adapter_path, "org.bluez.Adapter1", None)
    adapter.call_sync("StartDiscovery", None, Gio.DBusCallFlags.NONE, -1, None)
    print("🔍 Scanning for devices...")
    time.sleep(1)
    adapter.call_sync("StopDiscovery", None, Gio.DBusCallFlags.NONE, -1, None)
    time.sleep(1)
    device_path = wait_for_device_path(bus, adapter_path, TARGET_MAC)
    if not device_path:
        print("❌ Device not found.")
        return

    connect_to_device(bus, device_path)
    char_path = find_heart_rate_char(bus, device_path)
    if not char_path:
        print("❌ Heart rate characteristic not found.")
        #return

    start_notify(bus, char_path)
    subscribe_to_notifications(bus, char_path)

    print("🌀 Running main loop...")
    try:
        loop.run()
    except KeyboardInterrupt:
        print("🛑 Exiting...")
        loop.quit()

if __name__ == "__main__":
    main()
