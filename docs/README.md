# Dokumentenstand und offene Punkte

## Quelle und Rangfolge

Für die Umsetzung gilt gemäß Umsetzungsspezifikat die Rangfolge Lastenheft vor Pflichtenheft vor Umsetzungsspezifikat. Die hier abgelegten PDF-Dateien sind die unveränderten Ausgangsdokumente.

## Festgestellte Abweichungen

- Das hochgeladene Lastenheft trägt die Version 2.1. Pflichtenheft und Umsetzungsspezifikat verweisen auf ein Lastenheft der Version 2.2, das nicht hochgeladen wurde.
- FA-505 und FA-601 werden in Pflichtenheft und Umsetzungsspezifikat behandelt, fehlen aber in der hochgeladenen Fassung 2.1.
- Diese Abweichungen werden nicht stillschweigend durch eine neue Anforderungsfassung ersetzt. Die technischen Festlegungen aus Pflichtenheft und Umsetzungsspezifikat bleiben für die Umsetzung maßgeblich, soweit sie der hochgeladenen Fassung nicht widersprechen.

## Offene Punkte aus dem Umsetzungsspezifikat

- OP-01: Installertechnologie für WP-11.
- OP-02: Feintuning der Vorschlagsregel für einen neuen Endtermin bei FA-311. Die dokumentierte Regel mit einem Puffer von fünf Arbeitstagen ist in WP-04 implementiert und getestet; eine fachliche Abweichung oder Feinjustierung ist weiterhin freigabepflichtig.
- OP-03: Feiertagspflege. Die manuelle Pflege über Dialog D5 ist in WP-10 umgesetzt und kann für das laufende und die Folgejahre verwendet werden; ein zusätzlicher Import ist nicht implementiert.

## Ergänzend festgestellte technische Begrenzung

- Die Dokumente definieren keinen endlichen Planungshorizont. Die Engine verwendet standardmäßig 3660 Tage pro Berechnung; der Wert ist Teil von `PlanningRequest` und in Tests gezielt begrenzbar. Eine fachlich abweichende Begrenzung bleibt zu klären.
