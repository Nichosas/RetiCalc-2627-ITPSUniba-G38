#if defined(WIN32) || defined(_WIN32)
#include <winsock.h>
typedef int addrlen_t;
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#define closesocket close
typedef socklen_t addrlen_t;
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define ECHOMAX 255
#define MSG_INIZIALE "Ciao server"

void ErrorHandler(char *errorMessage) {
	printf("%s", errorMessage);
}

void ClearWinSock() {
#if defined(WIN32) || defined(_WIN32)
	WSACleanup();
#endif
}

void clearInput() {
	int c;
	while ((c = getchar()) != '\n' && c != EOF)
		;
}

int alfanumerica(const char *s) {
	int i;
	for (i = 0; s[i] != '\0'; i++) {
		if (!isalnum((unsigned char) s[i]))
			return 0;
	}
	return 1;
}

int inviaStringa(int sock, const char *s, struct sockaddr_in *sad) {
	int len = (int) strlen(s);
	if (sendto(sock, s, len, 0, (struct sockaddr *) sad, sizeof(*sad)) != len) {
		ErrorHandler("sendto() ha inviato un numero di byte diverso da quello atteso.\n");
		return -1;
	}
	return 0;
}

int riceviStringa(int sock, char *buffer, struct sockaddr_in *sad) {
	struct sockaddr_in fromAddr;
	addrlen_t fromSize;
	int respStringLen;
	while (1) {
		fromSize = sizeof(fromAddr);
		respStringLen = recvfrom(sock, buffer, ECHOMAX - 1, 0, (struct sockaddr *) &fromAddr, &fromSize);
		if (respStringLen < 0) {
			ErrorHandler("recvfrom() fallita.\n");
			return -1;
		}
		if (fromAddr.sin_addr.s_addr == sad->sin_addr.s_addr && fromAddr.sin_port == sad->sin_port)
			break;
		ErrorHandler("Ricevuto un pacchetto da una sorgente sconosciuta, ignorato.\n");
	}
	buffer[respStringLen] = '\0';
	return 0;
}

int main(void) {
	char nomeHost[256];
	int port;

	printf("Inserisci il nome dell'host del server: ");
	if (scanf("%255s", nomeHost) != 1)
		return -1;
	printf("Inserisci il numero di porta del server: ");
	while (scanf("%d", &port) != 1 || port <= 0 || port > 65535) {
		if (feof(stdin))
			return -1;
		clearInput();
		printf("Numero di porta non valido, riprova: ");
	}
	clearInput();

#if defined(WIN32) || defined(_WIN32)
	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
		printf("Errore in WSAStartup().\n");
		return -1;
	}
#endif

	struct hostent *host = gethostbyname(nomeHost);
	if (host == NULL) {
		printf("Risoluzione del nome %s fallita.\n", nomeHost);
		ClearWinSock();
		return -1;
	}
	struct in_addr *ina = (struct in_addr *) host->h_addr_list[0];

	int sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (sock < 0) {
		ErrorHandler("Creazione della socket fallita.\n");
		ClearWinSock();
		return -1;
	}

	struct sockaddr_in sad;
	memset(&sad, 0, sizeof(sad));
	sad.sin_family = AF_INET;
	sad.sin_addr = *ina;
	sad.sin_port = htons(port);

	char buffer[ECHOMAX];
	if (inviaStringa(sock, MSG_INIZIALE, &sad) < 0 || riceviStringa(sock, buffer, &sad) < 0) {
		closesocket(sock);
		ClearWinSock();
		return -1;
	}
	printf("%s\n", buffer);

	char stringa[ECHOMAX];
	size_t len;
	int i, trovate;
	while (1) {
		printf("Inserisci una stringa alfanumerica (invio per terminare): ");
		if (fgets(stringa, ECHOMAX, stdin) == NULL)
			break;
		len = strlen(stringa);
		if (len > 0 && stringa[len - 1] == '\n') {
			stringa[len - 1] = '\0';
		} else if (!feof(stdin)) {
			clearInput();
			printf("Stringa troppo lunga (massimo %d caratteri).\n", ECHOMAX - 2);
			continue;
		}
		if (stringa[0] == '\0')
			break;
		if (!alfanumerica(stringa)) {
			printf("La stringa deve contenere solo lettere e cifre.\n");
			continue;
		}

		if (inviaStringa(sock, stringa, &sad) < 0 || riceviStringa(sock, buffer, &sad) < 0)
			break;

		printf("Stringa ricevuta dal server: %s\n", buffer);
		printf("Vocali maiuscole ricevute:");
		trovate = 0;
		for (i = 0; buffer[i] != '\0'; i++) {
			if (strchr("AEIOU", buffer[i]) != NULL) {
				printf(" %c", buffer[i]);
				trovate = 1;
			}
		}
		if (!trovate)
			printf(" nessuna");
		printf("\n");
	}

	closesocket(sock);
	ClearWinSock();
	printf("Client terminato.\n");
	return 0;
}
