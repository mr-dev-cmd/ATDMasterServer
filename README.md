# ATD Master Server

Ein früher Prototyp eines RakNet-Masterservers für Airline Tycoon Deluxe. Er
verwaltet Spielräume und Anmeldungen, bietet NAT-Punchthrough/UDP-Proxy-Dienste
an und stellt einige Statusdaten über eine kleine HTTP-API bereit. Das
Spielgeschehen selbst wird nicht vom Masterserver ausgeführt.

## Dienste und Ports

| Dienst | Port | Zweck |
| --- | ---: | --- |
| RakNet Server Browser | UDP 61013 | Spieler anmelden und Räume verwalten |
| NAT Punchthrough/Koordinator | UDP 61013 | RakNet NAT- und UDP-Proxy-Koordination |
| UDP Proxy-Steuerung | UDP 61014 | Anmeldung des Proxy-Dienstes beim Koordinator |
| UDP Relay-Sockets | UDP 62000–62063 | Fester Portbereich für weitergeleitete Spielpakete |
| HTTP API | TCP 8000 | Statusdaten für Browser/Monitoring abfragen |

Der HTTP-Server lauscht derzeit auf `0.0.0.0:8000`.

## HTTP-Endpunkte

| Pfad | Inhalt |
| --- | --- |
| `/api/v1/nat/users` | Zahl der NAT-Punchthrough-Nutzer |
| `/api/v1/browser/users` | Nutzer, die bereits in einem Raum sind |
| `/api/v1/browser/rooms` | Räume und deren Mitglieder |
| `/api/v1/browser/history/rooms` | Zähler erfolgreicher Raumerstellungen seit Programmstart |
| `/api/v1/browser/history/users` | Zähler erfolgreicher Anmeldungen seit Programmstart |

Beispiel: `http://localhost:8000/api/v1/browser/rooms`

Es gibt aktuell keine HTML-Webseite; die WebView-Komponente ist ausschließlich
ein HTTP-Endpunkt für Statusdaten.

Für Verbindungen aus dem Internet müssen UDP 61013, UDP 61014 und UDP
62000–62063 an den Server weitergeleitet und in der Firewall freigegeben sein.
TCP 8000 ist nur für externen Zugriff auf die Status-API erforderlich.
Der Prozess muss außerdem die Umgebungsvariable `ATD_UDP_PROXY_PUBLIC_IP` auf
die von den Clients erreichbare Adresse des Servers setzen (öffentliche IP bei
Internet-Clients, LAN-IP bei rein lokalen Clients). Ohne diese Angabe kann der
Koordinator bei einer Loopback-Anmeldung `127.0.0.1` als Relay-Adresse melden.

## Entwicklungsstand

Das Projekt ist ein unfertiges Gerüst. RakNet und Mongoose liegen als
eingebundene Quelltexte unter `libs/`. Die Projektdateien für CMake und Visual
Studio befinden sich im Projektverzeichnis. Netzwerkablauf, Fehlerbehandlung,
API-Ausgabe und Produktionskonfiguration benötigen weitere Arbeit.
