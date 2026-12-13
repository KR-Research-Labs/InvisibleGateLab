# Codex-Ziel – Gesellschaftlich realisiertes Innovationspotenzial in C/OpenCL

Implementiere das unten spezifizierte dynamische Modell vollständig, prüfe die Implementierung gegen unabhängige analytische und numerische Referenzen und untersuche H01 bis H11 ergebnisoffen. Arbeite im aktuellen Projekt selbstständig bis zur reproduzierbaren Auswertung. Ein Plan, ein lauffähiger Kernel oder elf grüne Funktionstests erfüllen das Ziel jeweils allein noch nicht. Schreibe den Abschlussbericht auf Deutsch.

## 1. Auftrag und Beweisstandard

Lies zuerst AGENTS.md, README, lokale Modellquellen und vorhandene Tests. Erhalte fremde Änderungen. Lege bei leerem Arbeitsverzeichnis ein eigenständiges CMake-Projekt an. Dokumentiere in MODEL.md jede Gleichung mit Symbol, Bedeutung, Wertebereich, Zeitebene, C-Funktion, Kernel und Test. Wenn eine ausdrücklich als Original gekennzeichnete neuere Mastergleichung vorliegt, gleiche sie termweise ab und dokumentiere Abweichungen vor dem ersten Lauf. Ohne weitere Vorlage gilt die folgende ausführbare Spezifikation. Keine stillen Modelländerungen zur Verbesserung von Ergebnissen.

Trenne vier Fragen.

1. Rechnet der Code die spezifizierte Abbildung korrekt?
2. Welche Aussagen folgen mathematisch bereits aus den Annahmen?
3. Welche zusätzlichen Phänomene entstehen in der vollständigen Simulation und in welchem Parametergebiet?
4. Welche Aussagen tragen unabhängige Beobachtungsdaten?

V1 bezeichnet die explizite kubische Dynamik, V2 die Lernregel ohne explizite kubische Schwelle. V3 ist die empirische Kalibrierungs- und Validierungsebene. Ein synthetischer Befund ist eine Aussage über das Modell. Keine Kausalbehauptung über reale Gesellschaften ohne geeignete Daten und Identifikationsstrategie. Verändere keine Parameter, bis ein gewünschtes Ergebnis erscheint. Eine sauber dokumentierte Widerlegung ist ein erfolgreiches Projektergebnis.

## 2. Verbindliche Rechenvorschrift

Diskrete Zeit t ab 0. Für N ≥ 1 Agenten bestehen acht Vektoren C, K, A, E, P, V, F, G sowie ein gerichtetes dichtes W. F steht für Φ⁺, G für Φ⁻. W_ij ist der Einfluss von j auf i. Alle Zustände liegen in [0,1], W_ii = 0. Gespeicherte Dimension N²+8N, freie Koordinaten N²+7N bei festgesetzter Diagonale. Zeit, Parameter und Interventionsplan sind separat. Bei zeitabhängiger Steuerung ist das System ohne zusätzliche Uhr nicht autonom.

Rechts steht immer der Zustand zur Zeit t. Ein Strich bezeichnet t+1. Π(x) = min(1,max(0,x)). Prüfe vor Projektion auf NaN und Inf. Multipliziere explizit, verwende keine implizite Aktualisierung innerhalb eines Schrittes. Gleichungen in mathematischer Kurznotation, Summen über alle Agenten.

~~~text
m_i = M_i(t) · 1{t ≤ T_ext}
μ_i = Π(m_i + δ_M G_i)
Q_i = C_i K_i A_i E_i
I_i = Q_i P_i
𝓘   = Σ_i I_i / N
Ṽ_i = Π(V_i + γ_V F_i)
D_i = ε + Σ_j W_ij
L_i = Σ_j W_ij Ṽ_j K_j / D_i
O_i = Σ_j W_ij P_j (1 − λ_V + λ_V Ṽ_j Q_j) / D_i
S_i = 1 − O_i
θ_i = θ₀ + η S_i
B_i = 1 − (1 − μ_i)(1 − β_S S_i)
ΔQ_i = Q_i − κ_fail E_i (1 − Q_i)

C_i' = Π(C_i + α_C E_i A_i (1 − C_i) − δ_C C_i (1 − E_i) + γ_C F_i)
K_i' = Π(K_i + (1 − K_i)(κ_K E_i A_i + α_K L_i) − δ_K K_i + γ_K F_i)
A_i' = Π(A_i + α_A I_i (1 − A_i) − δ_A μ_i A_i + γ_A F_i)
E_i' = Π(E_i + α_E P_i (1 − E_i) − β_E E_i B_i + γ_E F_i − δ_E G_i)

U_i = r_i P_i (1 − P_i)(P_i − θ_i)
R_i = P_i (1 − P_i) [α_P ΔQ_i + ρ_P (O_i − τ_i P_i)]
P_i' = Π(P_i + χ_kub U_i + (1 − χ_kub) R_i + γ_P F_i − B_i)

V_i' = Π((1 − δ_V)V_i
          + α_V (1 − μ_i)(1 − V_i) I_i / (1 + ψ_V Σ_k I_k) + γ_V F_i)
W_ij' = (1 − 1{i=j}) Π((1 − δ_W)W_ij
          + (1 − σ_W μ_i)(1 − W_ij)
            (α_hom (1 − |P_i − P_j|) + α_att Ṽ_j I_j))
F_i' = Π((1 − δ_F)F_i + α_F A_i E_i (1 − μ_i)(1 − F_i))
G_i' = Π((1 − δ_G)G_i + α_G (ω_M m_i + ω_E (1 − E_i))(1 − G_i))

𝓘(t+1) = Σ_i C_i' K_i' A_i' E_i' P_i' / N
~~~

Verwende χ_kub=1 für V1 und 0 für V2. Prüfe Zwischenwerte. Als explizite Auslegung der kompakten Schreibweise gilt hier O_i=1−S_i und der gemeinsame Term γ_P F_i−B_i steht außerhalb der Mischung. Prüfe dies besonders gegen eine vorhandene Originalformel. γ_V tritt sowohl in der unmittelbaren als auch in der gespeicherten Sichtbarkeit auf. Erhalte beide Wege, prüfe sie separat durch Ablation. Der Nenner der Aufmerksamkeit enthält eine Summe, der Berichtswert einen Mittelwert. Ersetze beides niemals stillschweigend durcheinander.

ε > 0. Bei isolierten Knoten gilt L=O=0 und S=1. Prüfe ε relativ zur Zeilensumme. χ_kub, λ_V, β_S, σ_W und M in [0,1]. Lege nichtnegative Raten und zulässige Intervalle aller Parameter samt Einheiten pro Schritt in einem Schema fest. θ und ΔQ nicht zusätzlich projizieren. Dokumentiere Parameter außerhalb des wahrscheinlichkeitstheoretischen Bereichs. Unterstütze heterogene r_i, τ_i und zeitlich sowie räumlich begrenzte Eingriffe. M=0 muss auch bei t=0 möglich sein. Ein Puls ab t=0 bis einschließlich T_ext hat T_ext+1 Schritte. Nach Ende bleibt die endogene Dynamik erhalten.

## 3. Technische Umsetzung

- Zielplattform Windows 11 x64, MSVC 2022, C17, CMake, Ninja, PowerShell 7, AMD gfx90c mit ungefähr 4 GB GPU-Speicher und 16 GB RAM. Ergänze einen portablen Build für GCC oder Clang. OpenCL C 1.2 als Basispfad. Simulation und Win32-Oberfläche ohne Python. Für unabhängige Referenz, Orchestrierung, Statistik und Berichte ist Python 3.12 vorgesehen. C++20 nur für UI, Adapter und Verifier. Eigener Code mit hohen Warnstufen und Warnungen als Fehler. Prüfe Debug und Release.
- Nutze den gemeinsamen C17/OpenCL-Rechenweg und prüfe ihn gegen eine unabhängig formulierte NumPy-FP64-Referenz. Implementiere OpenCL-FP32 und bei tatsächlicher Geräteunterstützung FP64. Frage Geräte, Treiberversion, Speicher, maximale Einzelallokation, lokale Ressourcen und Workgroup-Grenzen ab. Explizit angefordertes GPU-Backend darf niemals unbemerkt auf CPU wechseln. Ohne OpenCL muss die CPU-Kampagne funktionieren.
- Verwende Structure of Arrays, zwei Zeitpuffer, residente Zustände und deterministische Reduktionen. Pipeline je Schritt mit expliziten Datenabhängigkeiten für Q/I/μ/Ṽ, globale Summe, Zeilenreduktionen, Vektorupdates und Kantenupdates aus alten Zuständen, neue Messwerte und Puffertausch. Keine unkoordinierten globalen Schreibzugriffe, kein Fast-Math im Referenzmodus. Behandle Restgruppen und Barrieren korrekt.
- Vorab Speicherbedarf inklusive 2·N²·sizeof(real) für W, Vektoren, temporärer Puffer und Treiberreserve mit geprüfter Größenarithmetik kalkulieren. Bei Bedarf exakte Kachelung mit unverändertem Altzustand. Ein anfänglich fehlender Kontakt kann entstehen. Statisches CSR mit ignorierten Nullkanten verändert das Modell. Näherungen separat kennzeichnen und gegen dichtes W prüfen.
- Erzeuge Initialzustände und Eingriffe reproduzierbar mit dokumentiertem PRNG und getrennten Zufallsströmen. Verwende identische Eingangsdaten für gepaarte Varianten. Keine zusätzliche Dynamik durch Zufallsrauschen im Basismodell. Speichere vollständige Checkpoints inklusive W, t, Parametern, Eingriffsplan und RNG-Zustand mit Versionskennung und Prüfsumme. Teste Wiederaufnahme gegen ununterbrochenen Lauf.
- Implementiere eine CLI mit devices, validate, simulate, sweep, analyze, report, replay und resume. Liefere vollständige Konfigurationen, Hilfe, Eingabeprüfung und eindeutige Exitcodes. Schreibe maschinenlesbare Run-Manifeste mit Git-Stand oder Quellhash, Buildflags, Gerät, Präzision, Seed, Konfigurationshash, Laufzeit, Fehlerstatus und Prüfsummen. Behalte fehlgeschlagene Läufe im Register. Keine Überschreibung früherer Ergebnisse.
- Erzeuge Kennzahlen und ausgewählte Zeitreihen direkt in C. Speichere vollständige Matrizen nur für definierte Zeitpunkte und Replays. Miss Kernelzeit, Transfers, End-to-End-Zeit, Agentenschritte/s, Kantenupdates/s und Speicherverbrauch nach Warm-up. Vergleiche gleiche Probleme und Präzision.

## 4. Analytische Referenzen vor der Hauptkampagne

### A – Kritische Belastung und Sichtbarkeit

Fixiere im homogenen Test Q, Ṽ und identische Zeilensumme d. Setze F=G=m=0, P_i=x, χ=1. Dann a=d/(d+ε)·(1−λ_V+λ_V Ṽ Q), O=ax. Für die unprojizierte Änderung gilt

~~~text
g(x) = r x(1−x)((1+ηa)x−θ₀−η) − β_S(1−ax)
β_krit(a) = max über 0≤x≤1 von r x(1−x)((1+ηa)x−θ₀−η)/(1−ax), a<1.
~~~

Bestimme stationäre Kandidaten, Randwerte und zulässigen β-Bereich. Ein innerer Sattel-Knoten verlangt g=g'=0 und Nichtentartung. Prüfe die diskrete Stabilität |1+g'|<1, Randprojektion, mögliche Perioden und den Sonderfall a=1 separat. Bestätige mit unabhängiger Nullstellensuche und Fortsetzung in beiden Richtungen. Ein langsamer transienter Verlauf ist kein Fixpunkt.

### B – Lernen ohne kubischen Term

Für χ=0, eingefrorene übrige Zustände und F=G=m=0 gilt x′=Π(x+x(1−x)(u+vx)−β_S(1−ax)), u=α_P ΔQ und v=ρ_P(a−τ). Im älteren Entwurf fehlte der Vorfaktor x(1−x). Die additive Begrenzung bleibt außerhalb. Bei β_S=0, v>0 und −v<u<0 ist x_c=−u/v. Prüfe Multiplikatoren 1+u, 1−u−v, 1+v x_c(1−x_c) und Randprojektion. Verbindlicher Prüffall Q=0,2, E=0,8, κ_fail=0,625, α_P=ρ_P=a=1, τ=0,4 gibt u=−0,2, v=0,6, x_c=1/3, f(0,2)=0,1872 und f(0,7)=0,7462. Prüfe Grenzfälle, isolierte Agenten und V2-E. Das Auftreten der kubischen Form allein ist kein Nachweis kollektiver Emergenz.

Für die Homotopie nutze U=−χr(θ₀+η)+(1−χ)u und R=χr(1+ηa)+(1−χ)v. Die Drift lautet x(1−x)(U+Rx)−β_S(1−ax). Prüfe die Fälle R=0, R<0 und β_S>0 separat. Für V1 und a=1 gilt β_krit=r(1−θ₀), bei a<1 erfordert ein positiver Zweig θ₀+η(1−a)<1. Für feste Innovation I>0, homogene Sichtbarkeit, δ_V>0 ohne KI und Puls ist V*=α_V I/[δ_V(1+ψ_V NI)+α_V I]. Prüfe feste und populationsnormierte Aufmerksamkeit.

### C – Beobachtbarkeit und Informationsverlust

Definiere Abbildungen von Anfangszustand und Eingriffshistorie auf Vollzustand, Teilbeobachtungen und Makrowert. Unterscheide strukturelle Mehrdeutigkeit, praktische Schätzunsicherheit und fehlende Messgrößen. Eine Kollision im Mittelwert ist kein Beweis für identische Vollzustände. Gleiche vollständige Zustände mit identischen zukünftigen Regeln und Eingaben müssen identische Zukunft erzeugen. Kontrolliere dies per Replay.

## 5. Prüfplan für elf Hypothesen

Vor der Hauptkampagne für jede Hypothese eine Zeile in PREREGISTRATION.md und im maschinenlesbaren Versuchsplan festschreiben. Nenne Geltungsbereich, Null- und Alternativhypothese, primären Kontrast, kleinsten relevanten Effekt, Toleranz, Stichprobeneinheit, Test, Abbruchregel und Gegenbefund. Die folgenden Aufgaben sind verbindlich.

### H01 – Bistabilität bei χ_kub=0

Starte bei identischen Parametern und sonst gleichen Zuständen mit niedrigen und hohen P sowie einer Reihe von Zwischenwerten. Suche getrennte stabile Endzustände und bestimme Einzugsgebiete durch gezielte Störungen. Primär zählt der Anteil der unabhängigen Systeme mit zwei reproduzierbar getrennten, rückstellenden Zuständen. Fordere Trennung in P und berichte zusätzlich 𝓘 und Vollzustand. Kontrolliere mit ρ_P=0, β_S=0, eingefrorenen Rückkopplungen und ausgewählten Fällen ohne aktive Randprojektion. Protokolliere Sättigung. Bleibt allein eine lange Übergangsphase oder eine einzige stabile Lösung, gilt dies gegen die Behauptung im geprüften Bereich.

### H02 – Verringerte Sichtbarkeit senkt die kritische Belastbarkeit

Variiere V bei festem Q und d, dann die endogenen Sichtbarkeitsparameter. Bestimme das Verschwinden des stabilen oberen Asts beim Anstieg von β_S. Primär Δβ_krit = β_krit(hoch)−β_krit(niedrig). Vergleiche mit Analyse A. Kontrolliere λ_V=0 im reduzierten System. Im Vollmodell können K und W weiter von V abhängen. Trenne diese Wege. Berichte fehlende Übergänge als Grenzen oder zensierte Fälle. Ein stabil gleichbleibender oder umgekehrter Effekt widerspricht der gerichteten Prognose.

### H03 – Zeitlich begrenzte Eingriffe können dauerhafte Zustandswechsel auslösen

Starte aus demselben stabilen oberen Zustand. Vergleiche Puls, Scheineingriff und gleich dosierte Pulse verschiedener Dauer. Variiere Stärke, Dauer und betroffenen Anteil. Primär gepaarte Differenz der Übergangswahrscheinlichkeit in das untere Einzugsgebiet nach Abschaltung. Prüfe fortgesetzte Stabilität, kleine Gegenstörungen und verlängerte Nachbeobachtung. Trenne Effekte durch G mit einer Kontrollvariante ohne KI. Vollständige Rückkehr spricht gegen Persistenz. Berichte bei endlicher Beobachtung die nachgewiesene Dauer.

### H04 – Adaptive Netzwerke verstärken Fragmentierung

Vergleiche dasselbe W(0) eingefroren, adaptiv, ohne Homophilie und mit einer gewichtskontrollierten Nullvariante. Definiere vorab feste, ausreichend besetzte Gruppen aus P(0). Primär Änderung des Anteils gruppenübergreifenden Kantengewichts relativ zur statischen Kontrolle unter Berücksichtigung der Gruppenstärken. Sekundär gewichtete Assortativität, Komponenten über mehrere Schwellen, mittleres P und Streuung. Trenne globalen Gewichtsverlust und Polarisierung von struktureller Trennung. Bei Gesamtgewicht null ist der Anteil undefiniert. Ein unveränderter oder zunehmender Austausch spricht gegen Fragmentierung.

### H05 – Begrenzte Aufmerksamkeit senkt individuelle Sichtbarkeit trotz wachsender Gesamtinnovation

Halte N und Leistung einer vorab festgelegten Fokusgruppe konstant. Erhöhe die Leistung der übrigen Agenten, prüfe ΣI und 𝓘. Vergleiche ψ_V>0 mit ψ_V=0. Primär Differenz der Änderungen der mittleren Sichtbarkeit der Fokusgruppe zwischen diesen Bedingungen. Prüfe zuerst den direkten Ein-Schritt-Effekt aus der Formel, danach langfristig das freie System. Unterscheide absolutes V, effektives Ṽ und relativen Anteil. Berichte separat, ob die Gesamtinnovation tatsächlich wächst. Prüfe N-Skalierung bei festem ψ_V und als Sensitivitätsvariante ψ_V proportional 1/N.

### H06 – Explorationsfördernde KI destabilisiert den unteren Attraktor

Verfolge den unteren Ast bei zunehmender positiver Kopplung. Vergleiche F=0, autonome F-Dynamik und diagnostisch vorgegebenes F. Primär Existenz und Lage eines Stabilitätsverlusts oder Verschwindens des unteren Asts. Prüfe lokale Rückkehr, Spektralradius im glatten Bereich und einseitige Störungen an Clip-Grenzen. Trenne γ_P von den indirekten Wegen über C,K,A,E,V. Teste den Fall A·E=0 und F=0 ohne Eigenaktivierung. Ein angehobener, weiterhin stabiler unterer Fixpunkt genügt nicht.

### H07 – Passivierende KI erhält Begrenzungen nach Ende des Eingriffs

Vergleiche nach identischem Puls autonome G-Dynamik, abgeschaltete G-Wirkung und ω_E=0 sowie eine Referenz ohne Puls. Primär Differenz der mittleren B-Werte im späten Nachfenster zwischen aktiver und deaktivierter G-Wirkung. Berichte G, μ, S und 𝓘 separat. Prüfe bei festem E die Referenz G*=α_G ω_E(1−E)/(δ_G+α_G ω_E(1−E)) für positiven Nenner und gültigen stabilen Bereich. Trenne langsamen Zerfall von dauerhafter Rückkopplung. Prüfe, ob G auch ohne Puls entsteht.

### H08 – Gleiche Makroinnovation kann unterschiedliches Erholungspotenzial verdecken

Konstruiere Paare mit gleicher 𝓘 innerhalb vorab fixierter Toleranz und unterschiedlichen Verteilungen von Q,P,W,V oder F,G. Gleiche Parameter, N und zukünftige Eingaben. Verwende einen identischen standardisierten Schock und pro Zustand eine ungestörte Kopie. Primär gepaarter Unterschied der über ein festes Nachfenster integrierten Innovationsverluste relativ zur jeweiligen Kopie. Sekundär Erholungszeit mit Rechtszensierung. Definiere die Paarordnung vorab, etwa nach mittlerem Q. Kontrolliere Duplikate desselben Vollzustands. Prüfe die Vorhersage auf neuen Paaren.

### H09 – Selbststabilisierung ohne laufende externe Einflussnahme

Setze m über den gesamten Lauf exakt null. Starte aus mehreren Anfangsverteilungen und störe nach Einschwingen den Zustand einmalig, ohne externe Dauersteuerung. Primär Anteil der Systeme mit Rückkehr in die vorab definierte Umgebung des Ausgangsattraktors innerhalb des Zeitlimits. Vergleiche mit deaktivierter KI, deaktivierter sozialer Rückkopplung und eingefrorenem Netzwerk. Erfasse Rückkehrrate, Reichweite der Störungen und Projektionen. Ein unveränderlicher Zustand ohne Rückstellkraft genügt nicht. Trenne diesen Versuch von H03 mit Eingriffsvorgeschichte.

### H10 – Historische Eingriffe können durch Informationsverlust unidentifizierbar werden

Lege bekannte Anfangszustände, Parameter, zulässige Pulsfamilie und Messzeitpunkte fest. Suche zwei tatsächlich unterschiedliche wirksame Eingriffe mit identischem späterem Beobachtungswert. Primär konstruktiver Nachweis einer Kollision mit dokumentierten Historien. Prüfe getrennt Endmittelwert, Zeitreihe, Teilzustand und Vollzustand. Nutze exakte rationale Beispiele oder analytische Gleichheiten für strukturelle Aussagen. Prüfe vor dem Clip unterschiedliche Werte und danach identische Zustände. Schließe Eingriffe außerhalb des aktiven Zeitfensters und bloße Agentenumbenennung als triviale Belege aus.

Ein möglicher Testfall ist ein homogenes System mit konstanten übrigen Variablen, χ=1, β_S=0, r=1, θ₀=0,5 und P(0)=0,5. Schalte alle sonstigen Änderungsraten einschließlich KI, W und V ab. Zwei Ein-Schritt-Pulse mit m=0,6 bzw. 0,8 ergeben vor Projektion −0,1 bzw. −0,3 und danach beide P=0. Prüfe das mit rationaler Arithmetik. Dies belegt die Möglichkeit in einem Sonderfall. Untersuche zusätzlich nichtdegenerierte dynamische Systeme. Nimm eine Positivkontrolle mit rekonstruierbaren Pulsen im ungesättigten Bereich auf. Ein schlechter Schätzer oder ähnliche FP32-Werte beweisen keine strukturelle Unmöglichkeit.

### H11 – Vorwärtsinvarianz des kollektiven Nullzustands trotz Förderung

Beweise und teste für V1, V2 und jedes χ dazwischen den folgenden Satz. Gelte P_i(t)=0 für alle i, F_i in [0,1], μ_i in [0,1], β_S in [0,1]. Dann verschwinden beide in P(1−P) proportionalen Beiträge, O_i=0 und S_i=1. Exakt gilt

    B_i = β_S + (1−β_S) μ_i
    P_i(t+1) = Π(γ_P F_i − β_S − (1−β_S) μ_i).

Damit ist γ_P ≤ β_S hinreichend für die Vorwärtsinvarianz der Menge aller Zustände mit P≡0, solange die Ungleichung in jedem Schritt gilt. Im uneingeschränkten Zustandsraum einschließlich F=1, μ=0 ist sie für diese universelle Garantie auch notwendig. Beweise das per Induktion und Gegenbeispiel. Das ist keine Aussage über das Erreichen der Menge, ihre lokale Attraktivität oder die übrigen sieben Vektoren und W. Ein einzelner Agent bei P_i=0 kann Nachbarn mit P_j>0 haben. Für ihn folgt S_i=1 im Allgemeinen nicht. Eine positive Abweichung im Folgeschritt beweist keine dauerhafte Erholung.

Primärtest für das Verlassen der Menge ist max_i P_i(t+1)>0 genau dann, wenn wenigstens ein γ_P F_i den jeweiligen Wert B_i strikt übertrifft. Prüfe mit rationaler Referenz und getrennt in FP32 und FP64. Verwende B=β_S S+μ(1−β_S S) als stabile Form. Prüfe die Differenz zur direkten De-Morgan-Auswertung in ULP. Prüfe Gleichheit, nächstkleinere und nächstgrößere Gleitkommazahl, γ_P=0, β_S=0, β_S=1, F=0/1, μ=0/1, isolierte Knoten und asymmetrische Graphen. Ein reproduzierbarer positiver Wert im exakten Garantiebereich ist ein Implementierungsfehler oder eine Verletzung der Annahmen.

Sekundärteste P=10⁻⁹ bis 10⁻¹, Teilpopulationen mit P=0, endogenes F und D, vorübergehende und anhaltende Förderung, homogene und heterogene Zustände. Bestimme Austritt, Verweildauer, Rückfall, Attraktorwechsel und kritische Förderung getrennt. Prüfe die alternative Regel V2-E ohne P(1−P) als Gegenmodell. Übertrage den Satz nicht auf diese Variante.

### Integration des vorhandenen Win32-Labors und Regressionskontrollen

Nutze die beigefügten Quellen als Ausgangspunkt. Erhalte C++20 Win32/GDI mit Doppelpuffer, Live-Reglern, Experimenten A–F, V2, Sichtbarkeit, Twin und H11. Binde den C17-Kern über eine C-ABI an. Übergib identische Felder, Parameterreihenfolge und vorherigen Zustand an CPU und OpenCL. Keine zweite Entwicklungslogik in der GUI. Halte den Headless-Pfad frei von RECT, HWND und windows.h. Baue Win32 und Verifier separat. Prüfe MSVC Release/Debug, GDI-Objekte, DPI, Größenwechsel, Pause, Einzelschritt, Reset, gekoppelte Live-Parameter, Export und Backendfehler. Vermeide blockierende Langzeitkampagnen im UI-Thread. Zeige aktuelle Gerätewahl, Präzision, Seed und Modellvariante an. Markiere interaktive Regleränderungen als explorativ und protokolliere sie zum Replay.

Die beiden hochgeladenen ZIPs sind bytegleich. SHA-256 des Ausgangsarchivs ist 49436b00845eafeba10e9e503a5912b6579b704f3021b6c66cb3df447d9e4452. Die frühere Textfassung hat andere Presets. Konserviere beide und ihre Parameter getrennt. Vergleiche je Seed 1–30 die ursprüngliche und überarbeitete Variante, jeweils gepaart mit ausschließlich β_S=0. Erhalte zusätzlich Seed 42 und Zeitpunkte 0,26,36,64,120,396,1000. Im Text waren A (β=0,08) und F (γ=0,09, β=0,14) bei t=120 in 30/30 Fällen bei P=0 und ohne direkten β-Term bei P=1. Das Entfernen von β deaktiviert weder η noch alle Beobachtungseffekte. In der ZIP ändern sich mehrere Parameter gleichzeitig, z. B. A β=0,04 und F γ=0,18, β=0,10. Prüfe sie getrennt durch Einzelablationen. Keine Kausalzuordnung allein aus dem Versionsvergleich. V2 enthält im Preset einen Puls und bildet keine reine H09-Kontrolle.

Zu Experiment E liegen Screenshots vor. Bei t=64 ist μ≈0,0954 und bei t=396 μ≈0,1331 trotz M_ext=0. Zeige M_ext, δ_M D, deren geclippte Summe μ und B getrennt. Bei E→0, M=0 ergibt sich mit α_D=0,02, ω_E=0,25 und δ_D=0,01 stationär D=1/3, μ=0,4/3 und bei S=1 und β=0,16 folgt B=0,272. Verwechsle diese Referenz nicht mit einem Nachweis des Grenzwerts des Vollsystems. Vergleiche mit Rücksetzen sowie Abschalten der negativen KI und einer exakt KI-freien Initialisierung ohne Zufallsjitter.

Korrigiere im Inspektor sämtliche voreiligen Beweislabels. Zwei Nullstellen reichen nicht. Trenne Plotauflösung von Nullstellensuche, prüfe die Extremstellen des Polynoms, Mehrfachwurzeln, projizierte Randfixpunkte, Stabilitätsmultiplikatoren und Nichtentartung. Bei β=0 bzw. a=1 gesonderte Randanalyse. Vermische ideale und eingefrorene Referenzen nicht mit einem Beweis über den heterogenen Graphen. Verwende die tatsächlich gewichteten Produkte P_j Ṽ_j Q_j, berichte die Differenz zum Produkt der Mittelwerte. Im Twin-Vergleich bleiben Seed, Ausgangszustand und Parameter gleich bis auf die registrierte Intervention. Eine abweichende β-Bedingung ist ein eigener Arm. Eine visuelle Annäherung belegt keinen Satz. Prüfe Mikroabstände über vollständige Felder. Protokolliere die externe Abschaltung t=T_ext+1 und den letzten beeinflussten Übergang t=T_ext → T_ext+1.

Als zusätzliche Kontrolle V2-E ersetze ausschließlich den Wachstumsanteil durch α_P(Q_i−P_i)+ρ_P(O_i−P_i). Für feste Eingaben und 0<α_P+ρ_P<2 ist die isolierte geclippte Abbildung kontraktiv. Prüfe die Annahmen vor jedem Emergenzbefund. Vergleiche entkoppelte Agenten, Community-Strukturen und dichte Graphen. Verlange für eine kollektive Erklärung eine kontrollierte Entkopplung, die den Effekt beseitigt.

## 6. Numerische und statistische Qualität

### Technische Validierung

- Prüfe N=1,2,3,17,257, leere Zeilen, asymmetrische Graphen, identische Agenten, alle Zustandsgrenzen, β_S und λ_V an beiden Enden, χ=0, 0,5 und 1, T_ext−1, T_ext und T_ext+1. Verifiziere B auch in expandierter Form. Prüfe Permutationsäquivarianz unter gemeinsamer Umnummerierung aller Eingaben. Teste ausdrücklich, dass bei W_ij=0 eine neue Kante entstehen kann.
- Erstelle unabhängige handgerechnete Testvektoren mit erwarteten Zwischenwerten. Vergleiche alle Felder einschließlich W und der abgeleiteten Größen nach einem Schritt und auf kurzen Trajektorien. Ausgangstoleranzen für kleine wohldefinierte Fälle als |Fehler| ≤ atol + rtol·|Referenz| mit FP64 (1e−12,1e−10) und FP32 (2e−6,2e−5). Begründe größenabhängige Reduktionsfehler vorab. Keine nachträgliche Lockerung wegen fehlschlagender Tests.
- Prüfe längere Verläufe auf Divergenzzeit, Attraktorklasse und kritische Schwellen. Wiederhole strittige GPU-Befunde mit CPU-FP64, verfeinerter Schrittzahl der Parametersuche und gegebenenfalls höherer Referenzpräzision. In der diskreten Abbildung ist ein Zeitschritt Teil des Modells. Keine willkürliche Halbierung des Zeitschritts.
- Miss Fixpunktresiduen über alle freien Koordinaten. Prüfe periodische und nicht konvergierte Fälle getrennt. Nutze für kleine Systeme den vollständigen Jacobi-Operator, für größere geeignete matrixfreie Verfahren mit Residuenkontrolle. An nicht differenzierbaren Stellen einseitige Störungen verwenden. Keine Stabilitätsaussage allein aus konstantem Mittelwert.

### Kampagnendesign

1. Stelle ausführbare Profile smoke, pilot und confirm bereit. Smoke prüft alle elf Auswertungspfade mit kleinen Systemen. Pilot schätzt Streuung, Rechenbudget, sinnvolle Beobachtungslängen, Effektauflösung und mögliche Fehlklassifikation. Pilotdaten bleiben außerhalb der Bestätigungsstichprobe.
2. Erzeuge begründete synthetische Ausgangsparameter für alle Symbole und dokumentiere deren Herkunft. Wähle als Startgitter N=32,128,512 und χ aus der Liste [0, 0.25, 0.5, 0.75, 1]. Prüfe homogene, heterogene, schwach gekoppelte und modular strukturierte Anfangslagen. Kombiniere analytisch gezielte Grenzfälle mit stratifizierter Abdeckung des Parameterraums. Vermeide eine unkontrollierbare vollständige Kreuzung. Miss Laufzeit und Speicher und plane die real ausführbare Kampagne.
3. Definiere vor confirm die Verteilung der Systeme, Effektgrenzen, Konvergenzkriterien, Nachfenster, Störamplituden, Höchstdauer, Umgang mit Ausfällen und exakte Seedlisten. Nutze als Pilotstart 30 unabhängige Systeme je zentralem stochastischem Vergleich, sofern sinnvoll. Bestimme den endgültigen Umfang aus Präzisionsziel oder Power von mindestens 0,9 für den minimal relevanten Effekt unter Berücksichtigung der Mehrfachtests. Bei Ressourcenbegrenzung dokumentiere erreichte Präzision und verbleibende Unsicherheit. Deterministische Wiederholungen identischer Zustände erzeugen keine zusätzliche Evidenz.
4. Versioniere und hashe den Prüfplan vor confirm. Reserviere neue Seeds und zurückgehaltene Parameterregionen für Replikation. Veränderte Analysen erhalten eine neue Version und werden als explorativ ausgewiesen. Entferne keine unerwünschten Ergebnisse. Bei einem Implementierungsfehler kennzeichne betroffene Läufe als ungültig und wiederhole sie nach dem Fix.
5. Die unabhängige Einheit ist ein separat gezogenes System. Zeitschritte, Knoten und Kanten desselben Systems sind abhängig. Analysiere gepaarte Differenzen bei gemeinsamem Ausgangszustand. Schätze Effektgrößen und 95-%-Konfidenzintervalle durch ein passendes exaktes Verfahren oder durch Resampling kompletter unabhängiger Systeme unter Erhalt der Paarung. Bei mehreren Seeds je Parametersatz berücksichtige die Hierarchie und benenne die Population, für die das Intervall gilt. Verwende Holm-Korrektur bei familienweitem α=0,05 für die vorab definierten statistischen Haupttests. Weise rohe und korrigierte p-Werte aus, sofern ein Test sinnvoll ist. Prüfe die Statistikfunktionen mit bekannten kleinen Beispielen.
6. Mathematische Existenznachweise, numerische Bereichssuchen und statistische Häufigkeitsaussagen getrennt bewerten. Eine erfolglose Suche widerlegt keine allgemeine Existenzaussage. Nichtsignifikanz ist kein Gleichheitsnachweis. Definiere für Gleichwertigkeit vorab eine praktische Toleranz mit passendem Äquivalenztest. Berichte Robustheit bei verdoppeltem Beobachtungshorizont, anderen N, ε, Präzision, Initialisierungen, Netzwerken und deaktivierten Mechanismen. Kennzeichne offene und widersprüchliche Ergebnisse.

## 7. V3 und empirische Prüfung

Implementiere einen dokumentierten Import für Zeit, System, Beobachtungsgröße, Wert, Einheit, Messunsicherheit und fehlende Werte. Definiere Messmodell und Zuordnung zwischen beobachteten Größen und latenten Zuständen. Keine willkürliche Gleichsetzung von Innovationspotenzial mit einem einzelnen Indikator. Trenne Kalibrierung, Validierung und unabhängigen zeitlichen oder räumlichen Test. Schätze nur ausreichend identifizierbare Parameter. Prüfe Parametersensitivität, Profilfehler, Mehrfachstarts und Wiedergewinnung bekannter Parameter auf synthetischen Daten. Vergleiche außer Stichprobe mit Persistenz und einer einfachen reduzierten Dynamik auf denselben Daten. Berichte Fehler und Unsicherheit pro Vorhersagehorizont.

Wenn geeignete unabhängige Daten fehlen, führe den synthetischen Wiedergewinnungstest aus, liefere ein Beispielschema und markiere den empirischen Status jeder betroffenen Hypothese ausdrücklich als offen. Dokumentiere, welche Messungen und zeitlichen Auflösungen eine externe Prüfung ermöglichen würden. Keine erfundenen Quellen, Messwerte, Hardwareläufe oder empirischen Resultate.

## 8. Lieferumfang und Abnahme

Liefere den vollständigen Quellbaum mit CMakeLists.txt, CMakePresets.json, include/, src/, kernels/, tests/, configs/, scripts/ und docs/. Bestehende Projektkonventionen dürfen gleichwertig abgebildet werden. Liefere ausführbare PowerShell-Skripte für Build, CTest, Smoke, Pilot, Bestätigung und Reproduktion. Verifiziere konkrete Befehle in README.md und kennzeichne plattformbedingt ungetestete Befehle. Erkläre schwierige Formeln, Indexierung, Reduktionsreihenfolge und numerische Entscheidungen direkt am Code.

Erzeuge mindestens folgende prüfbare Artefakte.

- MODEL.md, PARAMETER_REGISTRY.csv, PREREGISTRATION.md, experiment_plan.json und eine Zuordnung H01–H11 zu Konfigurationen, Quellcode, Tests und Ergebnissen.
- VALIDATION.md mit analytischem Soll/Ist-Vergleich, maximalen CPU/GPU-Abweichungen je Feld, Fehlersuche, Replays und offenem Prüfbedarf.
- RUN_MANIFEST.json, runs.csv, metrics.csv, hypotheses.csv und maschinenlesbare Einzelresultate mit eindeutigen IDs. Trenne Rohdaten, abgeleitete Werte und Berichte. Jede Ergebniszeile muss auf reale Läufe oder einen nachprüfbaren analytischen Nachweis verweisen.
- RESULTS.md mit genau elf Hauptabschnitten H01–H11. Pro Hypothese Fragestellung, Annahmen, Test, Stichprobe, Effektschätzung, Unsicherheit, Gegenbefunde, Parametergebiet, alternative Erklärungen, Urteil im Modell und empirischer Status. Verwende für nicht anwendbare Statistikfelder explizit NA mit Grund.
- Aus den Daten erzeugte SVG-Diagramme für Bifurkation und kritische Belastung, Einzugsgebiete, Intervention und Nachlauf, Netzwerktrennung, Aufmerksamkeit, KI-Ablationen, Erholung und historische Kollisionen. Zeige Achsen, Einheiten, Stichprobenumfang und Unsicherheit, soweit sinnvoll.
- LIMITATIONS.md und REPRODUCE.md mit Hardware, Zeitbedarf, Datenbedarf, Abweichungen vom Plan, ungelösten Problemen und exakten Wiederholungsbefehlen.

Arbeite die Reihenfolge Modellabgleich → CPU → analytische Tests → OpenCL → Backendvergleich → Pilot → festgeschriebener Prüfplan → Hauptläufe → Replikation → Bericht ab. Führe die verfügbaren Schritte tatsächlich aus. Bei fehlender GPU prüfe den CPU-Pfad und liefere den konkreten GPU-Prüfbefehl. Bei unterbrochenen Kampagnen sichere den Stand und liefere den exakten Fortsetzungsbefehl. Gib keine unvollständige Kampagne als abgeschlossen aus.

Schließe mit einer kompakten Tabelle für alle elf Hypothesen ab. Nenne pro Zeile den stärksten Befund, die wichtigste Einschränkung und den Nachweis. Unterscheide analytisch gezeigt, numerisch gestützt, im geprüften Bereich widersprochen, unentschieden und nicht geprüft. Berichte zusätzlich, welche Aussagen bereits aus der Formel folgen, welche durch die Kopplung entstehen und welche unabhängige Daten erfordern.
