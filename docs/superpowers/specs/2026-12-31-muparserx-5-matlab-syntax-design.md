# muparserx 5.0: neue Eval-Schnittstelle und MATLAB-nahe Matrix-Syntax

Stand: 2026-12-31, Basis: 4.0.14 (502f211)

Kennzeichnung: **[E]** = im Gespräch entschieden, **[V]** = Vorschlag des Autors,
beim Lesen bitte prüfen.

## Warum

- Die heutige Matrix-Syntax gefällt nicht. Eine beliebige Matrix lässt sich gar nicht als
  Literal schreiben; `OprtCreateArray` sperrt verschachtelte Klammern ausdrücklich.
- Die `Eval`-Schnittstelle der Callbacks gefällt nicht und lässt nur ein Ergebnis zu.
  Funktionen sollen mehrere Werte zurückgeben können.
- 5.0 ist ein Major-Release. Alles Inkompatible gehört hier hinein.

## Ziele

1. Eine einzige `Eval`-Form, bei der Ergebnisse direkt in den Wertestack geschrieben werden. **[E]**
2. Funktionen mit mehreren Rückgabewerten, Aufruf mit `[q,r] = f(x)`. **[E]**
3. Matrix-Literale `[1,2;3,4]` und 1-basierter Zugriff `A(1,2)`.
4. Bereiche `1:5`, `A(1,:)`, `A(1:2,2:3)` und `end` als Index. **[E]**
5. Elementweise Operatoren und Funktionen.
6. Der Weg zu weiterer MATLAB-Syntax bleibt offen. **[E]**

Leitregel zu 6: Was in MATLAB etwas anderes bedeutet als in 5.0, ist in 5.0 ein Fehler. Aus einem
Fehler kann später gültige Syntax werden, ohne dass bestehende Ausdrücke anders rechnen.
Bewusste Ausnahmen stehen unter „Bekannte Widersprüche“.

## Nicht-Ziele

- Vollständige MATLAB-Kompatibilität.
- Nicht in 5.0, aber später möglich, weil heute wie in 5.0 ein Fehler: `[]`, `[~,i] = f(x)`,
  Cell-Arrays.
- Funktionen der linearen Algebra (`lu`, `qr`, `eig`, `svd`).

Was auf keinen Fall passieren darf: Ein Ausdruck aus 4.x liefert in 5.0 ohne Meldung ein
anderes Ergebnis. Ausnahmen, alle in den Umstiegshinweisen zu nennen: Vergleiche mit Matrizen,
`A*2.*B` und `A'` mit komplexen Werten (siehe Teil 4) sowie Fälle, die in 4.x schon falsch rechneten.

## Rahmenbedingungen

- Mindestversion ist C++20, auch für Projekte, die muparserx einbinden. **[E]** Heute setzt `CMakeLists.txt`
  `-std=c++17`, `.clusterfuzzlite/build.sh` ebenso.
- Unterstützt werden mindestens die Compiler der CI: GCC 11 (Ubuntu 22.04), Visual Studio 2022, aktuelles
  Apple Clang. Daher keine Module und kein `std::format`. **[V]**
- Bestehender Code wird nicht nebenbei auf C++20-Stil umgebaut. **[V]**

## Teil 1: Eval

```cpp
class ICallback : public IToken
{
public:
    ICallback(ECmdCode code, const char_type* name, int argc = 1, int retc = 1);

    virtual void Eval(ptr_val_type* stack, int argc, int nret) = 0;
    int GetRetc() const;

protected:
    template<typename T>
    void Return(ptr_val_type* stack, int idx, const T& val);
};
```

- `stack[0..argc-1]` sind beim Eintritt die Argumente, `stack[0..retc-1]` beim Verlassen die Ergebnisse. **[E]**
- Die Klasse legt im Konstruktor mit `retc` fest, wie viele Werte sie höchstens liefert. **[E]**
- `nret` ist die Anzahl der Werte, die der Aufruf haben will: Anzahl der Ziele bei `[q,r] = f(x)`, sonst 1.
  Sie steht beim Parsen fest, es gilt `1 <= nret <= retc`. **[E]**
- Die Funktion muss mindestens `nret` Werte schreiben und darf bis zu `retc` schreiben. Einfache
  Funktionen ignorieren `nret` und schreiben immer alle.
- Der erste Wert ist der Hauptwert. Seine Bedeutung hängt nicht von `nret` ab. Einzige
  Ausnahme in 5.0 ist `size`, wegen MATLAB. **[E]**
- `argc` bleibt Parameter, weil es Funktionen mit beliebig vielen Argumenten gibt (`argc == -1` im Konstruktor).
- Operatoren (`IOprtBin`, `IOprtInfix`, `IOprtPostfix`) liefern immer genau einen Wert. **[V]**
- Die alte Signatur entfällt ersatzlos. Alte Nutzerklassen bleiben abstrakt und kompilieren nicht. **[E]**

Regeln für `Return`:

- Liegt auf dem Platz eine Variable, wird der **Platz** durch einen frischen Wert ersetzt. Die
  Variable selbst wird nie beschrieben.
- `val` darf auf den alten Inhalt des Platzes verweisen, auch auf eine Matrixzelle darin. Der neue
  Wert muss also fertig sein, bevor der alte freigegeben wird.
- Frische Werte kommen wie bisher aus dem `ValueCache` des Parsers. Der Parser bindet ihn nach dem
  Erzeugen des RPN an die Callbacks.

Ein Ergebnis mit 1x1 Elementen ist immer ein Skalar. `Return` setzt das für alle Operatoren und Funktionen
durch, auch für selbst geschriebene. In 4.x war das uneinheitlich: `ones(1)` lieferte einen Skalar, `eye(1)`
und `{5}` eine Matrix. Grenze: Eine 1x1-Matrix, die das C++-Programm als Variable anlegt, bleibt eine Matrix,
bis sie durch eine Funktion oder einen Operator geht. **[V]**

Regel für Implementierungen: erst alle Argumente lesen, dann schreiben. Die 74 vorhandenen
Implementierungen sind einzeln darauf durchzusehen, reines Suchen und Ersetzen genügt nicht.

Indexoperator: `stack[0]` ist die indizierte Matrix, `stack[1..]` sind die Indizes. Der Zugriff auf
`a_pArg[-1]` entfällt. Bei Variablen legt der Operator wie heute einen Verweis auf die Zelle in
`stack[0]` ab, damit `A(1,1) = 5` funktioniert. Er umgeht dafür `Return`.

Stackgröße: `RPN::Add` rechnet heute mit genau einem Ergebnis je Aufruf. Ein Aufruf belegt künftig
während der Auswertung `max(argc, retc)` Plätze. Danach zählt nur `stack[0]`, außer bei einer
Mehrfachzuweisung.

In 5.0 braucht nur `size` den Parameter `nret`. Er steht in der Signatur, damit auch `svd` oder `eig`
später je nach Anzahl der Ziele anders antworten können und Funktionen ohne feste Höchstzahl (wie `deal`) möglich sind, ohne `Eval` noch einmal zu ändern.

## Teil 2: Mehrfachzuweisung

`[q,r] = f(x)`

- Eine `[`-Gruppe ist eine Zielliste, wenn sie am Anfang einer Anweisung (Ausdrucks- oder
  Zeilenanfang) steht und nach der passenden `]` ein `=` folgt, aber kein `==`. **[V]**
- Ziele sind einfache Variablennamen. Matrixzellen als Ziel sind in 5.0 ein Fehler. **[V]**
- Rechts steht genau ein Funktionsaufruf. `[a,b] = f(x)+1` ist ein Fehler. **[V]**
- Mehr Ziele als Rückgabewerte: Fehler beim Parsen. Weniger Ziele: überzählige Werte verfallen. **[E]**
- `[a] = f(x)` ist erlaubt. Zuweisung von links nach rechts, bei `[a,a]` gewinnt der letzte Wert. **[V]**
- Der Wert der Anweisung ist der erste Rückgabewert. **[V]**
- Die Ziele werden erst beschrieben, wenn die Funktion fertig ist. `[a,b] = f(b,a)` rechnet also mit
  den alten Werten. **[V]**
- Unbekannte Namen verhalten sich wie links von `=`: mit Auto-Create anlegen, sonst Fehler. **[V]**

## Teil 3: Syntax

### Literale

| Ausdruck | Ergebnis |
|---|---|
| `[1,2,3]` | Zeilenvektor |
| `[1;2;3]` | Spaltenvektor |
| `[1,2;3,4]` | 2×2-Matrix |
| `[5]` | Skalar 5 |
| `[A,B]` / `[A;B]` | nebeneinander / untereinander setzen |
| `[1,2;3]` | Fehler `ecMATRIX_DIMENSION_MISMATCH` |
| `[]`, `[1,2;]`, `[1,2,]` | Fehler **[V]** |

- Elemente dürfen wie bisher Skalare jedes Typs sein, dazu Matrizen passender Größe.
- `;` ist nur direkt in `[ ]` erlaubt, Zeilenumbrüche in `[ ]` sind ein Fehler. **[V]**
- `{` und `}` sind immer ein Fehler (`ecUNEXPECTED_CURLY_BRACKET`), in MATLAB sind es Cell-Arrays. **[E]**
- `[` leitet dort ein Literal ein, wo ein Wert stehen darf. An einer Indexposition ist `[` ein Fehler
  (`ecUNEXPECTED_SQR_BRACKET`). Achtung: `noVAL` ist nach `]` und `}` heute nicht gesetzt und muss dort
  ergänzt werden, um beides sicher zu unterscheiden.
- Eine Matrixzelle enthält nie eine Matrix. `A(1,1) = [1,2,3]` ist ein Fehler. **[V]**

### Leerzeichen in Literalen

Leerzeichen trennen Elemente nach denselben Regeln wie in MATLAB. **[E]** Das gilt direkt in `[ ]`, nicht
innerhalb runder Klammern darin, und ebenso für die Ziele einer Mehrfachzuweisung (`[r c] = size(A)`).

| Ausdruck | Ergebnis |
|---|---|
| `[1 2;3 4]` | wie `[1,2;3,4]` |
| `[1 -2]`, `[a +b]` | zwei Elemente |
| `[1-2]`, `[1 - 2]`, `[1- 2]` | ein Element |
| `[a (1)]` | zwei Elemente |
| `[a(1)]` | ein Element, Index |
| `[(1 -2)]`, `[f(1 -2)]` | ein Element |
| `[sin (1)]`, `[a ']` | Fehler |

Benannte Operatoren wie `and` und `or` bleiben Operatoren. Damit `[a +b]` in beiden Paketen geht, bekommt das
komplexe Paket das bisher fehlende Vorzeichen `+`.

### Index

- `A(z,s)`, 1-basiert, Zeile zuerst. `A(k)` zählt spaltenweise, bei Vektoren also einfach durch.
- `A[0,0]` ist ein Fehler. Bliebe `[ ]` gültig, lieferte `A[1,1]` stillschweigend ein anderes Element. **[E]**
- Ein Index darf überall stehen, wo heute `[` als Index erlaubt ist, also auch `A'(1,2)` und `(A')(1,2)`. **[V]**
- Funktionsaufruf oder Index entscheidet der Name. `DefineFun` muss dafür auch Namen vorhandener
  Variablen und Konstanten ablehnen, heute prüft es nur Funktionen. **[V]**
- Ein unbekannter Name vor `(` ist ein Fehler, auch mit Auto-Create und in `GetExprVar()`. Sonst würde aus
  einem vertippten Funktionsnamen eine Variable. **[V]**
- Index kleiner 1 oder zu groß: `ecINDEX_OUT_OF_BOUNDS`, auch beim Zuweisen. Matrizen wachsen nicht.
- Mehr als zwei Indizes: `ecINDEX_DIMENSION`.
- Die C++-API (`At(0,0)`) bleibt 0-basiert. **[E]**
- `end` ist außerhalb eines Index reserviert: nicht als Variable, Konstante, Funktion oder Auto-Create-Name zulässig
  (`ecINVALID_NAME`). **[E]**

### Index umschalten

`SetIndexStyle(style, base)` legt pro Parser die Klammerform (`idxPARENTHESES`, `idxBRACKETS`) und den ersten
Index (0 oder 1) fest. Standard ist `m(1,2)` ab 1 wie in MATLAB, `m[0,1]` ab 0 entspricht Version 4.

- Die jeweils andere Klammerform ist ein Fehler.
- `end` und die Positionen von `max`, `min` und `sort` richten sich nach dem ersten Index.
- **[E]** Kopien eines Parsers übernehmen die Einstellung, Ändern übersetzt den Ausdruck neu.

### Bereiche

- `a:b` und `a:schritt:b` liefern einen Zeilenvektor. Vorrang wie in MATLAB: `1:n+1` ist `1:(n+1)`. **[E]**
- Rundungsfehler werden ausgeglichen, `0:0.1:0.3` hat vier Elemente.
- Leere Bereiche (`3:1`) und Schrittweite 0 sind `ecEMPTY_MATRIX`, weil es keine leeren Matrizen gibt. **[V]**
- Ein `:` gehört zum offenen `?` auf derselben Klammerebene, sonst ist es ein Bereich. Neben `? :` muss ein
  Bereich in Klammern stehen: `a ? (1:3) : 5`. **[V]**
- Als Index sind Vektoren und Matrizen erlaubt: `v(2:4)`, `v([3 1])`, `A(1:2,:)`. Ein `:` allein wählt alles.
  Die Form des Ergebnisses folgt MATLAB, `v(:)` ist immer eine Spalte.
- `end` steht für den letzten Index des innersten Index, auch in Funktionsaufrufen: `v(min(end,2))`. **[E]**
- Mehrere Elemente sind immer eine Kopie, Zuweisen geht nur an einzelne Elemente. `A(1,:) = ...` ist ein Fehler.

### Ausgabe

`ToString` schreibt Matrizen heute als `{{2, 1}; {2, 1}}`. In 5.0 wird daraus `[2, 1; 2, 1]`, damit
die Ausgabe wieder als Eingabe taugt. **[V]**

## Teil 4: Elementweise Rechnung

- Neu: `.*`, `./`, `.^`, gleicher Vorrang und gleiche Assoziativität wie `*`, `/`, `^`. **[V]**
  Beide Seiten gleich groß oder eine Seite skalar, sonst `ecMATRIX_DIMENSION_MISMATCH`.
- In `2.*A`, `2./A` und `2.^A` gehört der Punkt zum Operator, nicht zur Zahl. `A*2.*B` bedeutet damit wie in
  MATLAB `(A*2).*B`, in 4.x war es `A*2.0*B`. **[V]**
- `+`, `-`, `*` und die Vorzeichen rechnen in beiden Paketen richtig mit Matrizen. Heute beachten sie
  teilweise nur die erste Spalte. `*` ist immer das Matrixprodukt; `Spalte*Spalte`, im nicht komplexen
  Paket bisher ein Skalarprodukt, wird zum Fehler. **[E]**
- `A'` transponiert und konjugiert komplexe Werte, `A.'` transponiert nur. In 4.x hat `A'` nicht konjugiert. **[E]**
- `A+1`, `1-A` und `A/2` rechnen mit einem Skalar elementweise. `2/A` und `A/B` bleiben Fehler. **[E]**
- `A^n` ist die Matrixpotenz für quadratische Matrizen und ganze Zahlen. Negative Exponenten benutzen die
  Inverse, `2^A` bleibt ein Fehler. **[E]**
- `==` und `!=` rechnen mit mindestens einer Matrix elementweise und liefern eine Matrix aus
  Wahrheitswerten, mit denselben Größenregeln. `<`, `>`, `<=`, `>=` ebenso. **[V für die vier]**
  Der C++-Vergleich `operator==` vergleicht weiterhin als Ganzes. Heute berücksichtigt er dabei nur die
  erste Spalte, das wird behoben.
- Einstellige mathematische Funktionen (`sin`, `exp`, `sqrt`, `abs`, ...) rechnen auf Matrizen
  elementweise, in beiden Paketen (komplex und nicht komplex). Dazu gehören auch `real`, `imag`, `conj` und
  `arg`. `norm(A)` ist ein Fehler, siehe „Bekannte Widersprüche“. **[V]**
- Alle übrigen skalaren Funktionen und Operatoren melden bei einer Matrix einen Typfehler. Heute
  liefern `A^2` (4.x) und, im nicht komplexen Paket, `sin(A)` stillschweigend 0.

### Wahrheitswerte

- `~x` ist das logische Nicht, nur für Wahrheitswerte. `~=` ist gleichbedeutend mit `!=`. **[E]**
- `&` und `|` verknüpfen auch Wahrheitswerte, bei Matrizen elementweise. Ganze Zahlen werden weiter bitweise
  verknüpft, Zahlenmatrizen sind ein Fehler, weil MATLAB sie logisch verknüpft. **[E]**
- `v(v>2)` wählt die Elemente aus, für die die Bedingung zutrifft. Die Maske muss genau so viele Elemente haben
  wie `v`. Trifft nichts zu, ist das `ecEMPTY_MATRIX`. **[E]**
- `any(v)` und `all(v)` für Vektoren aus Wahrheitswerten, `sum(v>2)` zählt. **[E]**

### Lineare Algebra

- `A\b` löst `A*x = b`, dazu `inv(A)` und `det(A)`. Ist `A` nicht quadratisch, werden die kleinsten
  Fehlerquadrate bestimmt. Mit einem Skalar links ist es die elementweise Division.
- Gerechnet wird über die Schnittstelle `ILinAlg` (`Solve` und `Det`, reell und komplex), austauschbar mit
  `ParserXBase::SetLinAlg`. Kopien eines Parsers teilen sich das Objekt, `nullptr` stellt das eingebaute wieder her.
- Eingebaut sind LU mit Pivotsuche und QR mit Spaltentausch, ohne Abhängigkeit. `mpLinAlgEigen.h` ist ein
  Adapter für Eigen und wird nicht mit muparserx übersetzt.
- MATLAB warnt bei (fast) singulären Matrizen nur, hier ist es `ecSINGULAR_MATRIX`. Grenze ist wie dort eine
  reziproke Konditionszahl unter `eps`. **[E]**

### Speicherung

- Eine Matrix speichert reelle Zahlen, komplexe Zahlen oder Wahrheitswerte dicht gepackt und spaltenweise,
  mit einem Typ für die ganze Matrix. Matrizen mit Texten verwenden weiter ein `Value` pro Element.
- Der Typ passt sich dem Inhalt an: `[true 5]` wird zu `[1 5]`, eine komplexe Zahl macht die ganze Matrix
  komplex. Ergebnisse ohne Imaginärteile werden wieder reell. **[E]** `["a" 1]` bleibt gemischt.
- `Value::At()` liefert weiterhin eine Referenz. Die Matrix wechselt dafür dauerhaft zu einem `Value` pro
  Element. **[E]** Zuweisungen aus Ausdrücken machen solche Referenzen nicht ungültig, solange die Größe gleich bleibt.
- `A(1,:) = [7 8]` und `v(v>2) = 0` ändern die Variable über die Positionen der Elemente. Die Form muss
  passen, nur die Richtung von Vektoren ist egal. **[E]** Trifft eine Bedingung nichts, ändert ein
  einzelner Wert nichts.

## Teil 5: Funktionen

| Funktion | Rückgabe | Regeln |
|---|---|---|
| `[w,k] = max(v)`, `min(v)` | Wert, Position | ein Vektor oder wie bisher Einzelwerte `max(1,2,3)`; bei Gleichstand die erste Position |
| `sum(v)` | Summe | ein Vektor oder wie bisher Einzelwerte **[E]** |
| `[s,k] = sort(v)` | sortiert, alte Positionen | aufsteigend, stabil; Ausrichtung des Vektors bleibt erhalten |
| `[g,u,v] = gcd(a,b)` | ggT und Faktoren | ganze Zahlen; `g = u*a + v*b`, `g >= 0`, `gcd(0,0) = 0` |
| `s = size(A)`, `[r,c] = size(A)` | ein Ziel: Zeilenvektor `[Zeilen, Spalten]` wie bisher; zwei Ziele: Zeilen, Spalten | `retc = 2`, unterscheidet nach `nret` |
| `[theta,r] = cart2pol(x,y)` | Winkel, Radius | Skalare; `theta = atan2(y,x)` |
| `[x,y] = pol2cart(theta,r)` | Koordinaten | Skalare |

- Positionen sind 1-basiert. **[V]**
- `max`, `min`, `sum` und `sort` melden bei Matrizen mit mehreren Zeilen und Spalten einen Fehler, weil
  MATLAB dort spaltenweise rechnet. Ebenso `max(v,3)` mit einem Vektor. **[V]**

## Bekannte Widersprüche zu MATLAB

Sie bleiben, damit normale Formeln nicht stillschweigend anders rechnen:

| Ausdruck | muparserx | MATLAB |
|---|---|---|
| `2^3^2` | 512 | 64 |
| `6&3` | 2 (bitweise) | `true` |
| `norm(3)` | 9 (Betragsquadrat) | 3 (Länge) |
| `0==2<3` | `false`, `<` bindet stärker als `==` | `true`, von links nach rechts |

Alle vier sind gewöhnliche, über Pakete registrierte Operatoren und Funktionen. Ein späteres MATLAB-Paket kann sie
anders definieren.

## Ansätze

**Eval**

1. Rückgabewert `Value Eval(const ArgList&)`: am saubersten, aber nur ein Ergebnis. Verworfen.
2. Zusätzliche Methode neben dem alten `Eval`: bestehende Funktionen bleiben unverändert, dafür gibt
   es zwei Schnittstellen. Verworfen, 5.0 soll nur eine Form haben.
3. **Gewählt:** eine Form, die in den Stack schreibt. Alle Implementierungen und Nutzerfunktionen
   müssen umgestellt werden.

**Matrix-Syntax**

1. `{1,2;3,4}` ergänzen: klein und kompatibel, aber eine Sackgasse in Richtung MATLAB. Verworfen.
2. Volle MATLAB-Syntax in 5.0: deutlich größer, vor allem Teilbereiche als Zuweisungsziel. Verworfen.
3. **Gewählt:** MATLAB-nahe Schreibweise, Mehrdeutiges ist ein Fehler.

## Reihenfolge

Nach jedem Schritt ist die Bibliothek lauffähig und getestet.

1. Build auf C++20 umstellen, dann `Eval`, Syntax unverändert. Alle bestehenden Tests laufen mit unveränderten Ausdrücken und
   Ergebnissen durch.
2. Mehrere Rückgabewerte in `ICallback`, `RPN` und Stackberechnung.
3. Literale `[ ]`, Leerzeichen als Trenner und Mehrfachzuweisung. Index `A(1,2)`, `end`, `{ }` und die Ausgabe
   gehören in denselben Schritt, weil `[ ]` sonst doppelt belegt wäre.
4. Bereiche, Index mit Vektor, `:` und `end`.
5. Elementweise Operatoren und Funktionen.
6. Neue Funktionen aus Teil 5.
7. Version 5.0.0, Changelog, Readme mit Umstiegshinweisen, `sample/example.cpp`.

## Prüfung

- Tests laufen über `ParserTester` in `mpTest.cpp`. Ausdrücke mit `[ ]` und `{ }` werden umgeschrieben, dazu
  kommt je Zeile der Tabellen oben mindestens ein Test, für jede verbotene Schreibweise ein `ThrowTest`.
- `ParserTester` vergleicht Matrizen heute ohne Spaltenzahl und nur nach Realteil. Das wird vor den neuen
  Matrixtests verschärft. Matrixtests laufen mit beiden Paketen.
- Die alte Syntax (`{1,2,3}`, `A[0,0]`) wird ausdrücklich als Fehler getestet.
- Eigene Tests für `Return`: Variable als erstes Argument bleibt unverändert, `val` verweist auf den alten
  Platz, mehr Rückgabewerte als Argumente, Aufruf ohne Argumente. Zusätzlich ein Lauf mit AddressSanitizer.
- `ones(3)` wurde in 4.x gegen einen Spaltenvektor geprüft und bestand nur wegen der fehlenden Spaltenprüfung.
- Der Fuzzer in `.clusterfuzzlite` baut weiterhin.
- Geschwindigkeit vor und nach Schritt 1 messen. `bench()` aus `sample/example.cpp` bietet sich an. Wird es
  im Mittel mehr als 5 % langsamer, wird das vor Schritt 2 geklärt. **[V]**

## Dem Umsetzenden überlassen

- Wie die Mehrfachzuweisung im RPN dargestellt wird.
- Ob die Befehlscodes `cmIO`/`cmIC`/`cmCBO`/`cmCBC` umgewidmet oder ersetzt werden.
- Welche vorhandenen Fehlercodes für neue Syntaxfehler dienen, soweit oben keiner genannt ist.
  Neue Codes nur, wenn keiner passt.
- Grundsatz: kleinstmöglicher Eingriff, kein Umbau nebenbei.
