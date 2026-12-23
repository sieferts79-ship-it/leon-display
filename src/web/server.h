#pragma once

// Settings page at http://leon.local, reachable only inside the home network.
namespace web_server {

// Starts the server with the first WLAN connection. Call from the main loop.
void update();

}  // namespace web_server
