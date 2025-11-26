#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
  #include <winsock2.h>
  #pragma comment(lib, "ws2_32.lib")
#else
  #include <unistd.h>
  #include <sys/socket.h>
  #include <netinet/in.h>
#endif

#define PORT 8080
#define BUFFER_SIZE 4096

// Very basic unsafe evaluator (demo only)
double simple_eval(const char *expr) {
    double result = 0;
    char operator;
    double num;

    sscanf(expr, "%lf", &result);

    const char *p = expr;
    while (*p) {
        if (*p == '+' || *p == '-' || *p == '*' || *p == '/') {
            operator = *p;
            sscanf(p + 1, "%lf", &num);

            switch (operator) {
                case '+': result += num; break;
                case '-': result -= num; break;
                case '*': result *= num; break;
                case '/': 
                    if (num != 0) result /= num;
                    else return 0;
                    break;
            }
        }
        p++;
    }
    return result;
}

void send_response(int client_fd, const char *body) {
    char response[BUFFER_SIZE];

    snprintf(response, BUFFER_SIZE,
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Content-Length: %lu\r\n"
        "\r\n"
        "%s",
        strlen(body),
        body
    );

    send(client_fd, response, strlen(response), 0);
}

void handle_request(int client_fd) {
    char buffer[BUFFER_SIZE];
    recv(client_fd, buffer, BUFFER_SIZE, 0);

    printf("Request:\n%s\n", buffer);

    if (strncmp(buffer, "GET /calculate?expr=", 21) == 0) {
        char expr[256];
        sscanf(buffer, "GET /calculate?expr=%255[^ ]", expr);

        double result = simple_eval(expr);

        char json[256];
        snprintf(json, sizeof(json),
            "{ \"expression\": \"%s\", \"result\": %lf }",
            expr, result
        );

        send_response(client_fd, json);
    } 
    else {
        send_response(client_fd, "{ \"message\": \"Invalid endpoint\" }");
    }
}

int main() {

#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);
#endif

    int server_fd, client_fd;
    struct sockaddr_in server_addr;
    int addr_len = sizeof(server_addr);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr));

    listen(server_fd, 5);

    printf("Server running at: http://localhost:%d\n", PORT);

    while (1) {
        client_fd = accept(server_fd, (struct sockaddr *)&server_addr, &addr_len);
        handle_request(client_fd);

#ifdef _WIN32
        closesocket(client_fd);
#else
        close(client_fd);
#endif
    }

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}
