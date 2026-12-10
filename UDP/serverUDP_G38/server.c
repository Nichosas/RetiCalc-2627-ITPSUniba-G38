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

#define PROTOPORT 48000
#define ECHOMAX 255
#define MAXCLIENT 32

struct sockaddr_in clientNoti[MAXCLIENT];
int numClientNoti = 0;
int prossimoClient = 0;

void ErrorHandler(char *errorMessage) {
	printf("%s", errorMessage);
}

void ClearWinSock() {
#if defined(WIN32) || defined(_WIN32)
	WSACleanup();
#endif
}

int clienteNoto(struct sockaddr_in *cad) {
	int i;
	for (i = 0; i < numClientNoti; i++) {
		if (clientNoti[i].sin_addr.s_addr == cad->sin_addr.s_addr
				&& clientNoti[i].sin_port == cad->sin_port)
			return 1;
	}
	return 0;
}

void aggiungiCliente(struct sockaddr_in *cad) {
	clientNoti[prossimoClient] = *cad;
	prossimoClient = (prossimoClient + 1) % MAXCLIENT;
	if (numClientNoti < MAXCLIENT)
		numClientNoti++;
}

void vocaliMaiuscole(char *s) {
	int i;
	for (i = 0; s[i] != '\0'; i++) {
		if (strchr("aeiou", s[i]) != NULL)
			s[i] = (char) toupper((unsigned char) s[i]);
	}
}

int main(int argc, char *argv[]) {
	int port = PROTOPORT;
	if (argc > 1) {
		port = atoi(argv[1]);
		if (port <= 0 || port > 65535) {
			printf("Numero di porta non valido: %s\n", argv[1]);
			return 0;
		}
	}

#if defined(WIN32) || defined(_WIN32)
	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
		ErrorHandler("Errore in WSAStartup().\n");
		return -1;
	}
#endif

	int sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (sock < 0) {
		ErrorHandler("Creazione della socket fallita.\n");
		ClearWinSock();
		return -1;
	}

	struct sockaddr_in sad;
	memset(&sad, 0, sizeof(sad));
	sad.sin_family = AF_INET;
	sad.sin_addr.s_addr = htonl(INADDR_ANY);
	sad.sin_port = htons(port);
	if (bind(sock, (struct sockaddr *) &sad, sizeof(sad)) < 0) {
		ErrorHandler("bind() fallita.\n");
		closesocket(sock);
		ClearWinSock();
		return -1;
	}

	struct sockaddr_in cad;
	addrlen_t cliAddrLen;
	char buffer[ECHOMAX];
	int recvMsgSize;
	int risposta;
	struct hostent *host;
	const char *nomeHost;

	printf("Server UDP in attesa di pacchetti sulla porta %d...\n", port);
	fflush(stdout);
	while (1) {
		cliAddrLen = sizeof(cad);
		recvMsgSize = recvfrom(sock, buffer, ECHOMAX - 1, 0, (struct sockaddr *) &cad, &cliAddrLen);
		if (recvMsgSize < 0) {
			ErrorHandler("recvfrom() fallita.\n");
			continue;
		}
		buffer[recvMsgSize] = '\0';

		if (!clienteNoto(&cad)) {
			host = gethostbyaddr((char *) &cad.sin_addr, 4, AF_INET);
			if (host != NULL)
				nomeHost = host->h_name;
			else
				nomeHost = inet_ntoa(cad.sin_addr);
			printf("%s ricevuto dal client con nomehost: %s\n", buffer, nomeHost);
			aggiungiCliente(&cad);
			strcpy(buffer, "OK");
		} else {
			printf("Stringa ricevuta: %s\n", buffer);
			vocaliMaiuscole(buffer);
			printf("Stringa inviata: %s\n", buffer);
		}
		fflush(stdout);

		risposta = (int) strlen(buffer);
		if (sendto(sock, buffer, risposta, 0, (struct sockaddr *) &cad, sizeof(cad)) != risposta)
			ErrorHandler("sendto() ha inviato un numero di byte diverso da quello atteso.\n");
	}

	closesocket(sock);
	ClearWinSock();
	return 0;
}
