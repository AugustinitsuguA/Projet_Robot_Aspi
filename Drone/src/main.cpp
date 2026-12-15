// Adresse MAC = 00:70:07:2D:24:9C
// Adresse MAC robot escalier = 1C:DB:D4:78:50:04

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include "../include/fonctions.h"
#include <cmath>
#include <ESP32Servo.h>

#pragma region init variables
    // Enum de la machine à état
    enum State {
        OFF,
        INIT,
        GO_TO_STEP,
        GO_TO_PLATFORM,
        CLEANING,
        SEARCHING,
        WAITING
    };

    // Enum de la partie nettoyage
    enum CleaningState {
        LEFT_1,
        TURN_180_1,
        RIGHT_1,
        TURN_180_2,
        LEFT_2,
        STOP
    };


    // Broches capteurs ultrason (TRIG1/ECHO1/TRIG2/ECHO2) : définies dans fonctions.h

    // Affectation broche IR
    #define IR 35  // ADC2 : le Wi-Fi est coupé pendant chaque mesure (voir ir_mes)

    // Affectation broche Pression
    #define PRES 13

    // Affectation broche Moteurs
    #define MOT_G 22
    #define MOT_D 23
    Servo mot_g;
    Servo mot_d;

    // Affecation broche ventilateur
    #define VENT_PWM 13  // GPIO 34-39 = entrée seulement sur ESP32
    //ESP32PWM vent_pwm;

    // Paramètres moteur aspiration SS-2230002647 (voir fiche technique)
    #define VENT_FREQ     152    // Hz -> période de 6579 µs
    #define VENT_RES      16     // bits -> 65536 niveaux
    #define VENT_PULSE_MAX 750   // µs, limite trouvée en test (ne pas dépasser)

    // Variable de machine à état
    State drone_state = INIT;

    CleaningState cleaning_state = LEFT_1;
#pragma endregion


void setup() {
    Serial.begin(115200);

#pragma region init comm wifi
    // Mode station + ESP-NOW + callbacks + ajout du pair (voir fonctions.cpp)
    if (!init_espnow()) return;
#pragma endregion

#pragma region init pin capteurs
    // Ultrason 1
    pinMode(TRIG1, OUTPUT);
    pinMode(ECHO1, INPUT);

    // Ultrason 2
    pinMode(TRIG2, OUTPUT);
    pinMode(ECHO2, INPUT);

    // IR
    pinMode(IR, INPUT);

    // Pression
    pinMode(PRES, INPUT);
#pragma endregion

#pragma region init pin moteurs
    // Moteur Gauche
    pinMode(MOT_G, OUTPUT);
    mot_g.attach(MOT_G);

    // Moteur Droite
    pinMode(MOT_D, OUTPUT);
    mot_d.attach(MOT_D);

    // Aspirateur
    // Enable (fil jaune) relié en permanence au 3.3V, PWM (fil bleu) sur GPIO 27
    //vent_pwm.attachPin(VENT_PWM, VENT_FREQ, VENT_RES);
    //vent_pwm.write(0);          // arrêt
    //vent_set_us(0); // Ventilateur éteint au départ
    pinMode(VENT_PWM, OUTPUT);

#pragma endregion

}

void loop() {

backward();
//drone_state = CLEANING; // Pour test, on passe directement à l'état CLEANING
cleaning_state = STOP;

#pragma region machine à état
    if (INIT == drone_state) {

    }

    if (WAITING == drone_state){
        // if ('marche atteinte' == message reçu) {
        //      drone_state = GO_TO_STEP}  
    }

    if (GO_TO_STEP == drone_state){
        // dist_ir = ir_mes(IR);
        // if (dist_ir > 5){
        //     dist_ir = ir_mes(IR);
        //     forward();
        // }
        // else {
        //     turn_90_degrees_left();
        //     drone_state = CLEANING;
        // }     
    }

    if (CLEANING == drone_state){
        // On va essayer de se déplacer en gardant une distance constante par rapport au mur avec les capteurs
        if (cleaning_state == LEFT_1){
            printf("Cleaning state : LEFT_1\n");
            cleaning_sequence("left");
            //digitalWrite(VENT_PWM, HIGH);
            if (detect_end_of_steps(10.0) == true){
                cleaning_state = TURN_180_1;
                digitalWrite(VENT_PWM, LOW);
            }
        }
        else if (cleaning_state == TURN_180_1){
            printf("Cleaning state : TURN_180_1\n");
            turn_90_degrees_right();
            turn_90_degrees_right();
            //delay(2700);
            cleaning_state = RIGHT_1;
            delay(2000);
        }
        else if (cleaning_state == RIGHT_1){
            printf("Cleaning state : RIGHT_1\n");
            cleaning_sequence("right");
            if (detect_end_of_steps(5.0) == true){
                cleaning_state = TURN_180_2;
            }
        }
        else if (cleaning_state == TURN_180_2){
            printf("Cleaning state : TURN_180_2\n");
            turn_around();
            //delay(2700);
            cleaning_state = LEFT_2;
        }
        else if (cleaning_state == LEFT_2){
            printf("Cleaning state : LEFT_2\n");
            cleaning_sequence("left");
            if (detect_end_of_steps(30.0) == true){
                cleaning_state = STOP;
                stop_motors();
            }
        }
        else if (cleaning_state == STOP){
            printf("Cleaning state : STOP\n");
            stop_motors();    
        }
    }

    if (SEARCHING == drone_state){
        // Activer moteurs
        // if ('robot_detecte' = message_reçu){
        //      drone_state = GO_TO_PLATFORM
        //      Désactiver moteurs}
    }

    if (GO_TO_PLATFORM == drone_state){
        // Activer moteurs
        // if (dist_ir < 3){
        //      Désactiver moteurs
        //      ENVOYER message 'plateforme atteinte'
        //      drone_state = WAITING}
    }
#pragma endregion

#pragma region test wifi
    donneesEnvoyees.message = "Test";
    // Envoie des données sur l'adresse MAC en convertissant les données en pointeur de données bruts
    //esp_now_send(peerMAC, (uint8_t *) &donneesEnvoyees, sizeof(donneesEnvoyees));

    // Test comm
    //Serial.print("Message : ");
    //Serial.print(donneesRecues.message);
    //Serial.println();
#pragma endregion

#pragma region test ultrason
    // Test capteur ultrason
    //printf("Distance ultrason Gauche : %.2f cm\n", us_mes(TRIG1, ECHO1));
    //printf("Distance ultrason Droite : %.2f cm\n", us_mes(TRIG2, ECHO2));    
    //printf("Distance IR : %.2f cm\n", ir_mes(IR));
    //delay(1000);
#pragma endregion

#pragma region test capteur ir
    // Test capteur IR
    //ir_mes(IR);
    //delay(500);
#pragma endregion

#pragma region test moteurs
    // Test moteurs
    //turn_right();    // à 21 on a mot g un peu plus fort et à 22 on a mot d un peu plus fort :)
    //delay(1000);
    //stop_motors();
    //mot_d.writeMicroseconds(1500);
    //delay(1000); 
    //mot_g.writeMicroseconds(2000);
    //mot_d.writeMicroseconds(2000);
#pragma endregion

#pragma region test ventilateur
    // Test ventilateur
    //vent_pwm.write(0);          // arrêt
    //digitalWrite(VENT_PWM, LOW);
    //delay(2000);    
    //digitalWrite(VENT_PWM, HIGH);
    //vent_pwm.write(65000);        // valeur de la fiche de test
    //delay(3000);
#pragma endregion
}
