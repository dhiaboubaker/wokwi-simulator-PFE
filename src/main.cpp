#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Projet PlatformIO/Wokwi : convoyeur automatise ESP32
// Toutes les temporisations utilisent millis(), sans appel bloquant.

const int STEP_PIN = 19;
const int DIR_PIN = 5;
const int LCD_SDA_PIN = 21;
const int LCD_SCL_PIN = 22;
const int LED_VERTE_PIN = 25;
const int LED_ROUGE_PIN = 26;
const int LED_BLEUE_PIN = 27;
const int RELAIS_PIN = 23;
const int IR_PIN = 18;

const unsigned long DUREE_INITIALISATION_MS = 1000;
const unsigned long DUREE_ATTENTE_DEMARRAGE_MS = 1000;
const unsigned long DUREE_MARCHE_MS = 2000;
const unsigned long DUREE_PAUSE_MS = 5000;
const unsigned long DUREE_ETIQUETAGE_MS = 1000;
const unsigned long INTERVALLE_LCD_MS = 300;
const unsigned long INTERVALLE_SERIAL_MS = 1000;
const unsigned long INTERVALLE_STEP_MS = 2;
const unsigned long INTERVALLE_CLIGNOTEMENT_DEFAUT_MS = 500;

LiquidCrystal_I2C lcd(0x27, 20, 4);

enum EtatSysteme {
  INITIALISATION,
  ATTENTE_DEMARRAGE,
  MARCHE_CONVOYEUR,
  PAUSE_CONVOYEUR,
  ETIQUETAGE,
  CYCLE_TERMINE,
  DEFAUT
};

int posteActuel = 1;
int qteActuelle = 0;
const int qteCible = 5;
bool etiquetageActif = false;
bool moteurActif = false;
EtatSysteme etatActuel = INITIALISATION;

unsigned long entreeEtatMillis = 0;
unsigned long dernierStepMillis = 0;
unsigned long dernierLcdMillis = 0;
unsigned long dernierSerialMillis = 0;
unsigned long dernierClignotementMillis = 0;

bool stepNiveauHaut = false;
bool ledRougeDefaut = false;
bool affichageForce = true;
bool serialForce = true;
String dernierSnapshotLcd = "";
String dernierSnapshotSerial = "";

void setupPins();
void updateLCD();
void updateSerial();
void setLeds();
void startMotor();
void stopMotor();
void stepMotor();
void updateFSM();

const char *etatToString(EtatSysteme etat) {
  switch (etat) {
    case INITIALISATION:
      return "INITIALISATION";
    case ATTENTE_DEMARRAGE:
      return "ATTENTE_DEMARRAGE";
    case MARCHE_CONVOYEUR:
      return "MARCHE_CONVOYEUR";
    case PAUSE_CONVOYEUR:
      return "PAUSE_CONVOYEUR";
    case ETIQUETAGE:
      return "ETIQUETAGE";
    case CYCLE_TERMINE:
      return "CYCLE_TERMINE";
    case DEFAUT:
      return "DEFAUT";
    default:
      return "INCONNU";
  }
}

void marquerAffichage() {
  affichageForce = true;
  serialForce = true;
}

void changerEtat(EtatSysteme nouvelEtat) {
  if (etatActuel == nouvelEtat) {
    return;
  }

  EtatSysteme ancienEtat = etatActuel;
  etatActuel = nouvelEtat;
  entreeEtatMillis = millis();

  switch (nouvelEtat) {
    case INITIALISATION:
    case ATTENTE_DEMARRAGE:
    case PAUSE_CONVOYEUR:
    case ETIQUETAGE:
    case CYCLE_TERMINE:
    case DEFAUT:
      stopMotor();
      break;

    case MARCHE_CONVOYEUR:
      etiquetageActif = false;
      startMotor();
      break;
  }

  if (nouvelEtat == PAUSE_CONVOYEUR && ancienEtat == MARCHE_CONVOYEUR) {
    if (posteActuel < 4) {
      posteActuel++;
    }
  }

  if (nouvelEtat == ETIQUETAGE) {
    etiquetageActif = true;
  }

  if (nouvelEtat == CYCLE_TERMINE || nouvelEtat == DEFAUT) {
    etiquetageActif = false;
  }

  marquerAffichage();
}

void setup() {
  Serial.begin(115200);
  setupPins();

  Wire.begin(LCD_SDA_PIN, LCD_SCL_PIN);
  lcd.init();
  lcd.backlight();
  lcd.clear();

  entreeEtatMillis = millis();
  stopMotor();
  marquerAffichage();
  updateLCD();
  updateSerial();
}

void loop() {
  updateFSM();
  stepMotor();
  setLeds();
  updateLCD();
  updateSerial();
}

void setupPins() {
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(LED_VERTE_PIN, OUTPUT);
  pinMode(LED_ROUGE_PIN, OUTPUT);
  pinMode(LED_BLEUE_PIN, OUTPUT);
  pinMode(RELAIS_PIN, OUTPUT);
  pinMode(IR_PIN, INPUT);

  digitalWrite(STEP_PIN, LOW);
  digitalWrite(DIR_PIN, HIGH);
  digitalWrite(LED_VERTE_PIN, LOW);
  digitalWrite(LED_ROUGE_PIN, LOW);
  digitalWrite(LED_BLEUE_PIN, LOW);
  digitalWrite(RELAIS_PIN, LOW);
}

void updateFSM() {
  unsigned long maintenant = millis();

  switch (etatActuel) {
    case INITIALISATION:
      if (maintenant - entreeEtatMillis >= DUREE_INITIALISATION_MS) {
        changerEtat(ATTENTE_DEMARRAGE);
      }
      break;

    case ATTENTE_DEMARRAGE:
      if (maintenant - entreeEtatMillis >= DUREE_ATTENTE_DEMARRAGE_MS) {
        changerEtat(MARCHE_CONVOYEUR);
      }
      break;

    case MARCHE_CONVOYEUR:
      if (maintenant - entreeEtatMillis >= DUREE_MARCHE_MS) {
        changerEtat(PAUSE_CONVOYEUR);
      }
      break;

    case PAUSE_CONVOYEUR:
      if (maintenant - entreeEtatMillis >= DUREE_PAUSE_MS) {
        if (posteActuel == 4) {
          changerEtat(ETIQUETAGE);
        } else {
          changerEtat(MARCHE_CONVOYEUR);
        }
      }
      break;

    case ETIQUETAGE:
      if (maintenant - entreeEtatMillis >= DUREE_ETIQUETAGE_MS) {
        qteActuelle++;
        posteActuel = 1;
        etiquetageActif = false;

        if (qteActuelle >= qteCible) {
          changerEtat(CYCLE_TERMINE);
        } else {
          changerEtat(MARCHE_CONVOYEUR);
        }
      }
      break;

    case CYCLE_TERMINE:
      stopMotor();
      break;

    case DEFAUT:
      stopMotor();
      break;
  }
}

void startMotor() {
  moteurActif = true;
  digitalWrite(DIR_PIN, HIGH);
  digitalWrite(RELAIS_PIN, HIGH);
}

void stopMotor() {
  moteurActif = false;
  stepNiveauHaut = false;
  digitalWrite(STEP_PIN, LOW);
  digitalWrite(RELAIS_PIN, LOW);
}

void stepMotor() {
  if (!moteurActif) {
    return;
  }

  unsigned long maintenant = millis();
  if (maintenant - dernierStepMillis >= INTERVALLE_STEP_MS) {
    dernierStepMillis = maintenant;
    stepNiveauHaut = !stepNiveauHaut;
    digitalWrite(STEP_PIN, stepNiveauHaut ? HIGH : LOW);
  }
}

void setLeds() {
  if (etatActuel == DEFAUT) {
    unsigned long maintenant = millis();
    if (maintenant - dernierClignotementMillis >= INTERVALLE_CLIGNOTEMENT_DEFAUT_MS) {
      dernierClignotementMillis = maintenant;
      ledRougeDefaut = !ledRougeDefaut;
    }

    digitalWrite(LED_VERTE_PIN, LOW);
    digitalWrite(LED_ROUGE_PIN, ledRougeDefaut ? HIGH : LOW);
    digitalWrite(LED_BLEUE_PIN, LOW);
    return;
  }

  digitalWrite(LED_VERTE_PIN, etatActuel == MARCHE_CONVOYEUR ? HIGH : LOW);
  digitalWrite(LED_BLEUE_PIN, etatActuel == ETIQUETAGE ? HIGH : LOW);

  bool rougeActive = etatActuel == INITIALISATION ||
                     etatActuel == ATTENTE_DEMARRAGE ||
                     etatActuel == PAUSE_CONVOYEUR ||
                     etatActuel == CYCLE_TERMINE;
  digitalWrite(LED_ROUGE_PIN, rougeActive ? HIGH : LOW);
}

String lignePoste() {
  return "Poste: P" + String(posteActuel);
}

String ligneEtiquetage() {
  return String("Etiquetage: ") + (etiquetageActif ? "OUI" : "NON");
}

String ligneQte() {
  return "QTE: " + String(qteActuelle) + " / " + String(qteCible);
}

String buildSnapshot() {
  return String(etatToString(etatActuel)) + "|" +
         String(posteActuel) + "|" +
         String(etiquetageActif ? 1 : 0) + "|" +
         String(qteActuelle) + "|" +
         String(qteCible);
}

void printLcdLine(byte row, String text) {
  if (text.length() > 20) {
    text = text.substring(0, 20);
  }

  while (text.length() < 20) {
    text += ' ';
  }

  lcd.setCursor(0, row);
  lcd.print(text);
}

void updateLCD() {
  unsigned long maintenant = millis();
  String snapshot = buildSnapshot();

  bool doitMettreAJour = affichageForce ||
                         snapshot != dernierSnapshotLcd ||
                         maintenant - dernierLcdMillis >= INTERVALLE_LCD_MS;

  if (!doitMettreAJour) {
    return;
  }

  dernierLcdMillis = maintenant;
  dernierSnapshotLcd = snapshot;
  affichageForce = false;

  printLcdLine(0, "Convoyeur ESP32");
  printLcdLine(1, lignePoste());
  printLcdLine(2, ligneEtiquetage());
  printLcdLine(3, ligneQte());
}

void updateSerial() {
  unsigned long maintenant = millis();
  String snapshot = buildSnapshot();

  bool doitMettreAJour = serialForce ||
                         snapshot != dernierSnapshotSerial ||
                         maintenant - dernierSerialMillis >= INTERVALLE_SERIAL_MS;

  if (!doitMettreAJour) {
    return;
  }

  dernierSerialMillis = maintenant;
  dernierSnapshotSerial = snapshot;
  serialForce = false;

  Serial.println(F("----- Convoyeur ESP32 -----"));
  Serial.print(F("Etat: "));
  Serial.println(etatToString(etatActuel));
  Serial.println(lignePoste());
  Serial.println(ligneEtiquetage());
  Serial.println(ligneQte());
  Serial.println();
}
