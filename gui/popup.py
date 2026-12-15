from os import link

from PyQt6.QtWidgets import (
    QApplication, QMainWindow, QWidget,QSlider,
    QHBoxLayout, QVBoxLayout, QPushButton,QGridLayout,
    QGraphicsView, QGraphicsScene, QLineEdit,QLabel, QComboBox
)
import socket

import style

ESP32_IP = "192.168.4.1"
PORT = 1234
ESP32_IP_DRONE = "192.168.4.2"
PORT_DRONE = 1234

class Popup_GO(QWidget):
    def __init__(self, link):
        super().__init__()
        self.link = link
        self.setWindowTitle("Monter")
        layout = QVBoxLayout()
        self.txtdonee = QLabel("nombre de marches :")
        self.nb_marche = QLineEdit("7") 
        self.txt_gr = QLabel("nombre de groupe de marches :")
        self.nb_gr = QLineEdit("2") 
        self.txt_dir = QLabel("Direction rotation :")
        self.dir = QLineEdit("G")
        self.txtvitesse = QLabel("vitesse de montée :")
        self.vitesse = QLineEdit("130") 
        self.txt_plat_descente = QLabel("vitesse plat. en descente :")
        self.plat_descente = QLineEdit("130")
        self.txt_temps_descente = QLabel("temps plat. en descente  :")
        self.temps_descente = QLineEdit("7000")
        self.txt_plat_monter = QLabel("vitesse plat. en montée :")
        self.plat_monter = QLineEdit("50")
        self.txt_temps_monter = QLabel("temps plat. en montée  :")
        self.temps_monter = QLineEdit("7200")
        self.txtvitesse1 = QLabel("vitesse 1 G :")
        self.vitesse1 = QLineEdit()  
        self.txtvitesse2 = QLabel("vitesse 2 G :")
        self.vitesse2 = QLineEdit() 
        self.txtvitesse1D = QLabel("vitesse 1 D :")
        self.vitesse1D = QLineEdit()  
        self.txtvitesse2D = QLabel("vitesse 2 D :")
        self.vitesse2D = QLineEdit() 
        self.txttemps = QLabel("temps :")
        self.temps = QLineEdit()
        self.button = QPushButton("Valider")
        self.button.clicked.connect(self.lancer_GO)
        layout.addWidget(self.txtdonee)
        layout.addWidget(self.nb_marche)
        layout.addWidget(self.txt_gr)
        layout.addWidget(self.nb_gr)
        layout.addWidget(self.txt_dir)
        layout.addWidget(self.dir)
        layout.addWidget(self.txtvitesse)
        layout.addWidget(self.vitesse)
        layout.addWidget(self.txt_plat_descente)
        layout.addWidget(self.plat_descente)
        layout.addWidget(self.txt_temps_descente)
        layout.addWidget(self.temps_descente)
        layout.addWidget(self.txt_plat_monter)
        layout.addWidget(self.plat_monter)
        layout.addWidget(self.txt_temps_monter)
        layout.addWidget(self.temps_monter)
        layout.addWidget(self.txtvitesse1)
        layout.addWidget(self.vitesse1)
        layout.addWidget(self.txtvitesse2)
        layout.addWidget(self.vitesse2)
        layout.addWidget(self.txtvitesse1D)
        layout.addWidget(self.vitesse1D)
        layout.addWidget(self.txtvitesse2D)
        layout.addWidget(self.vitesse2D)
        layout.addWidget(self.txttemps)
        layout.addWidget(self.temps)

        layout.addWidget(self.button)
        self.setLayout(layout)

    def lancer_GO(self):
        mot1 = self.nb_marche.text()
        mot2 = self.nb_gr.text()
        mot3 = self.dir.text()
        mot4 = self.vitesse.text()
        mot5 = self.plat_descente.text()
        mot6 = self.temps_descente.text()
        mot7 = self.plat_monter.text()
        mot8 = self.temps_monter.text()
        mot9 = self.vitesse1.text()
        mot10 = self.vitesse2.text()
        mot11 = self.vitesse1D.text()
        mot12 = self.temps.text()

        ligne = f"lancer_systeme;{mot1};{mot2};{mot3};{mot4};{mot5};{mot6};{mot7};{mot8};{mot9};{mot10};{mot11};{mot12}\n"
        self.link.write(ligne.encode())

class Popup_donnees(QWidget):
    def __init__(self, link):
        super().__init__()
        self.link = link
        self.setWindowTitle("Monter")
        layout = QVBoxLayout()
        self.txtdonee = QLabel("nombre de marches :")
        self.nb_marche = QLineEdit("7") 
        self.txtvitesse = QLabel("vitesse de montée :")
        self.vitesse = QLineEdit("130") 
        self.txt_plat_descente = QLabel("vitesse plat. en descente :")
        self.plat_descente = QLineEdit("130")
        self.txt_temps_descente = QLabel("temps plat. en descente  :")
        self.temps_descente = QLineEdit("4200")
        self.txt_plat_monter = QLabel("vitesse plat. en montée :")
        self.plat_monter = QLineEdit("50")
        self.txt_temps_monter = QLabel("temps plat. en montée  :")
        self.temps_monter = QLineEdit("5000")
        self.button = QPushButton("Valider")
        self.button.clicked.connect(self.lancer)
        layout.addWidget(self.txtdonee)
        layout.addWidget(self.nb_marche)
        layout.addWidget(self.txtvitesse)
        layout.addWidget(self.vitesse)

        layout.addWidget(self.txt_plat_descente)
        layout.addWidget(self.plat_descente)
        layout.addWidget(self.txt_temps_descente)
        layout.addWidget(self.temps_descente)

        layout.addWidget(self.txt_plat_monter)
        layout.addWidget(self.plat_monter)
        layout.addWidget(self.txt_temps_monter)
        layout.addWidget(self.temps_monter)
        layout.addWidget(self.button)

        self.setLayout(layout)

    def lancer(self):
        mot1 = self.vitesse.text()
        taille_esc = self.nb_marche.text()
        delai_monter = self.temps_monter.text()
        delai_descente = self.temps_descente.text()
        vitesse_monter = self.plat_monter.text()
        vitesse_descente = self.plat_descente.text()
        ligne = f"monte_escalier;{mot1};{taille_esc};{delai_monter};{delai_descente};{vitesse_monter};{vitesse_descente}\n"
        self.link.write(ligne.encode())

class Popup_tourne(QWidget):
    def __init__(self, link):
        super().__init__()
        self.link = link
        self.setWindowTitle("Tourner")
        layout = QVBoxLayout()
        self.txtdonee = QLabel("nombre de tours de roue :")
        self.donnee = QLineEdit()
        self.txt_dir = QLabel("direction :")
        self.dir = QComboBox()
        self.dir.addItem("Gauche", "G")
        self.dir.addItem("Droite", "D")
        self.button = QPushButton("Valider")
        self.button.clicked.connect(self.lancer_tourne)
        layout.addWidget(self.txtdonee)
        layout.addWidget(self.donnee)
        layout.addWidget(self.txt_dir)
        layout.addWidget(self.dir)
        layout.addWidget(self.button)
        self.setLayout(layout)

    def lancer_tourne(self):
        nbTour = self.donnee.text()
        direction = self.dir.currentData()   # "G" ou "D"
        self.link.write(f"tourne;{nbTour};{direction}\n".encode())

class Popup_avance_controlee(QWidget):
    def __init__(self, link):
        super().__init__()
        self.link = link
        self.setWindowTitle("Avance Contrôlée")
        layout = QVBoxLayout()
        self.txtdonee = QLabel("vitesse 1 G :")
        self.donnee = QLineEdit()  
        self.txtdonee2 = QLabel("vitesse 2 G :")
        self.donnee2 = QLineEdit() 
        self.txtdoneeD = QLabel("vitesse 1 D :")
        self.donneeD = QLineEdit()  
        self.txtdonee2D = QLabel("vitesse 2 D :")
        self.donnee2D = QLineEdit() 
        self.txtdonee3 = QLabel("temps :")
        self.donnee3 = QLineEdit()
        self.button = QPushButton("Valider")
        self.button.clicked.connect(self.lancer_avance_controlee)
        layout.addWidget(self.txtdonee)
        layout.addWidget(self.donnee)
        layout.addWidget(self.txtdonee2)
        layout.addWidget(self.donnee2)
        layout.addWidget(self.txtdoneeD)
        layout.addWidget(self.donneeD)
        layout.addWidget(self.txtdonee2D)
        layout.addWidget(self.donnee2D)
        layout.addWidget(self.txtdonee3)
        layout.addWidget(self.donnee3)

        layout.addWidget(self.button)
        self.setLayout(layout)
        # ajouter temps de l avance contrôlée

    def lancer_avance_controlee(self):
        vitesse1 = self.donnee.text()
        vitesse2 = self.donnee2.text()
        vitesse1D = self.donneeD.text()
        vitesse2D = self.donnee2D.text()
        temps = self.donnee3.text()  
        self.link.write(f"avance_controlee;{vitesse1};{vitesse2};{vitesse1D};{vitesse2D};{temps};\n".encode())  # envoie commande
        

class Popup_plateforme(QWidget):
    def __init__(self, link):
        super().__init__()
        self.link = link
        self.setWindowTitle("Plateforme")
        layout = QVBoxLayout()
        self.txtdonee = QLabel("angle (<90 monte! ; >90 descend) :")
        self.donnee = QLineEdit()  
        self.txtdonee2 = QLabel("duree :")
        self.donnee2 = QLineEdit()  
        self.button = QPushButton("Valider")
        self.button.clicked.connect(self.lancer_plat)
        layout.addWidget(self.txtdonee)
        layout.addWidget(self.donnee)
        layout.addWidget(self.txtdonee2)
        layout.addWidget(self.donnee2)
    
        layout.addWidget(self.button)
        self.setLayout(layout)

    def lancer_plat(self):
        angle = self.donnee.text()
        duree = self.donnee2.text()
        self.link.write(f"platforme_monter;{angle};{duree};\n".encode())  # envoie commande





# popup Robot Aspi -----------------------------------------------------------------------------

class Popup_direction_aspi(QWidget):
    def __init__(self, link):
        super().__init__()
        self.link = link
        self.setStyleSheet(style.STYLE)
        self.setWindowTitle("Diriger le robot aspirateur")
        layout = QVBoxLayout()
        grid = QGridLayout()
        self.b_gauche = QPushButton("Gauche")
        self.b_gauche.clicked.connect(self.gauche)
        self.b_droite = QPushButton("Droite")
        self.b_droite.clicked.connect(self.droite)
        self.b_avancer = QPushButton("Avancer")
        self.b_avancer.clicked.connect(self.avancer)
        self.b_reculer = QPushButton("Reculer")
        self.b_reculer.clicked.connect(self.reculer)
        self.b_stop = QPushButton("Stop")
        self.b_stop.clicked.connect(self.stop)
        grid.addWidget(self.b_gauche, 1, 0)
        grid.addWidget(self.b_droite, 1, 2)
        grid.addWidget(self.b_avancer, 0, 1)
        grid.addWidget(self.b_reculer, 2, 1)
        grid.addWidget(self.b_stop, 1, 1)
        layout.addLayout(grid)
        self.setLayout(layout)

    def gauche(self):
        global PORT,ESP32_IP
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((ESP32_IP, PORT))
        s.sendall(f"aspi_gauche;\n".encode())  # envoie commande
        s.close()

    def droite(self):
        global PORT,ESP32_IP
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((ESP32_IP, PORT))
        s.sendall(f"aspi_droite;\n".encode())  # envoie commande
        s.close()

    def avancer(self):
        global PORT,ESP32_IP
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((ESP32_IP, PORT))
        s.sendall(f"aspi_avancer;\n".encode())  # envoie commande
        s.close()

    def reculer(self):
        global PORT,ESP32_IP
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((ESP32_IP, PORT))
        s.sendall(f"aspi_reculer;\n".encode())  # envoie commande
        s.close()

    def stop(self):
        global PORT,ESP32_IP
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((ESP32_IP, PORT))
        s.sendall(f"aspi_stop;\n".encode())  # envoie commande
        s.close()