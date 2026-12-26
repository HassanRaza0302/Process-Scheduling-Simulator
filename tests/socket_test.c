#include <stdio.h>
#include <string.h>

int main(void)
{
    char message[256];

    if (fgets(message, sizeof(message), stdin) == NULL) {
        fprintf(stderr, "Could not receive the request.\n");
        return 1;
    }

    if (strcmp(message, "{\"command\":\"start\"}\n") != 0) {
        fprintf(stderr, "Unexpected request.\n");
        return 1;
    }

    printf("{\"pid\":1,\"state\":\"Running\","
           "\"remaining\":4,\"time\":1}\n");

    if (fflush(stdout) == EOF) {
        fprintf(stderr, "Could not send the response.\n");
        return 1;
    }

    return 0;
}
