// Wort-Thermometer v2 – Anzeige-Gehaeuse (OpenSCAD), 12 x 7 Buchstaben im 20-mm-Raster
// Aussenmass ca. 249 x 149 x 28 mm. Aufbau wie die Wortuhr:
//   front   Rahmen + Front mit Buchstaben + Lichtkammern, LED-Panels werden angeschraubt (M2 2,2 x 6,5)
//   deckel  Rueckdeckel zum Einklipsen, innen Arduino Nano und 433-MHz-Empfaenger (Clips),
//           USB-C-Buchsenplatine (5 V) an der Unterkante, drei Aufhaengungen (Butternut-Form)
//
// Benoetigt das Submodul hardware/ws2812b-snap-panel:  git submodule update --init
// Export:
//   openscad -D part=\"front\"       -o stl/front.stl        wordthermometer.scad
//   openscad -D part=\"front_klar\"  -o stl/front_klar.stl   wordthermometer.scad
//   openscad -D part=\"deckel\"      -o stl/deckel.stl       wordthermometer.scad
use <../hardware/ws2812b-snap-panel/mechanik/snap_panel.scad>

part = "baugruppe";      // baugruppe | front | front_klar | deckel | bild
letter_size = 14;        // groesster Wert, bei dem Ö (17,5 mm hoch) in die 18,8-mm-Kammer passt
POSTS = "beide";         // zwei Schraubdome je Zelle (beide M2-Loecher der Zelle)
FINS = true;             // Kammerwaende greifen an jeder Zellkante in die Fraesschlitze (kein Streulicht)

ROWS = 7; COLS = 12;
LETTERS = [
    "ESVHATEMINUS",
    "ACHTZWEIVIER",
    "IDREINEUNULL",
    "ELFÜNFSIEBEN",
    "SECHSZEHNUND",
    "ZWANZIGZWÖLF",
    "DREIßIGTGRAD",
];

// 433-MHz-Empfaenger ohne Stiftleiste. RXB6: ca. 30 x 14 mm, XY-MK-5V: 30 x 14 mm. BITTE NACHMESSEN.
RX_PCB = [30.0, 14.0, 1.6];
RX_PARTS = 4.0;          // hoechstes Bauteil auf dem Empfaenger (Quarz/Spule), BITTE NACHMESSEN
// Hoehe des Elektronikraums: Empfaenger (Rippe 2 + Platine + Bauteile) bzw. Nano ohne Stiftleisten
// (Rippe 1,8 + 1,6 + USB-Buchse 4), dazu 1 mm Luft unter der LED-Platine.
CAV = max(2 + RX_PCB[2] + RX_PARTS, 1.8 + 1.6 + 4) + 1;

I = sp_inner(ROWS, COLS);
NANO_POS = [-I[0] / 2 + 40, -I[1] / 2 + 28];
RX_POS   = [I[0] / 2 - 40, -I[1] / 2 + 28];     // Antennendraht (17,3 cm) im Deckel nach oben fuehren
USBC_X   = -30;
LDR      = [I[0] / 8, 4.5];

module electronics() {
    translate([NANO_POS[0], NANO_POS[1], sp_cover_t() - 0.01]) sp_nano_holder();
    translate([RX_POS[0], RX_POS[1], sp_cover_t() - 0.01]) sp_pcb_clip(RX_PCB[0], RX_PCB[1], RX_PCB[2]);
}

module front()       sp_front(LETTERS, ROWS, COLS, size = letter_size, cav = CAV, ldr = LDR, usbc_x = USBC_X,
                              posts = POSTS, fins = FINS);
module front_clear() sp_front_clear(LETTERS, ROWS, COLS, size = letter_size, cav = CAV);
module deckel()      sp_cover(ROWS, COLS, usbc_x = USBC_X) electronics();

// ---------------- Bild fuer die README ----------------
// Front von vorn, leuchtende Woerter in der Firmware-Farbe (blau = kalt): [Reihe, Spalte, Laenge, Farbe].
// "ES HAT MINUS ACHTZEHN GRAD" (-18 Grad)
BILD = [
    [0, 0, 2, "#5aa8ff"], [0, 3, 3, "#5aa8ff"], [0, 7, 5, "#5aa8ff"],   // ES HAT MINUS
    [1, 0, 4, "#5aa8ff"], [4, 5, 4, "#5aa8ff"],                         // ACHT ZEHN
    [6, 8, 4, "#5aa8ff"],                                               // GRAD
];
function join(v, i = 0) = i >= len(v) ? "" : str(v[i], join(v, i + 1));
function an(r, c, f) = len([for (w = BILD) if (w[0] == r && c >= w[1] && c < w[1] + w[2] && (f == undef || w[3] == f)) 1]) > 0;
function maske(f, aus = false) = [for (r = [0:ROWS - 1])
    join([for (c = [0:COLS - 1]) (aus ? !an(r, c) : an(r, c, f)) ? LETTERS[r][c] : " "])];
module bild() {
    color("#1b1b1b") front();
    color("#454545") translate([0, 0, H - sp_skin_t()]) linear_extrude(sp_skin_t())
        sp_letters_2d(maske(undef, true), ROWS, COLS, letter_size);
    for (f = [for (i = [0:len(BILD) - 1]) if (len([for (j = [0:i - 1]) if (i > 0 && BILD[j][3] == BILD[i][3]) 1]) == 0) BILD[i][3]])
        color(f) translate([0, 0, H - sp_skin_t()]) linear_extrude(sp_skin_t() + 0.02)
            sp_letters_2d(maske(f), ROWS, COLS, letter_size);
}

H = sp_height(CAV);
if (part == "front") rotate([180, 0, 0]) translate([0, 0, -H]) front();
else if (part == "front_klar") rotate([180, 0, 0]) translate([0, 0, -H]) front_clear();
else if (part == "deckel") deckel();
else if (part == "bild") bild();
else {
    color("dimgray") front();
    color("lightblue", 0.7) front_clear();
    color("tan") translate([0, 0, -40]) deckel();
}
