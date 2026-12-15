#include "../include/fonctions.h"
#include <Adafruit_Sensor.h>
#include <Adafruit_ICM20948.h>
#include <WiFi.h>
#include <ESP32Servo.h>
#include <esp_now.h>

// pins du driver
#define MOTOR_D_IN1 10
#define MOTOR_D_IN2 11
#define MOTOR_G_IN1 12
#define MOTOR_G_IN2 13

// pin capteur ultrason
#define TRIG_PIN 3
#define ECHO_PIN 18

#define PIN_COURANT 1

float plot_gy1 = 0;
float plot_gy2 = 0;
float plot_gy3 = 0;
float plot_gy4 = 0;
float plot_gy5 = 0;
float plot_gy6 = 0;
float plot_gy7 = 0;
unsigned int plot_nb_mesures = 0;

// Adresse MAC du récepteur (à remplacer)
uint8_t receiverMac[] = {0x00, 0x70, 0x07, 0x2D, 0x24, 0x9C};

typedef struct struct_message {
  String msg;
  
} struct_message;

struct_message donneesRecues;

// Callback appelé après l'envoi
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("Statut envoi: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Succès" : "Échec");
}

void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {
  memcpy(&donneesRecues, incomingData, sizeof(donneesRecues));
  Serial.print("Valeur reçue: ");
  Serial.println(donneesRecues.msg);
  
}

void setupESPNow() {
  
   if (esp_now_init() != ESP_OK) {
    Serial.println("Erreur init ESP-NOW");
    return;
  }


  esp_now_register_send_cb(OnDataSent);

  // Ajout du peer
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receiverMac, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Erreur ajout peer");
    return;
  }
  else {
    Serial.println("Peer ajouté avec succès");
  }

  esp_now_register_recv_cb(OnDataRecv);

}

void envoyerDonnees(String msg) {
  struct_message message;
  message.msg = msg;
  esp_err_t result = esp_now_send(receiverMac, (uint8_t *)&message, sizeof(message));

  if (result == ESP_OK) {
    Serial.println("Données envoyées avec succès");
  } else {
    Serial.println("Erreur envoi données");
  }
}

float capteur_us(){
  
  // Mesure de distance avec le capteur ultrason
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH);
  float distance = duration * 0.034 / 2; // Convertir la durée en distance (cm)

  return distance;
}
 
void moteur(int pwm1 , int pwm2){
  if (pwm1 >= 0) {
      analogWrite(MOTOR_G_IN1 , 0);
      analogWrite(MOTOR_G_IN2 , pwm1);
  }
  else{
      analogWrite(MOTOR_G_IN1 , -pwm1);
      analogWrite(MOTOR_G_IN2 , 0);
  }
  if (pwm2 >= 0) {
      analogWrite(MOTOR_D_IN1 , 0);
      analogWrite(MOTOR_D_IN2 , pwm2);
  }
  else{
      analogWrite(MOTOR_D_IN1 , -pwm2);
      analogWrite(MOTOR_D_IN2 , 0);
  }
}

// monter les marches et arrêter le robot au bon endroit
void monte(WiFiClient &client,int taille_esc, int vitesse, sensors_event_t &accel, sensors_event_t &gyro,sensors_event_t &temp,sensors_event_t &mag,
  int delai_monter, int delai_descente, int vitesse_monter, int vitesse_descente){
  /*
  int delai_monter = 7500;
  int delai_descente = 7000;
  int vitesse_monter = 130;
  int vitesse_descente = 50;
  */ 

  float gyro_y;
  float gy;
  float gya4;
  float gya3;
  float gya2;
  float gya1;

  float gyro_y_av;
  int zone;
  int i;
  icm.getEvent(&accel, &gyro, &temp, &mag);
  i=0;
  zone = 0;
  delay(50);
  
  gy = gyro.gyro.y ;
  gya4 = -0.2;
  gya3 = -0.2;
  gya2 = -0.2;
  gya1 = -0.2;
  moteur(vitesse , vitesse);
  int nb_marche = 0;
  /*
  // fait les premières marches sans utiliser l imu
  delay(2000);
  moteur(0,0),
  nb_marche = nb_marche+1;
  delay(1000);

  // nouveau ---------------
  if (arret(client)) {
    moteur(0,0);
    return;
  }
  //envoie_donnees(client, 0, 0);
  // ----------------------
  
  moteur(vitesse , vitesse);
  delay(2000);
  moteur(0,0),
  nb_marche = nb_marche+1;
  delay(1000);

  // nouveau ----------------
  if (arret(client)) {
    moteur(0,0);
    return;
  }
  //envoie_donnees(client, 0, 0);
  // ----------------------
  */

  

  while (nb_marche < taille_esc-1){
    
    int delay_freq = 50; 

    moteur(vitesse , vitesse);

    icm.getEvent(&accel, &gyro, &temp, &mag);
    gy = - gyro.gyro.y ; // - parce que les valeurs se sont inversées : raison inconnue
    // si on se trouve dans la zone 1
    if (gya2>0 && (gy-gya2)<0.1 &&  gya2<=gya1 && gya2<=gy && gya2<=gya1 && gya1<=gy){
      zone = 1;
    }
    Serial.print("gyro");Serial.print(gy);Serial.print("stop");Serial.println(zone);
    Serial.print("1  ");Serial.print(gya1);
    Serial.print("1  ");Serial.print(gya2);
    gya4 = gya3;
    gya3 = gya2;
    gya2 = gya1;
    gya1 = gy;

    // si on était dans la zone 1 et que l'on retombe dans la zone 0
    if (zone==1 && gy <0) {
      Serial.print("stop");Serial.println(gy);
      zone = 0;
      moteur(0 ,0);
      delay(200);
      
      moteur(vitesse ,vitesse);
      nb_marche = nb_marche+1;
      //envoie_donnees(client, 0, 0);

      // avance jusqu'à être au niveau de la marche pour déployer le drone
      delay(2700);
      moteur(30 ,30);
      if (plateforme(client, servo_platforme,vitesse_descente,delai_descente)) return;

      for (int i = 0; i < 5000/50; i++){
        if (arret(client)) {
          moteur(0,0);
          return;
        }
        delay(50);
      }
      
/*
      while (donneesRecues.msg != "DRN_RG") {
        // attendre ordre drone
        
        delay(3000);
      }
*/
      if (plateforme(client, servo_platforme,vitesse_monter,delai_monter)) return;

      // reinitialiser l'historique du gyro (valeurs d'avant la pause)
      gya4 = -0.2;
      gya3 = -0.2;
      gya2 = -0.2;
      gya1 = -0.2;
    }

    if (arret(client)) {
      moteur(40,40);
      return;
    }

    // a tester // client.print("ICM");client.print(";");client.print(gy);client.print(";"); - - - - - - - -

    delay(delay_freq); //nouveau
  }

  /*
  delay(4000);
  tourne(client, 2, 'G', accel, gyro, temp, mag);
  */
  moteur(40,40);
  envoyerDonnees("ARRET");
}

// fait bouger la plateforme ; renvoie 1 si un stop a été reçu, 0 sinon
int plateforme(WiFiClient &client, Servo &servo_platforme, int vitesse, int temps){
  for (int i = 0; i < temps/20; i++){
    if (arret(client)) {
      servo_platforme.write(90);   // arrête le servo
      moteur(0,0);
      return 1;                    // signale le stop
    }
    envoyer_icm(client);
    servo_platforme.write(vitesse);
    delay(20);
  }
  servo_platforme.write(90);
  // Envoie des infos au drone
  if (vitesse > 90) {
    envoyerDonnees("PTF_DC");
  }
  if (vitesse < 90) {
    envoyerDonnees("PTF_MT");
  }
  return 0;
}


// fonction pour arreter les fonctions
int arret(WiFiClient &client){
  if (client.available()) {
    String msg = client.readStringUntil('\n');
    msg.trim();
    if (msg == "moteur;0;0") {
      return 1;
    }
  }
  return 0;
}


// direction : 'G' = tourne a gauche (roue droite tourne), 'D' = tourne a droite (roue gauche tourne)
void tourne(WiFiClient &client, int nb_tours, char direction, sensors_event_t &accel, sensors_event_t &gyro,sensors_event_t &temp,sensors_event_t &mag){
  Serial.print("tourne ");Serial.println(direction);
  int nb = 0;
  int x_up = 0;
  int x_up_p = 0;
  float gx;

  // vitesses des roues (gauche, droite) selon la direction
  int pwm_g = (direction == 'D') ? 118 : 0;
  int pwm_d = (direction == 'D') ? 0 : 118;
  // quand c'est l'autre roue qui tourne, le robot penche de l'autre cote : on inverse le signe du gyro
  float signe = (direction == 'D') ? -1.0 : 1.0;

  moteur(pwm_g, pwm_d);

  while(nb<nb_tours){
    icm.getEvent(&accel, &gyro, &temp, &mag);
    gx = signe * gyro.gyro.x ;

    if ((gx) > 0.7){
      x_up = 1;
    }
    if ((gx) < 0.7){
      x_up = 0;
    }

    // nouveau ---------------
    if (arret(client)) {
      moteur(0,0);
      return;
    }

    Serial.print("x up ");Serial.println(x_up);
    Serial.print("gx");Serial.println(gx);
    //Serial.print("y up ");Serial.println(y_up);

    if (((x_up == 0) && (x_up_p == 1))) {
      Serial.println("nb_tour + 1 _______");
      nb = nb+1;
      moteur(0,0);
      delay(500);
      moteur(pwm_g, pwm_d);
      
    }

    x_up_p = x_up;
    delay(100);
  }
  moteur(0,0);
}

// Avance contolee, but : ralentir avant que la pale de la roue touche, pour éviter les chocs.
void avance_controlee(WiFiClient &client, int vitesse_1, int vitesse_2, int vitesse_1D, int vitesse_2D, int temps_1, sensors_event_t &accel, sensors_event_t &gyro,sensors_event_t &temp,sensors_event_t &mag)
{
  float gyro_x;
  float gyro_y;
  int x_up = 0;
  int x_up_p = 0;


  envoyer_icm(client);   // lit l'IMU et envoie ICM;gyro;courant; au PC

  if (arret(client)) {
    moteur(0,0);
    return;
  }

  moteur(vitesse_1,vitesse_1D);

  // phase 1 : avance a vitesse_1 pendant temps_1 (en continuant d'envoyer les donnees)
  for (int i = 0; i < temps_1/50; i++) {
    envoyer_icm(client);
    if (arret(client)) {
      moteur(0,0);
      return;
    }
    delay(50);
  }

  // phase 2 : attendre que le robot commence a pencher vers l'avant (gyro_y < -0.1)
  while (1) {
    envoyer_icm(client);       // lit l'IMU et envoie les donnees au PC
    gyro_y = gyro.gyro.y ;
    if (gyro_y < -0.08) {       // seuil a ajuster si besoin
      Serial.print("ralentissement, gyro_y = ");Serial.println(gyro_y);
      break;
    }
    if (arret(client)) {
      moteur(0,0);
      return;
    }
    delay(20);
  }

  // phase 3 : on ralentit pour eviter le choc
  {
    moteur(vitesse_2,vitesse_2D);

    // tant qu'il n'y a pas eu le choc
    while (1){

      envoyer_icm(client);       // lit l'IMU et envoie les donnees au PC
      gyro_y = gyro.gyro.y ;     // mise a jour de gyro_y a chaque tour

      if (gyro_y > 0.42){
        x_up = 1;
      }
      if (gyro_y < 0.38){
        x_up = 0;
      }

      if ((x_up == 0) && (x_up_p == 1)) {
        Serial.println("nb_tour + 1 _______");
        delay(20);
        break;
      }

      if (arret(client)) {
        moteur(0,0);
        servo_platforme.write(90);
        return;
      }

      x_up_p = x_up;

      delay(50);
    }

    // on attend pour que le robot se remette en place
    delay(2000);
    moteur(0,0);

    if (arret(client)) {
      moteur(0,0);
      servo_platforme.write(90);
      return;
    }
        
      
  }
}

void info_etat(WiFiClient &client, sensors_event_t &accel, sensors_event_t &gyro,sensors_event_t &temp,sensors_event_t &mag){
  icm.getEvent(&accel, &gyro, &temp, &mag);
  float accel_x = accel.acceleration.x ;
  float accel_y = accel.acceleration.y ;
  float accel_z = accel.acceleration.z ;
  float mag_x = mag.magnetic.x ;
  float mag_y = mag.magnetic.y ;
  float mag_z = mag.magnetic.z ;
  float gyro_x = gyro.gyro.x ;
  float gyro_y = gyro.gyro.y ;
  float gyro_z = gyro.gyro.z ;
  //float courant = analogRead(16);
  client.print(accel_x);client.print(";");
  client.print(accel_y);client.print(";");
  client.print(accel_z);client.print(";");
  client.print(mag_x);client.print(";");
  client.print(mag_y);client.print(";");
  client.print(mag_z);client.print(";");
  client.print(gyro_x);client.print(";");
  client.print(gyro_y);client.print(";");
  client.print(gyro_z);client.println(";");

  Serial.print(accel_x);Serial.print(";");
  Serial.print(accel_y);Serial.print(";");
  Serial.print(accel_z);Serial.print(";");
  Serial.print(mag_x);Serial.print(";");
  Serial.print(mag_y);Serial.print(";");
  Serial.print(mag_z);Serial.print(";");
  Serial.print(gyro_x);Serial.print(";");
  Serial.print(gyro_y);Serial.print(";");
  Serial.print(gyro_z);Serial.println(";");


}

// Affiche les données de l'imu sur le moniteur série
void afficher_icm(WiFiClient &client, sensors_event_t &accel, sensors_event_t &gyro,sensors_event_t &temp,sensors_event_t &mag){
  
  while (1) {
    icm.getEvent(&accel, &gyro, &temp, &mag);
    float accel_x = accel.acceleration.x ;
    float accel_y = accel.acceleration.y ;
    float accel_z = accel.acceleration.z ;
    float mag_x = mag.magnetic.x ;
    float mag_y = mag.magnetic.y ;
    float mag_z = mag.magnetic.z ;
    float gyro_x = gyro.gyro.x ;
    float gyro_y = gyro.gyro.y ;
    float gyro_z = gyro.gyro.z ;
    int courant = lire_courant();

    Serial.print(accel_x);Serial.print(";");
    Serial.print(accel_y);Serial.print(";");
    Serial.print(accel_z);Serial.print(";");
    Serial.print(mag_x);Serial.print(";");
    Serial.print(mag_y);Serial.print(";");
    Serial.print(mag_z);Serial.print(";");
    Serial.print(gyro_x);Serial.print(";");
    Serial.print(gyro_y);Serial.print(";");
    Serial.print(gyro_z);Serial.println(";");
    Serial.print(courant);Serial.println(";");

    // A tester
    
    client.print(gyro_y);client.print(";");
    client.print(accel_x);client.print(";");
    client.print(mag_x);client.println(";");
    
    delay(50);

    if (arret(client)) { moteur(0,0); return;}
   

  }
}

void go(WiFiClient &client, sensors_event_t &accel, sensors_event_t &gyro,sensors_event_t &temp,sensors_event_t &mag, int nb_marche, String dir, int vitesse_monter, int plat_descente, int temps_descente, int plat_monter, int temps_monter, int vitesse1, int vitesse2, int vitesse1D, int vitesse2D, int temps){
  Serial.println("GO");
  Serial.print(nb_marche);Serial.print(";");
  Serial.print(dir);Serial.print(";");
  Serial.print(vitesse_monter);Serial.print(";");
  Serial.print(plat_descente);Serial.print(";");
  Serial.print(temps_descente);Serial.print(";");
  Serial.print(plat_monter);Serial.print(";");
  Serial.print(temps_monter);Serial.print(";");
  Serial.print(vitesse1);Serial.print(";");
  Serial.print(vitesse2);Serial.print(";");
  Serial.print(vitesse1D);Serial.print(";");
  Serial.print(vitesse2D);Serial.print(";");
  Serial.print(temps);Serial.println(";");

  client.print("ICM;");
  client.print(gyro.gyro.y);
  client.print(";");
  client.print(222);
  client.println(";");
  delay(1500);

  monte(client, nb_marche, vitesse_monter, accel, gyro, temp, mag, temps_monter, temps_descente, plat_monter, plat_descente);

}

void envoie_donnees(WiFiClient &client,  int etat, int marche, sensors_event_t &accel, sensors_event_t &gyro,sensors_event_t &temp,sensors_event_t &mag){
  
  icm.getEvent(&accel, &gyro, &temp, &mag);
  float gyro_y = gyro.gyro.y ;
  client.print(gyro_y);client.print(";");
  client.print(etat);client.print(";");
  client.print(marche);client.println(";");
}

void monte_plateforme(){

  
}

// compter les nombre de tours de roue quand avance 
void nb_avance (int &nb_tr_gauche, int &nb_tr_droite, int &nb_tr_avance, int &etat, WiFiClient client, sensors_event_t &accel, sensors_event_t &gyro,sensors_event_t &temp,sensors_event_t &mag){

  int x_up;
  int y_up;
  int x_up_p; 
  int y_upD;
  int y_up_pD;
  int y_upG;
  int y_up_pG;
  int y_up_p;
  float accel_x;
  float accel_y;
  float accel_z;
  float gyro_x;
  float gyro_y;
  float gyro_z;
  Serial.println("Avance");
  
  x_up_p = 0 ;
  y_up_p = 0 ;
  while (etat == 0) {
    icm.getEvent(&accel, &gyro, &temp, &mag);
    accel_x = accel.acceleration.x ;
    accel_y = accel.acceleration.y ;
    accel_z = accel.acceleration.z ;

    gyro_x = gyro.gyro.x ;
    gyro_y = gyro.gyro.y ;
    gyro_z = gyro.gyro.z ;

    /*
    //Serial.println(accel_z);
    if (accel_x < -4.5){
      x_up = 1;
    }
    if (accel_x > -4.5){
      x_up = 0;
    }

    // GAUCHE
    if (accel_y > 1.5){
      y_upG = 1;
    }
    if (accel_y < 1.2){
      y_upG = 0;
    }

    // DROITE
    if (accel_y < -1.5){
      y_upD = 1;
    }
    if (accel_y > -1.2){
      y_upD = 0;
    }
    */

    Serial.print("gyro_x ");Serial.println(gyro_x);
    Serial.print("gyro_y ");Serial.println(gyro_y);

    if ((gyro_x) > 0.5){
      x_up = 1;
    }
    if ((gyro_x) < 0.5){
      x_up = 0;
    }

    if ((gyro_y) > 0.7){
      y_up = 1;
    }
    if ((gyro_y) < 0.7){
      y_up = 0;
    }

    //Serial.print("x up ");Serial.println(x_up);
    //Serial.print("y up ");Serial.println(y_up);

    if (((x_up == 0) && (x_up_p == 1)) || ((y_up == 0) && (y_up_p == 1))) {
      nb_tr_avance = nb_tr_avance + 1 ;
      Serial.println("nb_tour + 1 _______");
      delay(20);
    }

/*
    if ((y_up_pG == 1) && (y_upG == 0)) {
      nb_tr_gauche = nb_tr_gauche + 1 ;
      Serial.println("GA ------------");
    }

    if ((y_up_pD == 1) && (y_upD == 0)) {
      nb_tr_droite = nb_tr_droite + 1 ;
      Serial.println("DR -------------");
    }
*/

    x_up_p = x_up;
    y_up_p = y_up;
    y_up_pG = y_upG;
    y_up_pD = y_upD;

    //Serial.println(accel_y);
    Serial.print(nb_tr_avance);
    Serial.print(nb_tr_gauche);
    Serial.print(nb_tr_droite);
    Serial.println();
    delay(50);


    // stop si on appuie sur un bouton
    client = server.available();
    if (client) {
      // si la fonction appelée est la demande de recup de valeurs
      String msg = client.readStringUntil('\n');
      msg.trim();
      if (msg == "nb_tours") {
        Serial.print("demande");
        client.print(nb_tr_avance);client.print(";");
        client.print(nb_tr_gauche);client.print(";");
        client.print(nb_tr_droite);client.println(";");
      }
      else if (msg.startsWith("m1")) {
        moteur(0 , 0);
      }
      else  { // sinon stopper la boucle
        Serial.println("stop");
        etat = -1;


        break;
      }  
    }
    //delay(50);
  }

}

void envoyer_icm(WiFiClient &client) {
  icm.getEvent(&accel, &gyro, &temp, &mag);
  // float distance = capteur_us();

  plot_gy7 = plot_gy6;
  plot_gy6 = plot_gy5;
  plot_gy5 = plot_gy4;
  plot_gy4 = plot_gy3;
  plot_gy3 = plot_gy2;
  plot_gy2 = plot_gy1;
  plot_gy1 = gyro.gyro.y;
  if (plot_nb_mesures < 7) {
    plot_nb_mesures++;
  }

  float moyenne = (plot_gy1 + plot_gy2 + plot_gy3 + plot_gy4 +
                   plot_gy5 + plot_gy6 + plot_gy7) /7 ;
 
  float courant = moyenne_courant(lire_courant());
  Serial.println(courant);
  client.print("ICM;");
  client.print(gyro.gyro.y);   // graphique 1 : gyro sur y
  client.print(";");
  client.print(courant);       // graphique 2 : courant (moyenne glissante)
  client.println(";");
}

// moyenne glissante du courant sur les NB_MESURES_COURANT dernieres valeurs
#define NB_MESURES_COURANT 3
float moyenne_courant(int nouvelle_valeur) {
  static int  valeurs[NB_MESURES_COURANT] = {0};
  static int  index = 0;        // case ou ecrire la prochaine valeur
  static int  nb_valeurs = 0;   // nombre de cases remplies (au demarrage < NB_MESURES_COURANT)
  static long somme = 0;

  somme -= valeurs[index];      // retire la valeur la plus ancienne
  valeurs[index] = nouvelle_valeur;
  somme += nouvelle_valeur;
  index = (index + 1) % NB_MESURES_COURANT;
  if (nb_valeurs < NB_MESURES_COURANT) {
    nb_valeurs++;
  }

  return (float)somme / nb_valeurs;
}

// valeur brute de l'ADC (0 a 4095), sans conversion
int lire_courant (){
  return analogRead(PIN_COURANT);
}
