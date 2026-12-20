# Raffy web dashboard
Open web/index.html in a browser for a standalone simulation with the original animation frames. Live mode requires the ESP32-hosted page.

## Arduino integration
Back up your working firmware and use a feature branch. Copy both headers from firmware/ beside raffy.ino. Immediately before the existing setup() definition (after handleCommand and the other helpers), add `#include "raffy_wifi.h"`. In setup(), after setupBluetooth(), add `setupRaffyWeb("CHANGE_ME_123");` replacing the example with a private password of 8–63 characters. Do not commit the real password. In loop(), after handleBluetooth(), add `handleRaffyWeb();`. Verify and upload. Join Raffy Wi-Fi and visit http://192.168.4.1. The phone may warn that the network has no internet; remain connected. Test BLE again while Wi-Fi is active.

The dashboard uses the existing command handler, not independent live game mechanics. Demo mode is separate. No external hosting needed. The headers are generated for the previously shared V2.3 API. Arduino compilation and hardware coexistence have not been verified. The hotspot password is the only access control; anyone on the network can control the pet. Do not expose the server to the internet.
