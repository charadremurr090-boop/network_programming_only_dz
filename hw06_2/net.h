/* net.h - сокеты для Windows (Winsock) и Linux */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
  #include <winsock2.h>
  typedef SOCKET sock_t;
  #define sock_close closesocket
  static void net_init(void) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); SetConsoleOutputCP(CP_UTF8); }
  static void sleep_ms(int ms) { Sleep(ms); }
#else
  #include <sys/socket.h>
  #include <sys/select.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  typedef int sock_t;
  #define sock_close close
  static void net_init(void) {}
  static void sleep_ms(int ms) { usleep(ms * 1000); }
#endif
#define PORT 7000
