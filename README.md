# SLATER EDUC - Contrôle d'accès RFID + API

Ce projet Arduino permet de contrôler l'accès via des badges RFID. Lorsqu'un badge est scanné, son UID est envoyé à une API pour vérification. En fonction de la réponse, l'accès est autorisé ou refusé.

## Matériel utilisé
- ESP32
- Lecteur RFID RC522
- LEDs (rouge et verte)
- Buzzer

## Fonctionnalités
- Connexion WiFi
- Lecture RFID
- Requête HTTP POST vers API
- Signalisation visuelle et sonore

## API
URL : `http://192.168.1.89:8000/api/access/badge_check