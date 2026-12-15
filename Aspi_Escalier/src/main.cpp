#include <MadgwickAHRS.h>
#include <Adafruit_ICM20X.h>
#include <Adafruit_ICM20948.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <WiFi.h>
#include <ESP32Servo.h>
#include "../include/fonctions.h"
#include <esp_now.h>


Madgwick filter; 
Servo servo_platforme;


const char* ssid = "ESP32_ROBOT";
const char* password = "12345678";

WiFiServer server(1234);   // serveur TCP
// WiFiServer server_icm(1234);

#define SCL 6
#define SDA 5

// pin capteur ultrason
// #define TRIG_PIN 8
// #define ECHO_PIN 18


// test pour pour savoir 

Adafruit_ICM20948 icm;
sensors_event_t accel;
sensors_event_t gyro;
sensors_event_t temp;
sensors_event_t mag;
uint16_t measurement_delay_us = 65535; // Delay between measurements for testing
//int nb_tr_droite;

float accel_x;
float accel_y;
float accel_z;
float mag_x;
float mag_y;
float mag_z;
float gyro_x;
float gyro_y;
float gyro_z;
int y_up;
int y_up_p;
int nb_tr_avance = 0;
int nb_tr_gauche = 0;
int nb_tr_droite = 0;
int nb_marche = 0;



// l'interface py envoit des valeurs à l'esp32 via WIFI
// en fonction du premier mot reçu, l'esp effectue une action ou donne des infos au gui
WiFiClient client;
unsigned long dernier_envoi = 0;

// pins du driver
#define MOTOR_D_IN1 10
#define MOTOR_D_IN2 11
#define MOTOR_G_IN1 12
#define MOTOR_G_IN2 13

#define PIN_COURANT 1


void setup() {
  Serial.begin(115200);
  Serial.println("demarrage du robot");
  delay(1000);
 
  Serial.println("robot test");

  // pins du driver
  pinMode(MOTOR_D_IN1, OUTPUT);
  pinMode(MOTOR_D_IN2, OUTPUT);
  pinMode(MOTOR_G_IN1, OUTPUT);
  pinMode(MOTOR_G_IN2, OUTPUT);

  // pin courant
  pinMode(PIN_COURANT, INPUT);

  servo_platforme.attach(37);  // Attache le servo à la broche 0
  servo_platforme.write(90); // Positionne le servo à 90 degrés (position neutre)

  Wire.begin(SDA, SCL);  // Definition pin d'information

  filter.begin(20);

  // Try to initialize!
  if (!icm.begin_I2C()) {
    // if (!icm.begin_SPI(ICM_CS)) {
    // if (!icm.begin_SPI(ICM_CS, ICM_SCK, ICM_MISO, ICM_MOSI)) {

    Serial.println("Failed to find ICM20948 chip");
    while (1) {
      delay(10);
    }
  }





    // Connexion WiFi (mode point d'accès)
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ssid, password);
  WiFi.setSleep(false);

  Serial.println("\nPoint d'acces WiFi lance !");
  Serial.print("Adresse IP : ");
  Serial.println(WiFi.softAPIP());

  server.begin();
  //server_icm.begin();
  Serial.println("Serveur TCP lance");

  setupESPNow();

  Serial.println("ICM20948 Found!");
  // icm.setAccelRange(ICM20948_ACCEL_RANGE_16_G);
  Serial.print("Accelerometer range set to: ");
  switch (icm.getAccelRange()) {
  case ICM20948_ACCEL_RANGE_2_G:
    Serial.println("+-2G");
    break;
  case ICM20948_ACCEL_RANGE_4_G:
    Serial.println("+-4G");
    break;
  case ICM20948_ACCEL_RANGE_8_G:
    Serial.println("+-8G");
    break;
  case ICM20948_ACCEL_RANGE_16_G:
    Serial.println("+-16G");
    break;
  }
  Serial.println("OK");

  // icm.setGyroRange(ICM20948_GYRO_RANGE_2000_DPS);
  Serial.print("Gyro range set to: ");
  switch (icm.getGyroRange()) {
  case ICM20948_GYRO_RANGE_250_DPS:
    Serial.println("250 degrees/s");
    break;
  case ICM20948_GYRO_RANGE_500_DPS:
    Serial.println("500 degrees/s");
    break;
  case ICM20948_GYRO_RANGE_1000_DPS:
    Serial.println("1000 degrees/s");
    break;
  case ICM20948_GYRO_RANGE_2000_DPS:
    Serial.println("2000 degrees/s");
    break;
  }

  //  icm.setAccelRateDivisor(4095);
  uint16_t accel_divisor = icm.getAccelRateDivisor();
  float accel_rate = 1125 / (1.0 + accel_divisor);

  Serial.print("Accelerometer data rate divisor set to: ");
  Serial.println(accel_divisor);
  Serial.print("Accelerometer data rate (Hz) is approximately: ");
  Serial.println(accel_rate);

  //  icm.setGyroRateDivisor(255);
  uint8_t gyro_divisor = icm.getGyroRateDivisor();
  float gyro_rate = 1100 / (1.0 + gyro_divisor);

  Serial.print("Gyro data rate divisor set to: ");
  Serial.println(gyro_divisor);
  Serial.print("Gyro data rate (Hz) is approximately: ");
  Serial.println(gyro_rate);

  // icm.setMagDataRate(AK09916_MAG_DATARATE_10_HZ);
  Serial.print("Magnetometer data rate set to: ");
  switch (icm.getMagDataRate()) {
  case AK09916_MAG_DATARATE_SHUTDOWN:
    Serial.println("Shutdown");
    break;
  case AK09916_MAG_DATARATE_SINGLE:
    Serial.println("Single/One shot");
    break;
  case AK09916_MAG_DATARATE_10_HZ:
    Serial.println("10 Hz");
    break;
  case AK09916_MAG_DATARATE_20_HZ:
    Serial.println("20 Hz");
    break;
  case AK09916_MAG_DATARATE_50_HZ:
    Serial.println("50 Hz");
    break;
  case AK09916_MAG_DATARATE_100_HZ:
    Serial.println("100 Hz");
    break;
  }
  Serial.println();

  // pinMode(TRIG_PIN, OUTPUT);
  // pinMode(ECHO_PIN, INPUT);
}




  void loop() {


    if (!client || !client.connected()) {
      client = server.available();   
      return;
    }
    if (client.available()) {
      String msg = client.readStringUntil('\n');
      msg.trim();

      // bouton test
      if (msg == "info_etat") {
        info_etat(client, accel, gyro, temp, mag);
        envoyerDonnees("test");

      }

      // réinitialiser les valeurs de comptage 
      if (msg == "init_valeurs") {
        Serial.println("valeurs reinitialisées");
        nb_tr_avance = 0;
        nb_tr_gauche = 0;
        nb_tr_droite = 0;

      }

      // monte les escaliers
      //118
      if (msg.substring(0,14) == "monte_escalier") { //modif
        int pos1 = msg.indexOf(";");
        //Serial.println(pos1);
        int pos2 = msg.indexOf(";",pos1+1);
        int pos3 = msg.indexOf(";",pos2+1);
        int pos4 = msg.indexOf(";",pos3+1);
        int pos5 = msg.indexOf(";",pos4+1);
        int pos6 = msg.indexOf(";",pos5+1);
        int pos7 = msg.indexOf(";",pos6+1);

        String chaine1 = msg.substring(0,pos1);
        String chaine2 = msg.substring(pos1+1,pos2);
        String chaine3 = msg.substring(pos2+1,pos3);
        String chaine4 = msg.substring(pos3+1,pos4);
        String chaine5 = msg.substring(pos4+1,pos5);
        String chaine6 = msg.substring(pos5+1,pos6);
        String chaine7 = msg.substring(pos6+1,pos7);
        int taille_esc = msg.substring(pos2+1,pos3).toInt();
        int delai_monter = chaine4.toInt();
        int delai_descente = chaine5.toInt();
        int vitesse_monter = chaine6.toInt();
        int vitesse_descente = chaine7.toInt();
        monte(client, taille_esc, chaine2.toInt(), accel , gyro , temp , mag, delai_monter, delai_descente, vitesse_monter, vitesse_descente);
      }


      if (msg.substring(0,6) == "tourne") { 
        int pos1 = msg.indexOf(";");
        //Serial.println(pos1);
        int pos2 = msg.indexOf(";",pos1+1);
        
        int chaine1 = msg.substring(pos1+1,pos2).toInt();
        // direction : "G" ou "D" (gauche par defaut si absente)
        char direction = 'G';
        if (pos2 != -1) {
          String dir = msg.substring(pos2+1);
          dir.trim();
          if (dir.startsWith("D")) direction = 'D';
        }
        tourne(client, chaine1, direction, accel , gyro , temp , mag);
      }

      if (msg.substring(0,16) == "platforme_monter") {
        int pos1 = msg.indexOf(";"); 
        int pos2 = msg.indexOf(";",pos1+1);
        int angle = msg.substring(pos1+1,pos2).toInt();
        int duree = msg.substring(pos2+1,-1).toInt();
        Serial.println("Monter la plateforme");
        Serial.print(angle);Serial.println("°");
        plateforme(client, servo_platforme, angle, duree);
        //Serial.print(angle);
        //servo_platforme.write(angle); // Positionne le servo à 180 degrés pour monter la plateforme
      } 

      if (msg.substring(0,16) == "avance_controlee") {
        int pos1 = msg.indexOf(";"); 
        int pos2 = msg.indexOf(";",pos1+1);
        int pos3 = msg.indexOf(";",pos2+1);
        int pos4 = msg.indexOf(";",pos3+1);
        int pos5 = msg.indexOf(";",pos4+1);
        int vitesse1 = msg.substring(pos1+1,pos2).toInt();
        int vitesse2 = msg.substring(pos2+1,pos3).toInt();
        int vitesse1D = msg.substring(pos3+1,pos4).toInt();
        int vitesse2D = msg.substring(pos4+1,pos5).toInt();
        int temps = msg.substring(pos5+1,-1).toInt();
        Serial.println("Avance contrôlée");
        avance_controlee(client, vitesse1, vitesse2, vitesse1D, vitesse2D, temps, accel , gyro , temp , mag);

      } 

        

      // ------- afficher les données de l'ICM dans le but de les enregistrer en txt
      // ------- copier l'output et le coller dans un txt
      if (msg == "afficher_icm") {
        afficher_icm(client, accel , gyro , temp , mag);
      }

      

    // sert à envoyer les données pour controler les moteurs
    if (msg.substring(0,6) == "moteur") { // découpe la chaine de caractere envoyée par le gui de python
        int pos1 = msg.indexOf(";");
        int pos2 = msg.indexOf(";", pos1+1);
        int pwm1 = msg.substring(pos1+1, pos2).toInt();
        int pwm2 = msg.substring(pos2+1).toInt();
        moteur(pwm1, pwm2);
        Serial.print("Moteurs controlés : ");
        Serial.print(pwm1);
        Serial.print(", ");
        Serial.println(pwm2);

      }

    // sert à lancer le système final
    if (msg.substring(0,14) == "lancer_systeme") { // découpe la chaine de caractere envoyée par le gui de python
        int pos1 = msg.indexOf(";");
        int pos2 = msg.indexOf(";", pos1+1);
        int pos3 = msg.indexOf(";", pos2+1);
        int pos4 = msg.indexOf(";", pos3+1);
        int pos5 = msg.indexOf(";", pos4+1);
        int pos6 = msg.indexOf(";", pos5+1);
        int pos7 = msg.indexOf(";", pos6+1);
        int pos8 = msg.indexOf(";", pos7+1);
        int pos9 = msg.indexOf(";", pos8+1);
        int pos10 = msg.indexOf(";", pos9+1);
        int pos11 = msg.indexOf(";", pos10+1);
        int pos12 = msg.indexOf(";", pos11+1);
        
        int nb_marche = msg.substring(pos1+1, pos2).toInt();
        int nb_gr = msg.substring(pos2+1, pos3).toInt();
        String dir = msg.substring(pos3+1, pos4);
        int vitesse_monter = msg.substring(pos4+1, pos5).toInt();
        int plat_descente = msg.substring(pos5+1, pos6).toInt();
        int temps_descente = msg.substring(pos6+1, pos7).toInt();
        int plat_monter = msg.substring(pos7+1, pos8).toInt();
        int temps_monter = msg.substring(pos8+1, pos9).toInt();
        int vitesse1 = msg.substring(pos9+1, pos10).toInt();
        int vitesse2 = msg.substring(pos10+1, pos11).toInt();
        int vitesse1D = msg.substring(pos11+1, pos12).toInt();
        int vitesse2D = msg.substring(pos12+1, -1).toInt();
        int temps = msg.substring(pos12+1, -1).toInt();
        Serial.println("Lancement du système");
        go(client, accel , gyro , temp , mag, nb_marche, dir, vitesse_monter, plat_descente, temps_descente, plat_monter, temps_monter, vitesse1, vitesse2, vitesse1D, vitesse2D, temps);
        
     }
      
      
    }

    if (millis() - dernier_envoi > 50) {
      envoyer_icm(client);       
            
      dernier_envoi = millis();
    }

    delay(2);

  }
