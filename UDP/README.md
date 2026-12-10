# Consegna UDP - Gruppo G38

**Sistema operativo in uso:** Windows 11 (64 bit)

Il codice è portabile (Windows con Winsock / Unix) tramite `#if defined(WIN32) || defined(_WIN32)`.

## Progetti

- `clientUDP_G38/client.c`: client UDP
- `serverUDP_G38/server.c`: server UDP

## Protocollo

1. Il client legge da tastiera il nome dell'host e la porta del server e risolve il nome con `gethostbyname()`.
2. Il client invia il messaggio iniziale `Ciao server`.
3. Il server stampa `Ciao server ricevuto dal client con nomehost: <nome>`, ottenendo il nome del client con `gethostbyaddr()`, e risponde `OK`.
4. Il client stampa `OK`.
5. Il client legge una stringa alfanumerica e la invia al server.
6. Il server converte in maiuscolo le vocali della stringa e la rinvia allo stesso client.
7. Il client stampa la stringa ricevuta e le vocali maiuscole che contiene.
8. Il client ripete dal punto 5 finché l'utente non inserisce la stringa vuota, poi termina.
9. Il server resta in attesa di altri pacchetti.

UDP non ha connessione: per distinguere il messaggio iniziale dalle stringhe successive, il server memorizza
l'indirizzo (IP e porta) dei client che lo hanno già contattato. Il primo pacchetto da un indirizzo nuovo è il
messaggio iniziale e riceve `OK`; i pacchetti successivi dallo stesso indirizzo sono stringhe da elaborare.

## Compilazione (MinGW su Windows)

Nel progetto Eclipse aggiungere la libreria `ws2_32` al linker, oppure da riga di comando:

```
gcc -o server serverUDP_G38/server.c -lws2_32
gcc -o client clientUDP_G38/client.c -lws2_32
```

Il server usa la porta 48000 di default, oppure quella passata come argomento.
