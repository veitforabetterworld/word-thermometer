// Wort-Thermometer v2 – Gehaeuse fuer den Aussensender (OpenSCAD)
//
// Kasten zur Wandmontage (an einer schattigen Stelle, z. B. Nordseite unter dem Dachvorsprung):
//   unterteil  Rueckwand + Waende. Innen eingeklipst: Arduino Nano (ohne Stiftleisten, USB-Buchse zeigt
//              nach unten zur Kabeldurchfuehrung, Platz fuer den Stecker) und FS1000A daneben.
//              Zwei Laschen zum Anschrauben an die Wand. Alle Kabel kommen von UNTEN:
//              Fuehlerkabel DS18B20, USB-Stromkabel, Antennendraht (haengt senkrecht nach unten).
//   deckel     Frontplatte mit umlaufendem Kragen, der ueber die Waende greift (Regen laeuft aussen ab),
//              innen eine Nut fuer eine TPU-Dichtung (optional). 4 Schrauben M3 (Senkkopf) in
//              Einschmelzmuttern oder direkt als Kunststoffschrauben 3 x 12.
//   dichtung   optional, TPU 95A
//
// Den Fuehler (wasserdichter DS18B20) nicht im Gehaeuse lassen: Er haengt unten frei im Schatten,
// sonst misst er die Waerme von Nano und Sonne.
//
// Export: openscad -D part=\"unterteil\" -o stl/sender_unterteil.stl aussensender.scad  (ebenso deckel, dichtung)
// Druck: PETG oder ASA (UV-bestaendig), Unterteil mit der Rueckwand nach unten, Deckel mit der Aussenseite nach unten.
use <../hardware/ws2812b-snap-panel/mechanik/snap_panel.scad>

part = "baugruppe";      // baugruppe | unterteil | deckel | dichtung
$fn = 48;

IW = 62; IH = 80; ID = 24;      // Innenraum: Breite, Hoehe, Tiefe
T = 3;                          // Wand
B = 2.5;                        // Rueckwand
LT = 2.5;                       // Deckelplatte
SKIRT = 6;                      // Kragen des Deckels ueber den Waenden
G = 0.3;                        // Spiel
R = 3;                          // Aussenradius
OW = IW + 2 * T; OH = IH + 2 * T;
SCREW = [[-IW / 2 + 3.5, -IH / 2 + 3.5], [IW / 2 - 3.5, -IH / 2 + 3.5], [-IW / 2 + 3.5, IH / 2 - 3.5], [IW / 2 - 3.5, IH / 2 - 3.5]];
INSERT_D = 4.0;                 // Einschmelzmutter M3 (oder 2,5 fuer Kunststoffschraube 3 x 12)
FS1000A = [19.0, 19.0, 1.0];    // Sender ohne Stiftleiste, BITTE NACHMESSEN
// Kabeldurchfuehrungen unten: [x, Durchmesser]
NANO_X = -14;                   // Nano senkrecht, USB-Ende unten; davor ca. 30 mm Platz fuer den Stecker
NANO_USB_Y = -IH / 2 + 30;      // y der USB-Kante
FS_POS = [16, 6];               // Sender rechts neben dem Nano
HOLES = [[NANO_X, 5.5],         // USB-Kabel (Stecker innen einstecken, Kabel durch das Loch nach unten)
         [2, 4.5],              // DS18B20-Kabel
         [FS_POS[0] + 4, 2.2]]; // Antennendraht
DRAIN = [[-IW / 2 + 8, 2.5], [IW / 2 - 8, 2.5]];   // Kondenswasser-Abfluss

module rr(size, r, h) linear_extrude(h) offset(r) offset(-r) square(size, center = true);

module unterteil() {
    difference() {
        union() {
            rr([OW, OH], R, B + ID);
            // Wandlaschen links/rechts
            for (s = [-1, 1]) translate([s * (OW / 2 + 6), 0, 0]) difference() {
                hull() { translate([-s * 6, 0, 0]) rr([4, 30], 1, B + 2); cylinder(d = 14, h = B + 2); }
                translate([0, 0, -1]) cylinder(d = 4.5, h = 10);
                translate([0, 0, B + 2 - 2.6]) cylinder(d1 = 4.5, d2 = 9.2, h = 2.61);   // Senkkopf
            }
        }
        translate([0, 0, B]) rr([IW, IH], 1, ID + 1);
        // Kabel unten (Wand bei y = -OH/2)
        for (h = concat(HOLES, DRAIN))
            translate([h[0], -OH / 2 - 1, B + (h[1] > 3 ? 5.5 : h[1] / 2)]) rotate([-90, 0, 0]) cylinder(d = h[1], h = T + 2);
    }
    // Schraubdome
    for (p = SCREW) translate([p[0], p[1], 0]) difference() {
        hull() { cylinder(d = 7, h = B + ID); translate([sign(p[0]) * 3.5 - 0.5, sign(p[1]) * 3.5 - 0.5, 0]) cube([1, 1, B + ID]); }
        translate([0, 0, B + ID - 7]) cylinder(d = INSERT_D, h = 8);
    }
    // Halter auf der Rueckwand: Nano oben (USB-Ende nach rechts), Sender darunter
    translate([NANO_X, NANO_USB_Y + 21.6, B - 0.01]) rotate(-90) sp_nano_holder();
    translate([FS_POS[0], FS_POS[1], B - 0.01]) rotate(90) sp_pcb_clip(FS1000A[0], FS1000A[1], FS1000A[2]);
}

module deckel() {
    difference() {
        union() {
            rr([OW + 2 * (G + 1.6), OH + 2 * (G + 1.6)], R + 1.6, LT);
            // Kragen ueber die Waende (unten offen, damit Wasser ablaufen kann)
            difference() {
                rr([OW + 2 * (G + 1.6), OH + 2 * (G + 1.6)], R + 1.6, LT + SKIRT);
                translate([0, 0, -1]) rr([OW + 2 * G, OH + 2 * G], R + G, LT + SKIRT + 2);
            }
            // innerer Rand, greift in den Innenraum (Labyrinth)
            difference() {
                rr([IW - 2 * G, IH - 2 * G], 1, LT + 3);
                translate([0, 0, -1]) rr([IW - 2 * G - 3, IH - 2 * G - 3], 1, LT + 5);
                // Ecken frei lassen fuer die Schraubdome (Dom reicht bis 7,5 mm in die Ecke)
                for (p = SCREW) translate([sign(p[0]) * IW / 2 - (p[0] > 0 ? 9 : 0), sign(p[1]) * IH / 2 - (p[1] > 0 ? 9 : 0), -1]) cube([9, 9, 10]);
            }
        }
        // Schrauben (Senkkopf von aussen)
        for (p = SCREW) translate([p[0], p[1], -1]) {
            cylinder(d = 3.4, h = 10);
            cylinder(d1 = 6.6, d2 = 3.4, h = 1 + 1.6);
        }
        // Nut fuer TPU-Dichtung auf der Wandoberkante
        translate([0, 0, LT - 1.2]) difference() {
            rr([OW - T + 1.6, OH - T + 1.6], R, 1.21 + 0.01);
            translate([0, 0, -1]) rr([OW - T - 1.6, OH - T - 1.6], R, 4);
        }
        // Schrift
        translate([0, 0, -0.01]) linear_extrude(0.6) mirror([1, 0, 0])
            text("AUSSEN", size = 6, halign = "center", valign = "center", font = "Liberation Sans:style=Bold");
    }
}

module dichtung() {
    difference() {
        rr([OW - T + 1.4, OH - T + 1.4], R, 1.8);
        translate([0, 0, -1]) rr([OW - T - 1.4, OH - T - 1.4], R, 4);
    }
}

if (part == "unterteil") unterteil();
else if (part == "deckel") deckel();
else if (part == "dichtung") dichtung();
else {
    color("lightgray") unterteil();
    color("white", 0.6) translate([0, 0, B + ID + LT + 0.01]) rotate([0, 180, 0]) deckel();
}
