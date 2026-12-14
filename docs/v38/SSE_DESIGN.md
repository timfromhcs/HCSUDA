# V38-003 SSE-Transport — Ist, Teilfix und Rest-Design

## Ist-Zustand (vor V38)
`handleRequest` baut die komplette SSE-Antwort als String mit `Content-Length`;
der Socket-Sender in `tools/hcsbridge-rest/main.cpp` schreibt sie in einem Stück.
Für den Client (Fetch-Reader in der Studio-UI) ist das erst nach vollständiger
Generierung lesbar — also kein echtes Streaming.

## In V38 implementiert (Teilfix, ehrlich benannt)
`sendAnswer()` im Socket-Sender rahmt `text/event-stream`-Antworten jetzt als
**HTTP Chunked Transfer Encoding** (ein Chunk pro SSE-Event, `Cache-Control: no-cache`),
gemessen live: `Transfer-Encoding: chunked`, 15 Events vom Client gelesen
(`docs/v38/sse_probe.py`). Die **Generierung** bleibt serverseitig gepuffert
(Handler baut den String fertig, bevor gesendet wird) — Framing ist echt, Live-Erzeugung nicht.

## Rest-Design (Folgeschritt, eigener Umbau)
1. `handleRequest` um eine optionale Sink-API erweitern:
   `using EventSink = std::function<void(std::string_view)>` — der Agent-Handler ruft
   pro Event den Sink statt in einen String zu schreiben.
2. Socket-Schicht: bei gesetztem Sink sofort Header + Chunk pro Event schreiben
   (echtes Live-Verhalten, Fortschritt sichtbar, Abbruch per Disconnect erkennbar).
3. Tests: `test_rest_framing.py` (Chunked-Parsing) + Zeitmarken-Test (erstes Event
   vor Handler-Ende messbar), Studio-Client unverändert (Fetch-Reader kann beides).
Risiko: Signaturänderung berührt alle `handleRequest`-Aufrufer (Tests inkl.) —
daher als eigener, test-getriebener Schritt nach V38 geführt, nicht in diesem Zyklus erzwungen.
