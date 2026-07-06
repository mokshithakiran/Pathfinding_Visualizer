

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <queue>
#include <regex>
#include <cstring>
#include <climits>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>

using namespace std;

// ----------------------------------------------------------------------------
// STEP 1: Helper function to safely read index.html from disk
// ----------------------------------------------------------------------------
string readHtmlFile(const string &filename)
{
    ifstream file(filename);
    if (!file.is_open())
    {
        return "<h1>500 Internal Server Error</h1><p>Could not find index.html on the server disk.</p>";
    }
    stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// ----------------------------------------------------------------------------
// STEP 2: Dijkstra's algorithm on a grid.
// ----------------------------------------------------------------------------
struct DijkstraResult
{
    bool found = false;
    vector<pair<int, int>> path;
    vector<pair<int, int>> visitedOrder;
};

DijkstraResult runDijkstra(int rows, int cols,
                           pair<int, int> start, pair<int, int> end,
                           const vector<vector<bool>> &isWall)
{
    DijkstraResult result;

    vector<vector<int>> dist(rows, vector<int>(cols, INT_MAX));
    vector<vector<pair<int, int>>> prev(rows, vector<pair<int, int>>(cols, {-1, -1}));
    vector<vector<bool>> finalized(rows, vector<bool>(cols, false));

    using Node = pair<int, pair<int, int>>;
    priority_queue<Node, vector<Node>, greater<Node>> pq;

    dist[start.first][start.second] = 0;
    pq.push({0, start});

    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};

    while (!pq.empty())
    {
        auto [d, cell] = pq.top();
        pq.pop();
        int r = cell.first, c = cell.second;

        if (finalized[r][c])
            continue;
        finalized[r][c] = true;
        result.visitedOrder.push_back({r, c});

        if (r == end.first && c == end.second)
        {
            break;
        }

        for (int dir = 0; dir < 4; dir++)
        {
            int nr = r + dr[dir];
            int nc = c + dc[dir];

            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols)
                continue;
            if (isWall[nr][nc])
                continue;
            if (finalized[nr][nc])
                continue;

            int newDist = d + 1;
            if (newDist < dist[nr][nc])
            {
                dist[nr][nc] = newDist;
                prev[nr][nc] = {r, c};
                pq.push({newDist, {nr, nc}});
            }
        }
    }

    if (dist[end.first][end.second] == INT_MAX)
    {
        result.found = false;
        return result;
    }

    result.found = true;
    pair<int, int> cur = end;
    while (cur != make_pair(-1, -1))
    {
        result.path.push_back(cur);
        if (cur == start)
            break;
        cur = prev[cur.first][cur.second];
    }
    reverse(result.path.begin(), result.path.end());
    return result;
}

// ----------------------------------------------------------------------------
// STEP 3: A tiny hand-written JSON reader.
// ----------------------------------------------------------------------------
vector<int> extractAllIntegers(const string &text)
{
    vector<int> numbers;
    regex intPattern(R"(-?\d+)");
    auto begin = sregex_iterator(text.begin(), text.end(), intPattern);
    auto endIt = sregex_iterator();
    for (auto it = begin; it != endIt; ++it)
    {
        numbers.push_back(stoi(it->str()));
    }
    return numbers;
}

string pairsToJsonArray(const vector<pair<int, int>> &pairs)
{
    ostringstream out;
    out << "[";
    for (size_t i = 0; i < pairs.size(); i++)
    {
        out << "[" << pairs[i].first << "," << pairs[i].second << "]";
        if (i + 1 < pairs.size())
            out << ",";
    }
    out << "]";
    return out.str();
}

// ----------------------------------------------------------------------------
// STEP 4: The HTTP server itself.
// ----------------------------------------------------------------------------
void sendResponse(int clientSocket, const string &status, const string &contentType, const string &body)
{
    ostringstream response;
    response << "HTTP/1.1 " << status << "\r\n";
    response << "Content-Type: " << contentType << "\r\n";
    response << "Content-Length: " << body.size() << "\r\n";
    response << "Access-Control-Allow-Origin: *\r\n";
    response << "Connection: close\r\n";
    response << "\r\n";
    response << body;

    string responseStr = response.str();
    send(clientSocket, responseStr.c_str(), responseStr.size(), 0);
}

void handleClient(int clientSocket)
{
    string request;
    char buffer[4096];

    ssize_t bytesRead;
    while (request.find("\r\n\r\n") == string::npos &&
           (bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0)
    {
        request.append(buffer, bytesRead);
    }

    istringstream requestStream(request);
    string method, path, httpVersion;
    requestStream >> method >> path >> httpVersion;

    string body;
    size_t headerEnd = request.find("\r\n\r\n");
    if (headerEnd != string::npos)
    {
        body = request.substr(headerEnd + 4);
    }

    smatch match;
    regex contentLenPattern(R"(Content-Length:\s*(\d+))", regex::icase);
    if (regex_search(request, match, contentLenPattern))
    {
        size_t contentLength = stoul(match[1]);
        while (body.size() < contentLength &&
               (bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0)
        {
            body.append(buffer, bytesRead);
        }
    }

    // --- Route the request ---
    if (method == "GET" && path == "/")
    {
        // Updated path to fetch index.html inside the frontend folder
        string htmlContent = readHtmlFile("frontend/index.html");

        // If file reading failed, update HTTP status
        string status = (htmlContent.find("500 Internal") != string::npos) ? "500 Internal Server Error" : "200 OK";
        sendResponse(clientSocket, status, "text/html", htmlContent);
    }
    else if (method == "POST" && path == "/dijkstra")
    {
        vector<int> nums = extractAllIntegers(body);

        if (nums.size() < 6)
        {
            sendResponse(clientSocket, "400 Bad Request", "application/json", R"({"found":false,"error":"malformed request"})");
            return;
        }

        int rows = nums[0];
        int cols = nums[1];
        pair<int, int> start = {nums[2], nums[3]};
        pair<int, int> end = {nums[4], nums[5]};

        vector<vector<bool>> isWall(rows, vector<bool>(cols, false));
        for (size_t i = 6; i + 1 < nums.size(); i += 2)
        {
            int r = nums[i];
            int c = nums[i + 1];
            if (r >= 0 && r < rows && c >= 0 && c < cols)
            {
                isWall[r][c] = true;
            }
        }

        DijkstraResult result = runDijkstra(rows, cols, start, end, isWall);

        ostringstream json;
        json << "{";
        json << "\"found\":" << (result.found ? "true" : "false") << ",";
        json << "\"path\":" << pairsToJsonArray(result.path) << ",";
        json << "\"visitedOrder\":" << pairsToJsonArray(result.visitedOrder);
        json << "}";

        sendResponse(clientSocket, "200 OK", "application/json", json.str());
    }
    else
    {
        sendResponse(clientSocket, "404 Not Found", "text/plain", "Not found");
    }

    close(clientSocket);
}

int main()
{
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0)
    {
        cerr << "Failed to create socket.\n";
        return 1;
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080);

    if (::bind(serverSocket, (sockaddr *)&address, sizeof(address)) < 0)
    {
        cerr << "Bind failed. Is port 8080 already in use?\n";
        return 1;
    }

    if (listen(serverSocket, 10) < 0)
    {
        cerr << "Listen failed.\n";
        return 1;
    }

    cout << "Server running. Open http://localhost:8080 in your browser.\n";
    cout << "Press Ctrl+C to stop.\n";

    while (true)
    {
        sockaddr_in clientAddress{};
        socklen_t clientLen = sizeof(clientAddress);
        int clientSocket = accept(serverSocket, (sockaddr *)&clientAddress, &clientLen);
        if (clientSocket < 0)
            continue;

        handleClient(clientSocket);
    }

    close(serverSocket);
    return 0;
}