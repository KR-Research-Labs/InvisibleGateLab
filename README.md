<div align="center">

# The Invisible Gate 1.1

### Forschungsfassung · Gesellschaftlich realisiertes Innovationspotenzial in C17 / OpenCL

**Ralf Krümmel · [KR Research Labs](https://github.com/KR-Research-Labs)**

[![Release](https://img.shields.io/github/v/release/KR-Research-Labs/InvisibleGateLab?style=flat-square&color=1f6feb)](https://github.com/KR-Research-Labs/InvisibleGateLab/releases)
[![Core](https://img.shields.io/badge/Core-C17%20%7C%20C%2B%2B20%20%7C%20OpenCL%201.2-0d9488?style=flat-square)](#architektur--komponenten)
[![Python](https://img.shields.io/badge/Analysis-Python%203.12%2B-3776ab?style=flat-square)](#option-c-forschung-validierung--reproduktion-python-312)
[![Platform](https://img.shields.io/badge/Platform-Windows%2011%20x64%20%7C%20Linux%20x86--64-475569?style=flat-square)](#schnellstart)
[![Status](https://img.shields.io/badge/Status-Explorative%20Forschungsfassung-d97706?style=flat-square)](#prüfumfang-und-grenzen)

</div>

---

<p align="center">
  <img src="docs/h11.png" alt="The Invisible Gate – Win32 Forschungslabor (C17 FP64, H11 Nulltest)" width="96%" />
  <br />
  <sub><em>Win32-Forschungslabor (<code>InvisibleGateLab.exe</code>): Live-Parametersteuerung, Zeitverläufe (I, P, S, V, B), skalare Referenzkurve, Agentenverteilung und H11-Invarianzdiagnostik.</em></sub>
</p>

## Überblick

**The Invisible Gate 1.1** ist eine vollständig reproduzierbare Simulations-, Analyse- und Laborumgebung für ein diskretes Mehrzustands- und adaptives Netzwerkmodell zur Untersuchung gesellschaftlich realisierten Innovationspotenzials.

Das Projekt vereint:
- einen **gemeinsamen C17- und OpenCL-1.2-Rechenkern** (CPU FP64 sowie OpenCL FP32/FP64 aus derselben Gleichungsquelle),
- ein **natives Win32/GDI-Forschungslabor** (`InvisibleGateLab.exe`) ohne Python- oder SDK-Abhängigkeit,
- eine **native Verifikations- und Vergleichs-CLI** (`tig.exe` / `tig`),
- eine **Python-3.12-Validierungs-, Kampagnen- und Berichtspipeline** (`analysis/`) mit unabhängiger NumPy-FP64-Referenz, Checkpointing und reproduzierbaren Versuchsreihen für die elf Arbeitshypothesen **H01–H11**.

> [!IMPORTANT]
> **Wissenschaftlicher Status:** Diese Fassung ist ein reproduzierbarer, **explorativer Forschungsstand** auf synthetischen Zuständen. Alle Ergebnisse betreffen die spezifizierte mathematische Abbildung; sie begründen keine Kausalaussagen über reale Gesellschaften. Die weiterführenden konfirmatorischen Abnahmekriterien und empirischen Prüfungen (V3) sind in [CODEX_ZIEL.md](CODEX_ZIEL.md), [RESULTS.md](RESULTS.md) und [docs/LIMITATIONS.md](docs/LIMITATIONS.md) dokumentiert.

---

## Inhaltsverzeichnis

- [Architektur & Komponenten](#architektur--komponenten)
- [Mathematisches Modell (Kurzfassung)](#mathematisches-modell-kurzfassung)
- [Schnellstart](#schnellstart)
  - [Option A: Windows 11 x64 (sofort ausführbar)](#option-a-windows-11-x64-sofort-ausführbar)
  - [Option B: Eigener Build (CMake + Ninja)](#option-b-eigener-build-cmake--ninja)
  - [Option C: Forschung, Validierung & Reproduktion (Python 3.12)](#option-c-forschung-validierung--reproduktion-python-312)
- [Numerische Validierung](#numerische-validierung)
- [Explorative Befunde (H01–H11)](#explorative-befunde-h01h11)
- [Repository-Struktur](#repository-struktur)
- [Prüfumfang und Grenzen](#prüfumfang-und-grenzen)
- [Zitierung](#zitierung)

---

## Architektur & Komponenten

| Komponente | Dateien | Rolle |
|---|---|---|
| **Rechenkern (C17 / OpenCL 1.2)** | `kernels/params.cl`, `kernels/model.cl`, `src/gate.c`, `src/runtime.c`, `include/gate.h` | Gemeinsame Gleichungsquelle für CPU (FP64) und OpenCL (FP32 / FP64) über eine flache C-ABI (`gate.dll` / `libgate.so`). Kein stilles Fallback bei OpenCL-Fehlern. |
| **C++20-Adapter & Presets** | `src/master_engine.cpp`, `include/ig/model_types.hpp`, `include/ig/master_engine.hpp` | Verwaltung der Presets A–F, V2, Sichtbarkeit, Twin und H11 sowie deterministische Initialisierung. |
| **Win32-Forschungslabor** | `src/main.cpp`, `src/win32_ui.cpp`, `win64/InvisibleGateLab.exe` | Doppelgepufferte Win32/GDI-Oberfläche mit Live-Reglern, Inspektor (getrennte Anzeige von $M$, $\delta_M D$, $\mu$, $B$) und Twin-Vergleich. |
| **Native CLI (`tig`)** | `src/verify.cpp`, `win64/tig.exe` | Geräteabfrage (`devices`), Preset-Verifikation (`verify`) und mehrfache Seed-Vergleiche (`compare`). |
| **Python-Forschungspipeline** | `analysis/validate.py`, `simulate.py`, `campaign.py`, `report.py`, `boundary.py`, `core.py` | Unabhängige NumPy-FP64-Referenz, Einzelversuche mit Binär-Checkpoints/Replay, 58-Arm-Kampagnen und SVG/PDF/CSV-Berichte. |
| **Integrität & Artefakte** | `SHA256SUMS`, `results/pilot/`, `results/series/`, `results/replication/` | Gespeicherte Pilot- (3 Seeds), Serien- (30 Seeds, 1.740 Läufe) und Replikationsdaten (30 Seeds, 1.740 Läufe) samt Manifesten und Prüfsummen. |

---

## Mathematisches Modell (Kurzfassung)

Für $N \ge 1$ Agenten in diskreter Zeit $t = 0, 1, 2, \dots$ beschreibt das Modell acht Zustandsvektoren $C, K, A, E, P, V, F, D \in [0, 1]^N$ (im Forschungsauftrag wird $D$ auch als $G = \Phi^-$ und $F$ als $\Phi^+$ notiert) sowie eine gerichtete Gewichtsmatrix $W \in [0, 1]^{N \times N}$ mit $W_{ii} = 0$. Mit der Projektion $\Pi(x) = \min(1, \max(0, x))$ lauten die zentralen Kopplungs- und Übergangsgrößen:

$$
\begin{aligned}
m_i &= M_i(t)\cdot \mathbf{1}\{t \le T_{\text{ext}}\}, &
\mu_i &= \Pi\!\left(m_i + \delta_M D_i\right), \\
Q_i &= C_i K_i A_i E_i, &
I_i &= Q_i P_i, \quad \mathcal{I} = \frac{1}{N}\sum_{i=1}^{N} I_i, \\
\tilde{V}_i &= \Pi\!\left(V_i + \gamma_V F_i\right), &
Z_i &= \varepsilon + \sum_{j=1}^{N} W_{ij}, \\
O_i &= \frac{1}{Z_i}\sum_{j=1}^{N} W_{ij} P_j \left(1 - \lambda_V + \lambda_V \tilde{V}_j Q_j\right), &
S_i &= 1 - O_i, \\
B_i &= 1 - (1 - \mu_i)(1 - \beta_S S_i) = \beta_S S_i + \mu_i(1 - \beta_S S_i).
\end{aligned}
$$

Die Potenzialdynamik verbindet **V1** ($\chi_{\text{kub}} = 1$, kubische Schwelle $U_i$) und **V2** ($\chi_{\text{kub}} = 0$, Lernregel $R_i$) über die Homotopie $\chi_{\text{kub}} \in [0, 1]$:

$$
P_i' = \Pi\!\Big(P_i + \chi_{\text{kub}}\, r_i P_i(1 - P_i)(P_i - \theta_i) + (1 - \chi_{\text{kub}})\, P_i(1 - P_i)\big[\alpha_P \Delta Q_i + \rho_P(O_i - \tau_i P_i)\big] + \gamma_P F_i - B_i\Big)
$$

**Satz H11 (Vorwärtsinvarianz des kollektiven Nullzustands):** Gilt $P_i(t) = 0$ für alle $i$, so verschwinden $U_i$, $R_i$ und $O_i$, es gilt $S_i = 1$ und exakt

$$
P_i(t+1) = \Pi\!\left(\gamma_P F_i - \beta_S - (1 - \beta_S)\mu_i\right).
$$

Daher ist $\gamma_P \le \beta_S$ hinreichend für die Vorwärtsinvarianz von $P \equiv 0$ (und im uneingeschränkten Zustandsraum inklusive $F = 1, \mu = 0$ auch notwendig). Die vollständige Spezifikation aller acht Vektoren, der Kantenaktualisierung $W_{ij}'$ und der Kontrollvariante V2-E steht in [CODEX_ZIEL.md](CODEX_ZIEL.md).

---

## Schnellstart

### Option A: Windows 11 x64 (sofort ausführbar)

Lade das aktuelle Release-Archiv aus den [GitHub Releases](https://github.com/KR-Research-Labs/InvisibleGateLab/releases) herunter (oder klone dieses Repository), entpacke es vollständig und starte:

```powershell
.\win64\InvisibleGateLab.exe
```

- **Keine Abhängigkeiten:** `InvisibleGateLab.exe` und `tig.exe` linken den Rechenkern statisch; `gate.dll` dient der Python-Schnittstelle. Weder Python noch ein OpenCL-SDK werden für die GUI benötigt.
- **Hinweis zur Signatur:** Die mitgelieferten x64-Binärdateien wurden aus den Quellen dieser Fassung mit Zig 0.13 für Windows x64 crosskompiliert und sind **unsigniert**.

#### Empfohlener Einstieg im Labor: `H11 Nulltest`
1. Wähle im Preset-Panel **H11 Nulltest** ($P = 0$, $F = 1$, $D = 0$, Puls $= 0$, $\beta_S = \gamma_P = 0{,}14$).
2. Ziehe den Regler **„KI -> Potenzial“ ($\gamma_P$)** über den Konformitätsdruck ($\beta_S$), um das Verlassen des Nullzustands zu beobachten.
3. **Steuerung:** `Leertaste` pausiert/fortsetzt, `Pfeil rechts` simuliert einen Einzelschritt, `Reset` nutzt die aktuellen Regler, ein erneuter Klick auf das Preset lädt den exakten Ausgangszustand. Änderungen an den beiden KI-Startreglern initialisieren die Population neu. Der Timer stoppt bei 10.000 Schritten.
4. **Inspektor & Twin:** Der Inspektor trennt $M$, $\delta_M D$, $\mu$ und $B$. Die angezeigte Driftkurve ist eine skalare Momentaufnahme ohne KI und Puls und ersetzt keinen Stabilitätsnachweis des adaptiven Vollsystems. **Twin** vergleicht denselben Seed und dieselben Parameter mit und ohne Puls.

#### Optionales OpenCL-Backend & native CLI
OpenCL ist optional. Liste zuerst verfügbare Geräte auf und wähle dann Gerät und Präzision (`cpu`, `cl32` oder `cl64` bei unterstützter FP64-Erweiterung):

```powershell
.\win64\tig.exe devices
$env:GATE_DEVICE  = '0'
$env:GATE_BACKEND = 'cl32'   # 'cpu', 'cl32' oder 'cl64'
.\win64\InvisibleGateLab.exe
```

Native CLI-Beispiele (`<modus> [anzahl_seeds] [backend: -1 CPU | 0 CL32 | 1 CL64] [geraet]`):

```powershell
.\win64\tig.exe verify
.\win64\tig.exe compare 30 -1 > vergleich.csv
.\win64\tig.exe verify 1 0 0 > opencl32.csv
```

> Ein Einzellauf nutzt Seed 42 bis $t = 396$; Mehrfachläufe nutzen Seeds $1 \dots N$ bis $t = 120$. Presetnummern `0–5` entsprechen A–F, `6` V2, `7` Sichtbarkeit und `8` der ersten Twin-Population. Bei OpenCL-Fehlern findet kein stilles Fallback auf die CPU statt.

---

### Option B: Eigener Build (CMake + Ninja)

Voraussetzungen: **CMake ≥ 3.21**, **Ninja**, sowie **GCC/Clang** (Linux) oder **MSVC 2022 x64 Developer PowerShell** (Windows).

```bash
cmake --preset release
cmake --build build
ctest --test-dir build --output-on-failure
./build/tig devices
./build/tig verify
```

> Für Debug-Builds steht `cmake --preset debug` (`build-debug/`) zur Verfügung. Unter Windows benötigen selbst gebaute Binärdateien `gate.dll` im selben Verzeichnis.

---

### Option C: Forschung, Validierung & Reproduktion (Python 3.12)

```bash
python -m pip install -r requirements.txt
```

Wenn kein eigener Build unter `build/` vorliegt, wähle unter PowerShell die mitgelieferte `win64/gate.dll`:

```powershell
$env:GATE_BUILD = "$PWD/win64"
```

#### Einzelbefehle für Validierung, Simulation, Replay und Kampagnen

```bash
# 1. Numerische Validierung gegen die unabhängige NumPy-FP64-Referenz (CPU & optional OpenCL-Gerät 0)
python analysis/validate.py
python analysis/validate.py 0

# 2. Einzelversuch mit vollständiger Zustandsspeicherung & deterministischem Replay ab t=100
python analysis/simulate.py --config configs/h11.json --until 160 --out trial
python analysis/simulate.py --resume trial/step100.npz --until 160 --out replay

# 3. Vollständige explorative Kampagne (58 Arme × 30 Seeds = 1.740 Läufe) & Berichterzeugung
python analysis/campaign.py --out study --seed 500 --reps 30
python analysis/report.py study

# 4. Unabhängige Seed-Replikation in neuem Verzeichnis
python analysis/campaign.py --out replicate --seed 900 --reps 30
python analysis/report.py replicate
```

Alternativ führt unter Windows PowerShell das Begleitskript `./scripts/research.ps1` Validierung, Kampagne und Bericht in einem Durchlauf aus:

```powershell
.\scripts\research.ps1 -Backend -1 -Device 0 -Seeds 30 -First 900 -Out local-study
```

> **Reproduzierbarkeitsregel:** Gespeicherte Versuchsreihen unter `results/` bleiben unverändert. Nutze für Wiederholungen oder Parameteränderungen stets neue Zielverzeichnisse (`--out`). Bei Unterbrechung einer Kampagne genügt derselbe Befehl: intakte Seed-Dateien werden erkannt und übersprungen.

---

## Numerische Validierung

Die technische Prüfung erfolgte unter Linux x86-64 (GCC 14.2, Python 3.12) im Debug- und Release-Build (`results/ctest.txt`, `results/final.log`). Je 150 Einzelschrittvergleiche gegen die separat implementierte NumPy-FP64-Referenz ergeben:

| Backend | Umgebung | Geprüfte Schritte | Max. Fehler über alle Felder (`C, K, A, E, P, V, F, D, W`) | CTest |
|---|---|---:|---:|---|
| **CPU FP64** (`-1`) | GCC 14.2 (`-ffp-contract=off`) | 150 | `2.22e-16` | 2/2 Bestanden (`presets`, `boundaries`) |
| **OpenCL FP64** (`1`) | OpenCL 3.0 PoCL CPU (FP64) | 150 | `2.22e-16` | — |
| **OpenCL FP32** (`0`) | OpenCL 3.0 PoCL CPU (FP32) | 150 | `1.07e-07` | — |

Zusätzlich wurden H11-Randfälle (`tests/invariants.c`), der Sparse-Pfad sowie bitidentisches Checkpoint-Replay (`t=100 → t=160`) geprüft.

---

## Explorative Befunde (H01–H11)

Die gespeicherten Kampagnen (`results/pilot/` mit 3 Seeds, `results/series/` mit Seeds 500–529 und `results/replication/` mit Seeds 900–929; je **1.740 Läufe** über 58 Bedingungen bei $N=24$, für H05 zusätzlich $N=48, 96$, 160 Schritte) sowie der Presetvergleich (`results/control.csv`, 540 Läufe) und die Win32-Versuch-E-Reproduktion (`results/presets.csv`) sind vollständig in **[RESULTS.md](RESULTS.md)** ausgewertet.

| Hypothese | Fragestellung (Kurzform) | Explorativer Befund im Modell (`results/series` & `results/replication`) | Wesentliche Einschränkung |
|---|---|---|---|
| **H01** | Bistabilität bei $\chi_{\text{kub}}=0$ (V2) | V2 ($Q=0{,}2, E=0{,}8$) trennt $P(0)=0{,}2$ und $0{,}7$ bis $t=160$ nahezu vollständig; lineare Kontrolle V2-E läuft auf $0{,}2$. | Reproduziert reduzierte kubische Struktur; kollektive Emergenz offen. |
| **H02** | Sichtbarkeit & kritische Belastbarkeit | Bei $\beta_S=0{,}12$ endet V1 mit $V \in \{0{,}3, 0{,}7\}$ bei $P=0$, mit $V=1$ nahe $1$; analytische Grenze in `boundary.svg`. | Fester $\beta$-Test ersetzt keine Fortsetzung des heterogenen Netzes. |
| **H03** | Nachwirkung zeitlich begrenzter Pulse | Puls $M=0{,}4$ vs. $0$ trennt Endzustände $0$ und nahe $1$. | Persistenz auf beobachteten Horizont ($t=160$) begrenzt. |
| **H04** | Adaptive Netzwerke & Fragmentierung | Gruppenübergreifender Gewichtsanteil fällt von $0{,}522$ auf $\approx 0{,}000503$ (statische Kontrolle: $0{,}522$). | Sortierung vorgegebener Gruppen; Homophilie und Zerfall gekoppelt variiert. |
| **H05** | Aufmerksamkeitsengpass & Skalierung | Ohne Normierung sinkt $V$ von $0{,}5635$ ($N=24$) auf $0{,}3417$ ($N=96$); mit Normierung bleibt $V \approx 0{,}711$. | Erwarteter Skalierungseffekt bei wachsender Gesamtinnovation. |
| **H06** | Explorative KI & unterer Attraktor | Bei $F=1, \beta_S=0{,}10, P(0)=0$: $\gamma_P=0{,}10 \Rightarrow P=0$, $\gamma_P=0{,}18 \Rightarrow P=1$. | Förderung blieb dauerhaft aktiv; Erholung nach Abschalten ungeklärt. |
| **H07** | Passivierende KI nach Pulsende | Nach identischem Puls: mit negativer KI-Kopplung $P=0$, ohne sie $P \approx 1$. | Negative KI kann auch aus niedrigem $E$ entstehen; reine Pulserinnerung nicht isoliert. |
| **H08** | Makro-Identität trotz verschiedenem Zustand | Zwei Startzustände mit gleichem $\mathcal{I}(0)=0{,}25$ enden bei $\mathcal{I} \approx 0$ bzw. $0{,}25$. | Gepaarte Schock-Erholungsanalyse noch offen. |
| **H09** | Selbststabilisierung ohne externen Puls | Ohne $M$ und KI: bei $\beta_S=0{,}2, \rho_P=0$ Abfall auf $P=0$; bei $\rho_P=0{,}8$ Ende nahe $1$. | Störungs-Rückstellnachweis steht aus. |
| **H10** | Informationsverlust durch Projektion | $M=0{,}35$ und $0{,}90$ liefern unterschiedliche Werte vor Clip und identische Zustands-Hashes ab $t=1$. | Konstruktiver Sonderfall mit eingefrorenen übrigen Zuständen. |
| **H11** | Vorwärtsinvarianz von $P \equiv 0$ | Analytisch bewiesen: $\gamma_P \le \beta_S$ hinreichend; bei $\beta_S=0{,}14, \gamma_P=0{,}140001$ wachsen $\chi=0{,}5$ und V2 bis $t=160$ auf $1$, V1 auf $\approx 5{,}56 \cdot 10^{-6}$. | Positive KI-Zustände konstant gehalten; Satz gilt nicht für V2-E. |

<p align="center">
  <img src="results/H11.svg" alt="H11 Schwelle und Trajektorien" width="48%" />
  <img src="results/series/boundary.svg" alt="Analytische Stabilitätsgrenze beta_krit(a)" width="48%" />
  <br />
  <sub><em>Links: H11-Austritt unmittelbar oberhalb von γ_P = β_S (<code>results/H11.svg</code>). Rechts: Analytische kritische Belastungsgrenze (<code>results/series/boundary.svg</code>).</em></sub>
</p>

---

## Repository-Struktur

```text
InvisibleGateLab/
├── CMakeLists.txt              # C17/C++20 Build-Konfiguration & CTest-Targets
├── CMakePresets.json           # Release- und Debug-Presets (Ninja)
├── requirements.txt            # Python-Abhängigkeiten (numpy, scipy, matplotlib, pandas)
├── CITATION.cff                # Maschinenlesbare Zitationsmetadaten
├── SHA256SUMS                  # Prüfsummen der Forschungsfassung 1.1
├── README.md                   # Projektdokumentation (diese Datei)
├── RESULTS.md                  # Detaillierte Auswertung der explorativen Befunde
├── CODEX_ZIEL.md               # Vollständige Spezifikation & weiterführender Forschungsauftrag
├── AGENTS.md                   # Projektkonventionen für reproduzierbare Forschung
├── include/                    # Öffentliche C-ABI (gate.h) & C++20-Header (ig/)
├── kernels/                    # Gemeinsame OpenCL/C17-Modellgleichungen (params.cl, model.cl)
├── src/                        # C17-Kern, OpenCL-Laufzeit, C++20-Adapter, CLI & Win32-UI
├── tests/                      # CTest-Invarianten (invariants.c)
├── configs/                    # Beispiel- und Basisparameter (parameters.json, h11.json)
├── analysis/                   # Validierung, Simulation, Kampagne, Grenzkurven & Reporting
├── scripts/                    # PowerShell-Automatisierung (research.ps1)
├── docs/                       # Prüfumfang (LIMITATIONS.md) & Labor-Screenshot (h11.png)
├── results/                    # Gespeicherte Versuchsreihen (pilot/, series/, replication/)
└── win64/                      # Crosskompilierte Windows-x64-Binärdateien (unsigniert)
```

---

## Prüfumfang und Grenzen

Eine vollständige Darstellung aller technischen und methodischen Grenzen findet sich in **[docs/LIMITATIONS.md](docs/LIMITATIONS.md)**. Hervorzuheben sind:

- **Plattformabdeckung:** CTest und OpenCL-Verifikation wurden unter Linux x86-64 (GCC 14.2, PoCL CPU) ausgeführt; die Windows-x64-Binärdateien wurden crosskompiliert und hinsichtlich PE-Format und DLL-Exporten geprüft. Ein nativer MSVC-Build-Test, GDI-UI-Test und ein Lauf auf physischer AMD-GPU stehen aus.
- **OpenCL-Pipeline:** Der OpenCL-Pfad nutzt eine gemischte Host/Device-Pipeline (Host-seitige geordnete FP64-Innovationssumme, Zustandstransfer je Schritt). Vollständige GPU-Residenz, Kachelung und Großskalen-Benchmarks sind offene Arbeitspunkte.
- **Methodik:** Die gespeicherten Serien (`series/` und `replication/`) liefern deskriptive Startzustandsvariationen mit gepaartem Bootstrap, aber keine präregistrierten konfirmatorischen p-Werte, keine vollständige Jacobi-/Bifurkationsanalyse und keine empirische V3-Kalibrierung.

---

## Zitierung

Dieses Repository enthält eine `CITATION.cff`-Datei (GitHub *„Cite this repository“*). BibTeX:

```bibtex
@software{kruemmel2026invisiblegate,
  author       = {Krümmel, Ralf},
  title        = {{The Invisible Gate 1.1 – Forschungsfassung}},
  year         = {2026},
  version      = {1.1.0},
  publisher    = {KR Research Labs},
  url          = {https://github.com/KR-Research-Labs/InvisibleGateLab}
}
```
