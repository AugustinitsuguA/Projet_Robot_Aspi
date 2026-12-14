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

// Initialise le Wi-Fi en mode station
bool espnow_actif = false;  // vrai quand ESP-NOW est initialisé

bool init_espnow() {
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Erreur init ESP-NOW");
    return false;
  }
  // Initialise "OnDataRecv" et "OnDataSent" comme fonction d'appel à chaque réception et envoi
  espnow_actif = true;
  esp_now_register_recv_cb(OnDataRecv);
  esp_now_register_send_cb(OnDataSent);

  // Ajout du pair distant (remis à zéro à chaque appel)
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, peerMAC, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Échec ajout du pair");
    return false;
  }
  return true;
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
  // Le pin IR est sur l'ADC2, inutilisable quand le Wi-Fi tourne : on le coupe le temps de la mesure
  // Seulement si ESP-NOW tourne : esp_now_deinit() sans init préalable fait planter l'ESP
  bool wifi_etait_actif = espnow_actif;
  if (wifi_etait_actif) {
    esp_now_deinit();       // arrête ESP-NOW (efface aussi le pair et les callbacks)
    WiFi.mode(WIFI_OFF);    // libère l'ADC2
    espnow_actif = false;
  }

  volt_ir = analogRead(IR)*3.3/4095;

  if (wifi_etait_actif) {
    init_espnow();          // relance le Wi-Fi, ESP-NOW et le pair
  }
  dist_ir = (3.8868 * std::pow(volt_ir,4) - 31.349 * std::pow(volt_ir,3) + 91.88 * std::pow(volt_ir,2) - 119.89 * volt_ir + 67.636)*0.5;
  Serial.print("Distance capteur IR pin ");
  Serial.print(IR);
  Serial.print(" : ");
  Serial.print(dist_ir);
  Serial.println(" cm");
  return dist_ir;
}

float wall_dist;

void cleaning_sequence(String wall_side){
  // On va essayer de se déplacer en gardant une distance constante par rapport au mur avec les capteurs
  if (wall_side == "right"){
    wall_dist = us_mes(TRIG1, ECHO1);
    if (wall_dist < 5){
      // On est à côté du mur, on peut avancer tout droit
      forward();
    }
    else if (wall_dist > 15){
      // On est trop loin du mur, on va tourner à droite
      turn_right();
    }
  }
  if (wall_side == "left"){
    wall_dist = us_mes(TRIG2, ECHO2);
    if (wall_dist < 5){
      // On est à côté du mur, on peut avancer tout droit
      forward();
    }
    else if (wall_dist > 15){
      // On est trop loin du mur, on va tourner à gauche
      turn_left();
    }
  }
}

bool detect_end_of_steps(){

  
}

#pragma region fonctions moteurs

int init_val_mot_g = 1480; // Valeur pour rotation nulle
int init_val_mot_d = 1500; // Valeur pour rotation nulle
double mot_cmd_gen = 100;
double mot_cmd_g = mot_cmd_gen; 
double mot_cmd_d = mot_cmd_gen + 21; //* 0.586756/0.623461; // rapport décalage des vitesses

void forward(){
  // Dévie un peu à droite normalement
  mot_g.writeMicroseconds(init_val_mot_g + mot_cmd_gen);
  mot_d.writeMicroseconds(init_val_mot_d - mot_cmd_d + 4);
}

void turn_right(){
  // Tourne à droite
  mot_g.writeMicroseconds(init_val_mot_g + mot_cmd_gen + 80);
  mot_d.writeMicroseconds(init_val_mot_d - mot_cmd_d + 10);
}

void turn_left(){
  // Tourne à gauche
  mot_g.writeMicroseconds(init_val_mot_g + mot_cmd_gen - 10);
  mot_d.writeMicroseconds(init_val_mot_d - mot_cmd_d- 40);
}

void backward(){
  // Dévie un peu à gauche normalement
  mot_g.writeMicroseconds(init_val_mot_g - mot_cmd_gen);
  mot_d.writeMicroseconds(init_val_mot_d + mot_cmd_d);
}

void stop_motors(){
  mot_g.writeMicroseconds(init_val_mot_g);
  mot_d.writeMicroseconds(init_val_mot_d);
}

void turn_around(){
  // Tourne sur place à gauche
  mot_g.writeMicroseconds(init_val_mot_g - mot_cmd_gen);
  mot_d.writeMicroseconds(init_val_mot_d - mot_cmd_d);
  delay(3350); // Temps nécessaire pour faire un demi-tour
  stop_motors();
}

void turn_90_degrees_right(){
  // Tourne sur place à droite
  mot_g.writeMicroseconds(init_val_mot_g + mot_cmd_gen);
  mot_d.writeMicroseconds(init_val_mot_d + mot_cmd_d);
  delay(1700); // Temps nécessaire pour faire un quart de tour
  stop_motors();
}

void turn_90_degrees_left(){
  // Tourne sur place à gauche
  mot_g.writeMicroseconds(init_val_mot_g - mot_cmd_gen);
  mot_d.writeMicroseconds(init_val_mot_d - mot_cmd_d);
  delay(1700); // Temps nécessaire pour faire un quart de tour
  stop_motors();
}

#pragma endregion