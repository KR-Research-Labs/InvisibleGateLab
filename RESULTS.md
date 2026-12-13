# Ergebnisse der Forschungsfassung 1.1

Alle Befunde betreffen synthetische Zustände. Die vollständige konfirmatorische Kampagne und Beobachtungsdaten realer Gesellschaften stehen aus.

## Reproduktion des Win32-Versuchs E
Der C17-Kern liefert für N=240, Seed 42 folgende Werte. Quelle ist results/presets.csv, Nummer 4.

| t | M extern | D | μ | B | V effektiv | P |
|---:|---:|---:|---:|---:|---:|---:|
|64|0|0,238462|0,095385|0,240123|0,126482|0|
|396|0|0,332705|0,133082|0,271789|0,003094|0|

Der Puls wirkt einschließlich t=35. Ab t=36 bleibt der endogene Pfad. Für E=0 und die vorliegenden Raten gilt D′=0,985 D + 0,005. Stationär wären D=1/3, μ=0,133333 und B=0,272 bei S=1. Der zweite Screenshot ist damit vereinbar. Der Abfall von P beginnt bereits während des Pulses. Daraus allein folgt keine eindeutige historische Ursache.

## Presetvergleich
results/control.csv enthält 540 Läufe mit jeweils fünf Messzeiten. Je Bedingung 30 Startwerte des Zufallsgenerators, t=120. Ausgewiesen ist der Anteil P-Mittelwert exakt null.

| Preset | Text | Text β=0 | ZIP | ZIP β=0 |
|---|---:|---:|---:|---:|
| A |30/30|0/30|0/30|0/30|
| F |30/30|0/30|0/30|0/30|
| V2 |30/30|30/30|30/30|30/30|

Bei allen übrigen Fällen dieser Tabelle lag P bei eins. Die A- und F-Vergleiche zwischen Versionen ändern mehrere Größen gleichzeitig. Bei V2 ist der direkte β-Term für den beobachteten Abfall entbehrlich. V2 enthält einen Puls. Die C++-Initialisierung verwendet std::mt19937 und std::normal_distribution, deren Stichproben je Standardbibliothek abweichen können.

## Design der getrennten Mechanismentests

58 Bedingungen je Seed, N=24 mit H05 zusätzlich N=48 und 96. Pro Lauf 160 Schritte. Drei Pilot-Seeds 101–103, anschließend je 30 Seeds 500–529 und 900–929. Siehe results/series und results/replication mit je 1.740 Läufen. Das sind Startzustandsvariationen. Bei eingefrorenen oder homogenen Komponenten sind viele Zielgrößen deterministisch. Wiederholungen solcher Größen liefern keine zusätzliche statistische Evidenz. contrasts.csv vergleicht den jeweiligen Endpunkt des Arms mit dem alphabetisch ersten Arm der Gruppe, deskriptiv mit gepaartem Bootstrap. Die Intervalle beschreiben nur die gezogenen Systeme. Keine präregistrierten p-Werte oder Kausalurteile. Maßgeblich für die Einstellungen ist analysis/campaign.py, Funktion cases.

### H01
V2 mit Q=0,2 und E=0,8 trennt P(0)=0,2 und 0,7 bis t=160 nahezu vollständig. Der lineare Kontrollfall V2-E läuft für beide Starts auf 0,2. Der erste Befund reproduziert die reduzierte kubische Struktur. Kollektive Emergenz bleibt offen.

### H02
Bei β=0,12 endet die V1-Referenz mit V=0,3 und 0,7 bei P=0, mit V=1 nahe 1. Die separate Maximierung in report.py zeichnet die analytische Grenze. Der feste β-Test ersetzt keine Fortsetzung des heterogenen Netzwerks.

### H03
Zwei Pulsübergänge mit M=0,4 statt 0 trennen die Endzustände 0 und nahezu 1. Die zeitliche Persistenz ist auf den beobachteten Horizont begrenzt.

### H04
Für vorgegebene Gruppen bei P=0 und 1 fällt der gruppenübergreifende Gewichtsanteil von 0,522 auf rund 0,000503. Die statische Kontrolle behält 0,522. Dies beschreibt Sortierung bei bereits getrennten Gruppen. Homophilie und Zerfall wurden zusammen variiert.

### H05
Bei konstanter Aufmerksamkeitseinstellung sinkt V von rund 0,5635 auf 0,3417 zwischen 24 und 96 Agenten. Bei Normierung bleibt V nahe 0,711. Die Gesamtinnovation vervierfacht sich. Dies ist ein vorhergesagter Skalierungseffekt.

### H06
Konstantes F=1, β=0,10 und Start P=0. Bei γ=0,10 bleibt P=0, bei γ=0,18 erreicht P=1. Die Förderung blieb eingeschaltet. Eine eigenständige Erholung nach Abschalten ist ungeklärt.

### H07
Bei gleichem Puls endet das System mit negativer KI-Kopplung bei P=0 und ohne diese bei P nahe 1. Die negative Komponente kann auch aus niedriger Exploration entstehen. Eine spezifische Erinnerung an den Puls ist damit nicht isoliert.

### H08
Zwei Zustände mit I=0,25 zu Beginn enden bei I nahe 0 und 0,25. Der Mittelwert allein bestimmt die Zukunft nicht. Eine gepaarte Erholungsanalyse mit zusätzlicher Störung bleibt offen.

### H09
Ohne M und KI ist bei β=0,2, ρ=0 ein Abfall auf P=0 möglich. Bei ρ=0,8 endet die Population nahe 1. Ein Nachweis einer Rückstellkraft nach Störung steht aus.

### H10
Bei P=0,1 und reinem V1-Wachstum liegen vor dem Clip 0,0784−M an. M=0,35 und 0,90 erzeugen verschiedene negative Werte und identische Nullwerte nach Projektion. Die übrigen Zustände sind eingefroren. Bei gleichem Seed stimmen alle gespeicherten Zustands-Hashes ab t=1 überein. Das ist ein konstruktiver Sonderfall.

### H11
Bei kollektivem P=0 gilt in V1 und V2 exakt P′=Π(γF−β−(1−β)μ). Wegen F≤1 und μ≥0 ist γ≤β hinreichend. Ist γ>β, liefern F=1 und μ=0 einen Gegenfall zur universellen Invarianz. Dies beweist keine Attraktivität. Bei β=0,14 und γ=0,140001 starten alle drei Varianten mit P′≈10⁻⁶. Nach 160 Schritten liegt V1 bei rund 5,56·10⁻⁶, χ=0,5 und V2 liegen bei eins. Die positiven KI-Zustände wurden konstant gehalten. Siehe results/H11.csv und results/H11.svg. In der linearen Kontrollvariante gilt der Satz nicht.
