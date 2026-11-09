// Adresse MAC robot escalier = 1C:DB:D4:78:50:04

#include "../include/fonctions.h"
#include <WiFi.h>
#include <ESP32Servo.h>
#include <esp_now.h>

struct_message donneesRecues;
struct_message donneesEnvoyees;

uint8_t peerMAC[6] = {0x1C, 0xDB, 0xD4, 0x78, 0x50, 0x04};

void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {
  memcpy(&donneesRecues, incomingData, sizeof(donneesRecues));
  Serial.print("Message: ");
  Serial.print(donneesRecues.message);
  Serial.println();
}

void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("Statut envoi: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Succès" : "Échec");
}

long duration;
float distance;

float us_mes(int TRIG, int ECHO){
  // On s'assure que TRIG est à LOW
    digitalWrite(TRIG, LOW);
    delayMicroseconds(2);

    // Impulsion de 10 µs
    digitalWrite(TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG, LOW);

    // Mesure de la durée de l'écho
    duration = pulseIn(ECHO, HIGH);

    // Calcul de la distance en cm
    distance = duration * 0.0343 / 2;

    Serial.print("Distance capteur US pin ");
    Serial.print(TRIG);
    Serial.print(" : ");
    Serial.print(distance);
    Serial.println(" cm");
    return distance;
}

float volt_ir;
float dist_ir;

float ir_mes(int IR){
  volt_ir = analogRead(IR)*3.3/4092;
  dist_ir = 3.8868 * std::pow(volt_ir,4) - 31.349 * std::pow(volt_ir,3) + 91.88 * std::pow(volt_ir,2) - 119.89 * volt_ir + 67.636;
  Serial.print("Distance capteur IR pin ");
  Serial.print(IR);
  Serial.print(" : ");
  Serial.print(dist_ir);
  Serial.println(" cm");
  return dist_ir;
}

float wall_dist;
int TRIG1;
int ECHO1;
int TRIG2;    
int ECHO2;
Servo mot_g;
Servo mot_d;

void cleaning_sequence(String wall_side){
  // On va essayer de se déplacer en gardant une distance constante par rapport au mur avec les capteurs
  if (wall_side == "right"){
    wall_dist = us_mes(TRIG1, ECHO1);
    if (wall_dist < 5){
      // On est à côté du mur, on peut avancer tout droit
      mot_g.writeMicroseconds(2000);
      mot_d.writeMicroseconds(2000);
    }
    else if (wall_dist > 15){
      // On est trop loin du mur, on va tourner à droite
      mot_g.writeMicroseconds(2000);
      mot_d.writeMicroseconds(1000);
    }
  }
  if (wall_side == "left"){
    wall_dist = us_mes(TRIG2, ECHO2);
    if (wall_dist < 5){
      // On est à côté du mur, on peut avancer tout droit
      mot_g.writeMicroseconds(2000);
      mot_d.writeMicroseconds(2000);
    }
    else if (wall_dist > 15){
      // On est trop loin du mur, on va tourner à gauche
      mot_g.writeMicroseconds(1000);
      mot_d.writeMicroseconds(2000);
    }
  }
}