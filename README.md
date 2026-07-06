# Pathfinding Visualizer (Dijkstra's Algorithm)

A lightweight, full-stack web application that visualizes Dijkstra's algorithm finding the shortest path on a 2D grid. The frontend is built using standard web technologies (HTML5, CSS3, JavaScript), while the backend is powered by a custom HTTP network server written entirely in raw C++ (using system sockets, without any external frameworks or libraries).

---

## 🏗️ System Architecture Overview

This project operates on a classic **Client-Server Architecture**. Instead of running purely inside a terminal or locally as a desktop app, it utilizes network protocols to isolate visual rendering from logical processing.

+-----------------------------------+ +-----------------------------------+
| FRONTEND (Client Engine) | | BACKEND (C++ Core Server) |
| - Renders Grid UI (HTML/CSS) | HTTP GET | - Listens on Port 8080 (Sockets) |
| - Captures User Clicks (JS) | ----------> | - Reads index.html from disk |
| - Flattens Grid State into JSON | <---------- | - Dispatches Web Page Content |
| - Animates Path Findings | (200 OK) | |
| | | |
| - Triggers Background Fetch | HTTP POST | - Regex Text Parsing Engine |
| Requests to /dijkstra | ----------> | - Runs Dijkstra's Algorithm |

1. The Packaging Step (Frontend Translation)
   When a user draws obstacles on the grid and clicks "Find Shortest Path", the browser holds live JavaScript objects in memory (e.g., start = {row: 0, col: 0}).
   To transmit this data over a physical cable, JavaScript runs JSON.stringify(), which acts as a text serializer. It flattens the working grid variables into a standardized string sentence.

2. Network Transmission
   The browser wraps this text block in an HTTP POST request addressed to the /dijkstra route. It tags the request with a network header: Content-Type: application/json. The request is split into character bytes and streams through network interfaces directly into the server's listening port.

3. The Unpacking Step (Backend Translation)
   The C++ server intercepts the incoming byte stream and populates a primitive std::string body variable.
   Because the backend uses raw sockets instead of an external web framework, it uses a custom Regular Expression (Regex) engine extractAllIntegers(). It strips out all formatting braces, quotes, and colons, isolating a sequential line of integers.

4. The Return Payload
   Once Dijkstra's algorithm computes the node matrices, it generates a native C++ std::vector<std::pair<int,int>> representing the optimal path steps. The helper function pairsToJsonArray() formats these steps into clean text arrays, writes an HTTP 200 OK success header on top, and flushes it back through the socket channel. The browser reads the text data, expands it natively back into JavaScript variables, and executes the rendering animations.

\*\* Frontend (frontend/index.html):
1.The frontend serves entirely as an interface engine split into three layers:

2.Structure (HTML5): Formats plain, semantically structured elements consisting of buttons (#toolbar), an injection box for grids (#grid), and descriptive item legends (#legend).

3.Presentational Layer (CSS3): Sets up a rigid, border-boxed grid mapping using display: grid. It uses distinct, solid CSS classes (.start, .end, .wall, .visited, .path) to reflect the state of an engine cell instantly.

4.Logical Controller (JavaScript ES6): Handles event listeners for dynamic grid adjustments. It computes fetch instructions asynchronously using async/await syntax so the interface remains responsive while waiting for the calculation result.

\*\*Backend (backend/server.cpp):

1.Low-Level Socket Layer (<sys/socket.h>): Configures socket descriptors, maps the system channel to local interfaces via sockaddr_in, executes ::bind() to claim port 8080, and runs a persistent

2.Data Streaming Layer (<fstream>): Handles input file streaming (ifstream). When a browser targets GET /, the server opens frontend/index.html on the server disk, parses it into an output stream buffer, and ships it back across the wire.

3.Pathfinding Layer (Dijkstra's Algorithm): Utilizes a minimum-priority queue (priority_queue min-heap matching greater<>) to find the shortest path. It maps cells through a matrix array track (dist[][], prev[][], and finalized[][]), calculating optimal paths at $O(E \log V)$ efficiency.
