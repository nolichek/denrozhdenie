// server.cpp - HTTP-сервер для Windows. Компиляция: g++ -std=c++11 server.cpp -o server.exe -lws2_32
#define WIN32_LEAN_AND_MEAN

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

const int PORT = 8080;
const int BUFFER_SIZE = 4096;
volatile bool g_running = true;
SOCKET g_serverSocket = INVALID_SOCKET;

BOOL WINAPI consoleHandler(DWORD signal) {
  if (signal == CTRL_C_EVENT || signal == CTRL_CLOSE_EVENT || signal == CTRL_BREAK_EVENT) {
    g_running = false;

    if (g_serverSocket != INVALID_SOCKET) {
      closesocket(g_serverSocket);
      g_serverSocket = INVALID_SOCKET;
    }

    return TRUE;
  }

  return FALSE;
}

void closeClient(SOCKET clientSocket) {
  closesocket(clientSocket);
}

std::string getExecutableDirectory() {
  char path[MAX_PATH];
  DWORD length = GetModuleFileNameA(NULL, path, MAX_PATH);

  if (length == 0 || length == MAX_PATH) {
    return ".";
  }

  std::string fullPath(path, length);
  std::string::size_type slashPosition = fullPath.find_last_of("\\/");

  if (slashPosition == std::string::npos) {
    return ".";
  }

  return fullPath.substr(0, slashPosition);
}

bool sendAll(SOCKET clientSocket, const std::string& data) {
  size_t totalSent = 0;

  while (totalSent < data.size()) {
    int sent = send(clientSocket, data.c_str() + totalSent,
                    static_cast<int>(data.size() - totalSent), 0);

    if (sent == SOCKET_ERROR || sent == 0) {
      return false;
    }

    totalSent += static_cast<size_t>(sent);
  }

  return true;
}

bool readFile(const std::string& filename, std::string& content) {
  std::string fullPath = getExecutableDirectory() + "\\" + filename;
  std::ifstream file(fullPath.c_str(), std::ios::in | std::ios::binary);

  if (!file) {
    return false;
  }

  std::ostringstream stream;
  stream << file.rdbuf();
  content = stream.str();
  return true;
}

std::string getContentType(const std::string& urlPath) {
  if (urlPath == "/style.css") {
    return "text/css; charset=utf-8";
  }

  if (urlPath == "/script.js") {
    return "application/javascript; charset=utf-8";
  }

  return "text/html; charset=utf-8";
}

std::string getFileNameFromUrl(const std::string& urlPath) {
  if (urlPath == "/" || urlPath == "/index.html") {
    return "index.html";
  }

  if (urlPath == "/style.css") {
    return "style.css";
  }

  if (urlPath == "/script.js") {
    return "script.js";
  }

  return "";
}

std::string makeResponse(int statusCode, const std::string& statusText,
                         const std::string& contentType, const std::string& body) {
  std::ostringstream response;
  response << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n";
  response << "Content-Type: " << contentType << "\r\n";
  response << "Content-Length: " << body.size() << "\r\n";
  response << "Connection: close\r\n";

  if (statusCode == 405) {
    response << "Allow: GET\r\n";
  }

  response << "\r\n";
  response << body;
  return response.str();
}

std::string receiveRequest(SOCKET clientSocket) {
  char buffer[BUFFER_SIZE];
  std::string request;

  while (request.find("\r\n\r\n") == std::string::npos && request.size() < 8192) {
    int bytesReceived = recv(clientSocket, buffer, BUFFER_SIZE, 0);

    if (bytesReceived == SOCKET_ERROR || bytesReceived == 0) {
      break;
    }

    request.append(buffer, bytesReceived);
  }

  return request;
}

void handleClient(SOCKET clientSocket) {
  std::string request = receiveRequest(clientSocket);

  if (request.empty()) {
    closeClient(clientSocket);
    return;
  }

  std::istringstream requestStream(request);
  std::string method;
  std::string urlPath;
  std::string httpVersion;
  requestStream >> method >> urlPath >> httpVersion;

  if (method != "GET") {
    std::string body = "405 Method Not Allowed\n";
    sendAll(clientSocket, makeResponse(405, "Method Not Allowed",
                                       "text/plain; charset=utf-8", body));
    closeClient(clientSocket);
    return;
  }

  std::string::size_type queryPosition = urlPath.find('?');
  if (queryPosition != std::string::npos) {
    urlPath = urlPath.substr(0, queryPosition);
  }

  std::string filename = getFileNameFromUrl(urlPath);
  if (filename.empty()) {
    std::string body = "404 Not Found\n";
    sendAll(clientSocket, makeResponse(404, "Not Found",
                                       "text/plain; charset=utf-8", body));
    closeClient(clientSocket);
    return;
  }

  std::string content;
  if (!readFile(filename, content)) {
    std::string body = "404 Not Found\n";
    sendAll(clientSocket, makeResponse(404, "Not Found",
                                       "text/plain; charset=utf-8", body));
    closeClient(clientSocket);
    return;
  }

  sendAll(clientSocket, makeResponse(200, "OK", getContentType(urlPath), content));
  closeClient(clientSocket);
}

int main() {
  SetConsoleCtrlHandler(consoleHandler, TRUE);

  WSADATA wsaData;
  int startupResult = WSAStartup(MAKEWORD(2, 2), &wsaData);

  if (startupResult != 0) {
    std::cerr << "WSAStartup failed: " << startupResult << std::endl;
    return EXIT_FAILURE;
  }

  g_serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (g_serverSocket == INVALID_SOCKET) {
    std::cerr << "Socket creation failed: " << WSAGetLastError() << std::endl;
    WSACleanup();
    return EXIT_FAILURE;
  }

  BOOL reuseAddress = TRUE;
  setsockopt(g_serverSocket, SOL_SOCKET, SO_REUSEADDR,
             reinterpret_cast<const char*>(&reuseAddress), sizeof(reuseAddress));

  sockaddr_in serverAddress;
  ZeroMemory(&serverAddress, sizeof(serverAddress));
  serverAddress.sin_family = AF_INET;
  serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);
  serverAddress.sin_port = htons(PORT);

  if (bind(g_serverSocket, reinterpret_cast<sockaddr*>(&serverAddress),
           sizeof(serverAddress)) == SOCKET_ERROR) {
    std::cerr << "Bind failed: " << WSAGetLastError() << std::endl;
    closesocket(g_serverSocket);
    WSACleanup();
    return EXIT_FAILURE;
  }

  if (listen(g_serverSocket, SOMAXCONN) == SOCKET_ERROR) {
    std::cerr << "Listen failed: " << WSAGetLastError() << std::endl;
    closesocket(g_serverSocket);
    WSACleanup();
    return EXIT_FAILURE;
  }

  std::cout << "Server started: http://localhost:" << PORT << std::endl;
  std::cout << "Files directory: " << getExecutableDirectory() << std::endl;

  while (g_running) {
    sockaddr_in clientAddress;
    int clientAddressSize = sizeof(clientAddress);

    SOCKET clientSocket = accept(g_serverSocket,
                                 reinterpret_cast<sockaddr*>(&clientAddress),
                                 &clientAddressSize);

    if (clientSocket == INVALID_SOCKET) {
      if (!g_running) {
        break;
      }

      std::cerr << "Accept failed: " << WSAGetLastError() << std::endl;
      continue;
    }

    handleClient(clientSocket);
  }

  if (g_serverSocket != INVALID_SOCKET) {
    closesocket(g_serverSocket);
  }

  WSACleanup();
  return EXIT_SUCCESS;
}
