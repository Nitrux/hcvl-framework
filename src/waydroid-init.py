# SPDX-License-Identifier: BSD-3-Clause
import sys

import dbus
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

sys.path.insert(0, "/usr/lib/waydroid")
from tools.config import load_channels

DBusGMainLoop(set_as_default=True)
loop = GLib.MainLoop()
initializer = dbus.Interface(
    dbus.SystemBus().get_object("id.waydro.Container", "/Initializer"),
    "id.waydro.Initializer",
)
result = 1


def finished():
    global result
    result = 0
    loop.quit()


def cancel(*_):
    global result
    try:
        initializer.Cancel()
        result = 130
    finally:
        loop.quit()
    return False


initializer.connect_to_signal("Finished", finished)
initializer.connect_to_signal("Interrupted", loop.quit)
channels = load_channels()["channels"]
if sys.argv[1:2] == ["VANILLA"]:
    channels["system_type"] = "VANILLA"
initializer.Init({key: channels[key] for key in ("system_channel", "vendor_channel", "system_type")})
# HCVL closes the input pipe on cancellation.
GLib.io_add_watch(sys.stdin, GLib.IO_HUP, cancel)
loop.run()
sys.exit(result)
