# TrafficLight-C — Feu de circulation (embarqué C)

Projet **embarqué en C**, même style que [smart-fridge-c](https://github.com/GhassenEl/smart-fridge-c).

## Fonctions

| Module | Rôle |
|--------|------|
| Phases | Vert / jaune / rouge N-S et E-O |
| Adaptation | Vert allongé selon file d’attente |
| Piéton | Bouton → phase traversée |
| Urgence | Feu vert forcé N-S |
| Nuit | Jaune clignotant |
| Panne ampoule | Mode défaut clignotant |
| Score efficacité | 0–100 |

## Scénarios

- `normal` — cycle classique  
- `congested` — files longues  
- `ped` — demande piéton  
- `emergency` — véhicule prioritaire  
- `night` — mode nuit  
- `fault` — panne ampoule  

## Lancer (Windows)

```bat
cd mini-projects\embedded\traffic-light-c
build.bat demo
build.bat sim normal 16
build.bat sim emergency 12
```

Portable STM32/ESP32 : relais LED R/J/V ×2 axes + bouton piéton + boucles inductive / caméra file.
