#ifndef FONCTIONS_H
#define FONCTIONS_H

#include <WiFi.h>
#include <ESP32Servo.h>
#include <esp_now.h>


// Affectation des broches capteur ultrason (partagées entre main.cpp et fonctions.cpp)
#define TRIG1 32
#define ECHO1 33
#define TRIG2 26
#define ECHO2 25

// Structure partagée entre tous les fichiers
typedef struct struct_message {
  String message;  
} struct_message;

// Déclaration de la variable (définie ailleurs, ici on annonce juste qu'elle existe)
extern struct_message donneesRecues;
extern struct_message donneesEnvoyees;
extern uint8_t peerMAC[6];
extern long duration;
extern float distance;
extern float volt_ir;
extern float dist_ir;
extern Servo mot_g;   // définis dans main.cpp
extern Servo mot_d;
extern float dist_ir;

extern bool espnow_actif;
bool init_espnow();
void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len);
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status);
float us_mes(int TRIG, int ECHO);
float ir_mes(int IR);
void cleaning_sequence(String wall_side);
bool detect_end_of_steps(float dist_ir);
void forward();
void turn_left();
void turn_right();
void backward();
void stop_motors();
void turn_around();
void turn_90_degrees_right();
void turn_90_degrees_left();
#endif