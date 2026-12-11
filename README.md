# Projet réseau météo : station ESP32

Station météo sur ESP32 (Freenove ESP32 WROVER) : un capteur DHT22, six LED et un bouton. Elle se configure depuis un téléphone, demande à entrer dans le réseau d'un hub, puis publie température et humidité en MQTT selon le protocole 1.0 de la promo (`docs/protocol-v1.0.pdf`).

Le sujet prévoit un DHT11. Notre kit fournit un DHT22 (capteur blanc) : le code lit un DHT22, le protocole ne change pas.

## Dossiers

| Dossier | Contenu |
| --- | --- |
| `station/` | le firmware de la station (un fichier par rôle : `settings` pour la flash, `portal` pour le formulaire, `hub_link` pour MQTT, `sensor`, `clock`, `leds`, `button`) |
| `memory/` | essai de l'étape 1 : écrit un texte en flash, redémarre et le relit |
| `reset/` | essai de l'étape 2 : appui de 5 s avec progression sur les LED |
| `check/` | essai de l'étape 12 : allume les LED une par une et affiche l'état du bouton |
| `docs/` | protocole 1.0, fiche station, schémas (Wokwi, 3D), photos du montage |

## Configurer la station à partir de zéro

1. Téléverser `station/station.ino` (carte `esp32:esp32:esp32wrover`, bibliothèques PubSubClient, ArduinoJson et DHT sensor library d'Adafruit).
2. Sans configuration, la station ouvre un Wi-Fi sans mot de passe nommé `station-` suivi des 6 derniers caractères de son identifiant (ex. `station-83c3cc`). Les LED tournent en chenillard.
3. S'y connecter avec un téléphone et ouvrir http://192.168.4.1.
4. Remplir le formulaire : nom et mot de passe du Wi-Fi (2,4 GHz), adresse et port du hub, nom et lieu de la station. Enregistrer : la station redémarre.
5. Donner l'identifiant de la station (12 caractères, affiché sur le moniteur série au démarrage) à l'équipe du hub, qui l'accepte depuis son administration.

Si le Wi-Fi n'est pas rejoint en 20 s ou si le hub ne répond pas, la page de configuration se rouvre avec le problème écrit en haut, et les champs déjà remplis. Sans action pendant 3 min, la station redémarre et retente.

Aucun mot de passe ni adresse n'est dans le code : tout vient du formulaire et reste dans la mémoire flash.

## Ce que montrent les LED

Deux colonnes de trois LED : température (GPIO 32, 33, 25) et humidité (GPIO 26, 27, 14), chacune bleue, verte, rouge.

| Tranche | Bleue | Verte | Rouge |
| --- | --- | --- | --- |
| Température | moins de 15 °C | 15 à 25 °C | 25 °C et plus |
| Humidité | moins de 40 % | 40 à 60 % | 60 % et plus |

La façon dont elles s'allument donne l'état de la station :

| État | LED |
| --- | --- |
| Page de configuration ouverte | une LED à la fois, en chenillard |
| Connexion au Wi-Fi ou au hub | les 6 clignotent lentement (1 s) |
| En attente d'acceptation | les 2 LED de tranche clignotent (0,5 s) |
| Acceptée | les 2 LED de tranche restent allumées |
| Refusée ou suspendue | les 2 LED de tranche font un flash bref toutes les 2 s |
| Ordre `identify` du hub | les 6 clignotent vite pendant 10 s |

Si une lecture du capteur échoue, aucune LED de tranche ne s'allume et rien n'est envoyé.

## Ce que fait le bouton

Bouton sur GPIO 13, relié au GND.

- **Appui court** : mesure tout de suite, met les LED à jour et publie la mesure si la station est acceptée.
- **Appui de 5 s** : remise à zéro. Une LED de plus s'allume chaque seconde ; lâcher avant la fin annule. Au bout de 5 s, la station annonce `offline` au hub, efface sa configuration et rouvre la page de configuration.

## Câblage

| Élément | GPIO |
| --- | --- |
| LED température bleue, verte, rouge (470 Ω) | 32, 33, 25 |
| LED humidité bleue, verte, rouge (470 Ω) | 26, 27, 14 |
| Bouton (vers GND, pull-up interne) | 13 |
| DHT22 DATA (pull-up 10 kΩ vers 3,3 V) | 4 |

Schéma Wokwi : `docs/wokwi/diagram.json`. Vue 3D : `docs/schema-station-3d.html`. Photos du montage : `docs/photo_station1.jpg`, `docs/photo_station2.jpg`.

GPIO 16 et 17 sont pris par la PSRAM du module WROVER ; 0, 2, 5, 12 et 15 jouent au démarrage. On ne les utilise pas.

## États de la station

```mermaid
stateDiagram-v2
    [*] --> Configuration: pas de configuration
    [*] --> ConnexionWifi: configuration en flash
    Configuration --> [*]: formulaire enregistré (redémarrage)
    Configuration --> [*]: 3 min sans action (redémarrage)
    ConnexionWifi --> Configuration: Wi-Fi non rejoint en 20 s
    ConnexionWifi --> Configuration: hub injoignable
    ConnexionWifi --> ConnexionHub: Wi-Fi rejoint, hub joignable
    ConnexionHub --> EnAttente: MQTT connecté, request envoyée
    EnAttente --> EnAttente: request toutes les 30 s
    EnAttente --> Acceptee: admission accepted
    EnAttente --> Refusee: admission refused
    Acceptee --> Suspendue: admission suspended
    Suspendue --> Acceptee: admission accepted
    Acceptee --> EnAttente: admission deleted
    Suspendue --> EnAttente: admission deleted
    Refusee --> EnAttente: admission deleted
    Acceptee --> ConnexionHub: Wi-Fi ou broker perdu (retente toutes les 5 s)
    EnAttente --> ConnexionHub: Wi-Fi ou broker perdu
    Acceptee --> [*]: appui 5 s ou command reset (efface tout, redémarre)
```

Seule une station acceptée et à l'heure (NTP via le hub) publie ses mesures, toutes les `interval_s` secondes (60 par défaut, 5 à 3600, réglé par le hub) et à chaque appui court. L'admission n'est jamais gardée en flash : après un redémarrage, la station redemande et le hub lui renvoie sa décision.

## Tests faits sur la carte

Tests automatiques : `station/self_test.cpp`, compilé seulement avec l'option `SELF_TEST`. Ils tournent sur la carte et écrivent `PASS` ou `FAIL` sur le moniteur série (115200 bauds). La configuration enregistrée est remise en place à la fin.

```
arduino-cli compile -u -p COM4 -b esp32:esp32:esp32wrover --build-property "compiler.cpp.extra_flags=-DSELF_TEST" station
```

Ils couvrent les limites des tranches (14,9 / 15,0 / 24,9 / 25,0 °C et 40 / 60 %), le formulaire rempli avec n'importe quoi, chaque décision d'admission, la config du hub (intervalles 4 et 4000 refusés), les ordres `identify`, `reset` et inconnu, et une coupure de courant au milieu de l'enregistrement. Dernier passage : 43 réussis, 0 échec.

Tests à la main :

- Mémoire flash : la configuration survit au redémarrage.
- Formulaire : mot de passe de 7 caractères refusé ; Wi-Fi inexistant et hub injoignable rouvrent la page avec le message.
- Remise à zéro : appui lâché avant 5 s annulé, appui de 5 s efface une seule fois.
- Hub de l'équipe A : station acceptée, config reçue (nom, lieu, 60 s), heure obtenue, mesures publiées toutes les 60 s et à chaque appui court.
