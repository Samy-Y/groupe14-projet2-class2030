#define CLK_PIN   2
#define CW_PIN    3
#define EN_PIN    4
#define LIMIT_PIN 5

#define PAS_MOTEUR 1.8  // Pas du moteur en degrés

int vitesse = 800;  // valeur par défaut
float positionActuelle = 0.0;  // Position actuelle en degrés
bool moteurActif = true;
bool finDeCourseDetectee = false;  // Flag pour détecter la fin de course

void faireUnPas() {
  digitalWrite(CLK_PIN, HIGH);
  delayMicroseconds(vitesse);
  digitalWrite(CLK_PIN, LOW);
  delayMicroseconds(vitesse);
}

void arreterMoteur() {
  digitalWrite(EN_PIN, LOW);
  moteurActif = false;
}

void demarrerMoteur() {
  digitalWrite(EN_PIN, HIGH);
  moteurActif = true;
}

// Tourner d'un nombre de pas spécifié (positif = CW, négatif = CCW)
void tournerNbPas(int nbPas) {
  // Déterminer la direction
  bool sensHoraire = (nbPas >= 0);
  int nbPasAbs = abs(nbPas);
  
  // Configurer la direction
  if (sensHoraire) {
    digitalWrite(CW_PIN, HIGH);   // Sens horaire
  } else {
    digitalWrite(CW_PIN, LOW);    // Sens anti-horaire
  }
  
  // Effectuer la rotation
  for (int i = 0; i < nbPasAbs; i++) {
    if (digitalRead(LIMIT_PIN) == LOW) {
      arreterMoteur();
      positionActuelle = 0.0;  // Reset position à fin de course
      finDeCourseDetectee = true;
      Serial.println(">>> FIN DE COURSE detectee - Position reset a 0° <<<");
      return;
    }
    faireUnPas();
  }
}

// Convertir la vitesse de °/s vers µs/pas
int convertirDegreesParSecondeEnMicrosec(float vitesseDegreesParSec) {
  // µs/pas = 900 000 / °/s
  int vitesseEnMicrosec = round(900000.0 / vitesseDegreesParSec);
  return vitesseEnMicrosec;
}

// Convertir la vitesse de µs/pas vers °/s
float convertirMicrosecEnDegreesParSeconde(int vitesseEnMicrosec) {
  // °/s = 900 000 / µs/pas
  float degreesParSeconde = 900000.0 / vitesseEnMicrosec;
  return degreesParSeconde;
}

// Parser et exécuter la commande au format "a:180;v:900"
void traiterCommande(String commande) {
  // Extraire l'angle
  int indexA = commande.indexOf("a:");
  int indexV = commande.indexOf("v:");
  int indexSemicolon = commande.indexOf(";");
  
  if (indexA == -1 || indexV == -1) {
    Serial.println("Format invalide ! Utilisez : a:180;v:900");
    return;
  }
  
  // Extraire les valeurs
  String angleStr = commande.substring(indexA + 2, indexSemicolon);
  String vitesseStr = commande.substring(indexV + 2);
  
  float positionCible = angleStr.toFloat();
  float vitesseDegreesParSec = vitesseStr.toFloat();
  
  if (positionCible < 0 || vitesseDegreesParSec <= 0) {
    Serial.println("Valeurs invalides !");
    return;
  }
  
  // Convertir la vitesse de °/s vers µs/pas
  vitesse = convertirDegreesParSecondeEnMicrosec(vitesseDegreesParSec);
  
  // Calculer le déplacement nécessaire
  float deplacement = positionCible - positionActuelle;
  int nbPas = round(deplacement / PAS_MOTEUR);
  
  Serial.print("Position actuelle : ");
  Serial.print(positionActuelle);
  Serial.print("° -> Cible : ");
  Serial.print(positionCible);
  Serial.print("° (Deplacement : ");
  Serial.print(deplacement);
  Serial.println("°)");
  
  Serial.print("Vitesse : ");
  Serial.print(vitesseDegreesParSec);
  Serial.print("°/s (");
  Serial.print(abs(nbPas));
  Serial.print(" pas, ");
  Serial.print(vitesse);
  Serial.print(" us/pas) - Sens : ");
  Serial.println(nbPas >= 0 ? "Horaire" : "Anti-horaire");
  
  finDeCourseDetectee = false;
  demarrerMoteur();
  tournerNbPas(nbPas);
  
  // Mettre à jour la position si pas de fin de course
  if (!finDeCourseDetectee) {
    float angleReel = nbPas * PAS_MOTEUR;
    positionActuelle += angleReel;
    
    Serial.print(">>> Mouvement termine - Position actuelle : ");
    Serial.print(positionActuelle);
    Serial.println("°");
  } else {
    Serial.println("Mouvement interrompu par fin de course.");
  }
}

void setup() {
  pinMode(CLK_PIN, OUTPUT);
  pinMode(CW_PIN, OUTPUT);
  pinMode(EN_PIN, OUTPUT);
  pinMode(LIMIT_PIN, INPUT_PULLUP);

  digitalWrite(EN_PIN, HIGH);
  digitalWrite(CW_PIN, HIGH);  // Direction par défaut (sera modifiée selon le déplacement)

  Serial.begin(9600);
  Serial.println("=== Moteur pret ===");
  Serial.println("Format : a:XXX;v:YYY");
  Serial.println("Exemple : a:180;v:1000 (aller a 180° a 1000 °/s)");
  Serial.println("Pas du moteur : 1.8°");
  Serial.println("Position init : 0° (reset via fin de course)");
}

void loop() {
  // Lire commande Serial
  if (Serial.available() > 0) {
    String commande = Serial.readStringUntil('\n');
    commande.trim();
    traiterCommande(commande);
  }
  
  // Vérifier fin de course quand moteur n'est pas en mouvement
  if (moteurActif && digitalRead(LIMIT_PIN) == LOW) {
    delay(10);  // Débounce
    if (digitalRead(LIMIT_PIN) == LOW) {
      arreterMoteur();
      positionActuelle = 0.0;
      Serial.println(">>> FIN DE COURSE detectee - Position reset a 0° <<<");
    }
  }
}
